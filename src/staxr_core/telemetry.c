#define _GNU_SOURCE
#include <errno.h>
#include <glob.h>
#include "stark_biocore.h"
#include "staxr_grid.h"
#include <signal.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/epoll.h>
#ifdef STAXR_URING
#include <liburing.h>
#include <poll.h>
#endif
#include <sys/eventfd.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

enum { CAPACITY=8, WIDTH=256 };
typedef struct {
    uint32_t version, capacity;
    _Atomic unsigned produced, consumed;
    struct { char text[WIDTH]; int temp,available; } slots[CAPACITY];
} Ring;

static uint64_t monotonic_ns(void){
    struct timespec t;
    if(clock_gettime(CLOCK_MONOTONIC,&t))abort();
    return (uint64_t)t.tv_sec*1000000000u+t.tv_nsec;
}
enum { SAMPLES=10000 };
static int compare_ns(const void *a,const void *b){
    uint64_t x=*(const uint64_t*)a,y=*(const uint64_t*)b;
    return (x>y)-(x<y);
}
static int available_percent(void){
    FILE *f=fopen("/proc/meminfo","r");
    if(!f)return -1;
    char line[256];long total=0,avail=-1;
    while(fgets(line,sizeof line,f)){
        sscanf(line,"MemTotal: %ld",&total);
        sscanf(line,"MemAvailable: %ld",&avail);
    }
    fclose(f);return total>0 && avail>=0?(int)(100.0*avail/total):-1;
}
static int cpu_temperature(void){
    glob_t paths={0};int peak=-1;
    if(!glob("/sys/class/thermal/thermal_zone*/type",0,NULL,&paths)){
        for(size_t i=0;i<paths.gl_pathc;i++){
            char *path=paths.gl_pathv[i],type[80];
            FILE *f=fopen(path,"r");
            if(!f)continue;
            int ok=fscanf(f,"%79s",type)==1;fclose(f);
            if(!ok || (!strstr(type,"cpu") && strcmp(type,"x86_pkg_temp")))continue;
            strcpy(strrchr(path,'/')+1,"temp");
            f=fopen(path,"r");if(!f)continue;
            int t;if(fscanf(f,"%d",&t)==1 && t>peak)peak=t;
            fclose(f);
        }
    }
    globfree(&paths);return peak;
}
static int produce(Ring *ring, int ready, int space, int once, int bench,int sensors){
    for (;;) {
        eventfd_t credit;
        if(eventfd_read(space,&credit)<0)return 1;
        unsigned seq=atomic_load_explicit(&ring->produced,memory_order_relaxed);
        (void)atomic_load_explicit(&ring->consumed,memory_order_acquire);
        char *slot=ring->slots[seq%CAPACITY].text;
        if(sensors){
            ring->slots[seq%CAPACITY].temp=cpu_temperature();
            ring->slots[seq%CAPACITY].available=available_percent();
        }
        if(bench){
            uint64_t stamp=monotonic_ns();
            memcpy(slot,&stamp,sizeof stamp);
        }else{
        FILE *stats=popen("exec staxr-stats","r");
        if(!stats)return 1;
        int ok=fgets(slot,WIDTH,stats)!=NULL;
        if(pclose(stats)!=0 || !ok)return 1;
        }
        atomic_store_explicit(&ring->produced,seq+1,memory_order_release);
        if(eventfd_write(ready,1)<0)return 1;
        if(once || (bench && seq+1==SAMPLES))return 0;
        if(bench)continue;
        struct timespec delay={1,0};
        while(nanosleep(&delay,&delay)<0 && errno==EINTR){}
    }
}

