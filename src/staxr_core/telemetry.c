#define _GNU_SOURCE
#include <errno.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/epoll.h>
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
    char slots[CAPACITY][WIDTH];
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
static int produce(Ring *ring, int ready, int space, int once, int bench){
    for (;;) {
        eventfd_t credit;
        if(eventfd_read(space,&credit)<0)return 1;
        unsigned seq=atomic_load_explicit(&ring->produced,memory_order_relaxed);
        (void)atomic_load_explicit(&ring->consumed,memory_order_acquire);
        char *slot=ring->slots[seq%CAPACITY];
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

int main(int argc,char **argv){
    int once=argc==2 && strcmp(argv[1],"--once")==0;
    int bench=argc==2 && strcmp(argv[1],"--bench")==0;
    if(argc!=1 && !once && !bench){fprintf(stderr,"usage: staxr-telemetry [--once|--bench]\n");return 2;}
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
        _exit(produce(ring,ready,space,once,bench));
    }
    close(done[1]);
    uint64_t latencies[SAMPLES];
    unsigned wakes=0;
    unsigned seq=0;
    for(;;){
        int n=epoll_wait(ep,&ev,1,-1);
        if(n<0 && errno==EINTR)continue;
        if(n<0){kill(pid,SIGTERM);return 1;}
        if(ev.data.fd==ready){wakes++;eventfd_t count;if(eventfd_read(ready,&count)<0)return 1;}
        unsigned end=atomic_load_explicit(&ring->produced,memory_order_acquire);
        while(seq!=end){
            if(bench){
                uint64_t stamp;
                memcpy(&stamp,ring->slots[seq%CAPACITY],sizeof stamp);
                latencies[seq]=monotonic_ns()-stamp;
            }else if(fputs(ring->slots[seq%CAPACITY],stdout)==EOF || fflush(stdout))return 1;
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
    int status;
    return waitpid(pid,&status,0)==pid && WIFEXITED(status)?WEXITSTATUS(status):1;
}