int bio_listen(Bio *core,int once,int bench,unsigned mask,unsigned sig,BioHook hook,void *ctx){
    Ring *ring=mmap(NULL,sizeof *ring,PROT_READ|PROT_WRITE,MAP_SHARED|MAP_ANONYMOUS,-1,0);
    if(ring==MAP_FAILED){perror("mmap");return 1;}
    ring->version=1;ring->capacity=CAPACITY;
    atomic_init(&ring->produced,0);atomic_init(&ring->consumed,0);
    if(!atomic_is_lock_free(&ring->produced)){fputs("unsupported atomic ABI\n",stderr);return 1;}
    int ready=eventfd(0,EFD_CLOEXEC),space=eventfd(CAPACITY,EFD_SEMAPHORE|EFD_CLOEXEC);
    int ep=epoll_create1(EPOLL_CLOEXEC),done[2];
    if(ready<0||space<0||ep<0||pipe(done)<0){perror("IPC setup");return 1;}
    struct epoll_event ev={.events=EPOLLIN,.data.fd=ready};
    if(epoll_ctl(ep,EPOLL_CTL_ADD,ready,&ev)<0)return 1;
    ev.data.fd=done[0];
    if(epoll_ctl(ep,EPOLL_CTL_ADD,done[0],&ev)<0)return 1;
    uint64_t start=monotonic_ns();
    pid_t parent=getpid(),pid=fork();
    if(pid<0)return 1;
    if(!pid){
        if(prctl(PR_SET_PDEATHSIG,SIGTERM)<0 || getppid()!=parent)_exit(1);
        close(done[0]);close(ep);
        _exit(produce(ring,ready,space,once,bench,core!=NULL));
    }
    close(done[1]);
#ifdef STAXR_URING
    struct io_uring queue;
    int use_ring = io_uring_queue_init(2, &queue, 0) == 0;
#endif
    uint64_t latencies[SAMPLES];
    unsigned wakes=0;
    unsigned seq=0;
    for(;;){
        int timeout = -1;
#ifdef STAXR_URING
        if (use_ring) {
            struct io_uring_sqe *sqe = io_uring_get_sqe(&queue);
            io_uring_prep_poll_add(sqe, ep, POLLIN);
            int rc = io_uring_submit(&queue);
            struct io_uring_cqe *completion;
            if (rc == 1) {
                do {
                    rc = io_uring_wait_cqe(&queue, &completion);
                } while (rc == -EINTR);
                if (rc == 0) {
                    rc = completion->res;
                    io_uring_cqe_seen(&queue, completion);
                }
            } else {
                rc = -1;
            }
            if (rc > 0) timeout = 0;
            else {
                io_uring_queue_exit(&queue);
                use_ring = 0;
            }
        }
#endif
        int n=epoll_wait(ep,&ev,1,timeout);
        if (!n) continue;
        if(n<0 && errno==EINTR)continue;
        if(n<0){kill(pid,SIGTERM);return 1;}
        if(ev.data.fd==ready){wakes++;eventfd_t count;if(eventfd_read(ready,&count)<0)return 1;}
        unsigned end=atomic_load_explicit(&ring->produced,memory_order_acquire);
        while(seq!=end){
            if(core)bio_sample(core,ring->slots[seq%CAPACITY].temp,
                               ring->slots[seq%CAPACITY].available,mask,sig,hook,ctx);
            if(bench){
                uint64_t stamp;
                memcpy(&stamp,ring->slots[seq%CAPACITY].text,sizeof stamp);
                latencies[seq]=monotonic_ns()-stamp;
            }else if(fputs(ring->slots[seq%CAPACITY].text,stdout)==EOF || fflush(stdout))return 1;
            atomic_store_explicit(&ring->consumed,++seq,memory_order_release);
            if(eventfd_write(space,1)<0)return 1;
        }
        if(ev.data.fd==done[0])break;
    }
    if(bench && seq==SAMPLES){
        double seconds=(monotonic_ns()-start)*1e-9;
        qsort(latencies,SAMPLES,sizeof *latencies,compare_ns);
        printf("events=%u events/s=%.0f p50_ns=%llu p99_ns=%llu ready_wakes=%u\n",
               seq,seq/seconds,(unsigned long long)latencies[SAMPLES/2],
               (unsigned long long)latencies[SAMPLES*99/100],wakes);
    }
#ifdef STAXR_URING
    if (use_ring) io_uring_queue_exit(&queue);
#endif
    int status;
    int result=waitpid(pid,&status,0)==pid && WIFEXITED(status)?WEXITSTATUS(status):1;
    close(ep);close(ready);close(space);close(done[0]);munmap(ring,sizeof *ring);
    return result;
}

#ifndef BIO_LIBRARY
static void alert(unsigned flags,void *ctx){
    (void)ctx;fprintf(stderr,"STAXR reflex flags=%u\n",flags);
}
int main(int argc,char **argv){
    int once=argc==2 && !strcmp(argv[1],"--once");
    int bench=argc==2 && !strcmp(argv[1],"--bench");
    if(argc==4 && !strcmp(argv[1],"--biocore")){
        char *end;unsigned long side=strtoul(argv[2],&end,10);
        if(*end || !side || side>65536)return 2;
        unsigned long block=strtoul(argv[3],&end,10);
        if(*end || grid_open(side,4,0)<0){perror("open four-bit grid");return 1;}
        Bio *b=bio_open(block);
        if(!b){perror("open working block");return 1;}
        int result=bio_listen(b,0,0,BIO_PRESSURE,BIO_PRESSURE,alert,NULL);
        bio_close(b);grid_close();return result;
    }
    if(argc!=1 && !once && !bench){fputs("usage: staxr-telemetry [--once|--bench|--biocore SIDE BLOCK]\n",stderr);return 2;}
    return bio_listen(NULL,once,bench,0,0,NULL,NULL);
}
#endif
