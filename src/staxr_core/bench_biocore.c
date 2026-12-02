#define _GNU_SOURCE
#include "stark_biocore.h"
#include "staxr_grid.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#include <linux/perf_event.h>
#include <sys/syscall.h>
#include <sys/ioctl.h>

/* Exclusive creation deliberately refuses to overwrite an existing grid. */
static int owned;
static void cleanup(void){if(owned){grid_close();shm_unlink(GRID_NAME);owned=0;}}
static uint64_t now(void){
    struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);
    return (uint64_t)t.tv_sec*1000000000+t.tv_nsec;
}
static unsigned next(unsigned *state){
    *state=*state*1664525u+1013904223u;return *state;
}
static void word_bench(unsigned N){
    enum { RUNS=500000 };
    uint32_t *plain=malloc(N*sizeof *plain);
    assert(plain);
    int fd=grid_fd();assert(fd>=0);
    size_t length=grid_bytes();
    uint64_t *map=mmap(NULL,length,PROT_READ|PROT_WRITE,MAP_SHARED,fd,0);
    assert(map!=MAP_FAILED);close(fd);
    /* Exclusive setup before any timed reads. */
    for(unsigned j=0;j<N;j++){
        plain[j]=((j>>5)^j^(j>>2))&3;
        map[8+j/32]|=(uint64_t)plain[j]<<(2*(j%32));
    }
    munmap(map,length);
    printf("cells=%u\n",N);
    unsigned sums[2]={0};
    for(int packed=0;packed<2;packed++){
        unsigned rng=42;
        uint64_t t=now();
        for(unsigned j=0;j<RUNS;j++){
            unsigned w=(next(&rng)>>8)%(N/32);
            if(packed){
                uint64_t v;assert(!grid_read_word(w,&v));
                /* One low-bit flag for each two-bit lane equal to 3. */
                sums[1]+=__builtin_popcountll(v&(v>>1)&UINT64_C(0x5555555555555555));
            }else{
                for(unsigned k=0;k<32;k++)sums[0]+=plain[32*w+k]==3;
            }
        }
        printf("%s %.2f ns/32-cell match count, checksum=%u\n",
               packed?"packed":"uint32",(double)(now()-t)/RUNS,sums[packed]);
    }
    assert(sums[0]==sums[1]);free(plain);
}
static unsigned calls;
static void alert(unsigned flags,void *ctx){
    assert(flags&BIO_HOT);*(uint64_t *)ctx=now();calls++;
}
static unsigned colocated(Bio *b){
    unsigned count=0;
    for(unsigned j=0;j<64;j++)
        count+=bio_position(b,2*j)/128==bio_position(b,512+2*j)/128;
    return count;
}
/* Whole traversal includes the logical-to-physical table and reader pins. */
static void cache_probe(Bio *b,const char *phase){
    struct perf_event_attr attr={.type=PERF_TYPE_HW_CACHE,.size=sizeof attr,
        .config=PERF_COUNT_HW_CACHE_L1D | ((uint64_t)PERF_COUNT_HW_CACHE_OP_READ<<8)
                | ((uint64_t)PERF_COUNT_HW_CACHE_RESULT_MISS<<16),
        .disabled=1,.exclude_kernel=1,.exclude_hv=1};
    int fd=(int)syscall(SYS_perf_event_open,&attr,0,-1,-1,0);
    if(fd<0){printf("%s hardware L1D miss counter unavailable\n",phase);return;}
    unsigned sum=0;
    if(!ioctl(fd,PERF_EVENT_IOC_ENABLE,0)){
        for(unsigned round=0;round<1000;round++)for(unsigned j=0;j<64;j++)
            sum+=bio_read(b,2*j)+bio_read(b,512+2*j);
        ioctl(fd,PERF_EVENT_IOC_DISABLE,0);
        uint64_t misses;
        if(read(fd,&misses,sizeof misses)==sizeof misses)
            printf("%s L1D misses=%llu reads=128000 checksum=%u\n",phase,
                   (unsigned long long)misses,sum);
    }
    close(fd);
}
int main(void){
    if(grid_open(512,2,1)){perror("exclusive benchmark grid");return 1;}
    owned=1;atexit(cleanup);
    word_bench(512u*512);cleanup();
    if(grid_open(4096,2,1)){perror("large benchmark grid");return 1;}
    owned=1;word_bench(4096u*4096);cleanup();
    if(grid_open(32,4,1)){perror("exclusive four-bit grid");return 1;}
    owned=1;
    for(unsigned j=0;j<1024;j++){
        uint32_t x,y;morton_to_xy(j,&x,&y);
        assert(!grid_write_4bit(x,y,(j*7+j/16)%16));
    }
    Bio *b=bio_open(0);assert(b);
    unsigned before=colocated(b);cache_probe(b,"before");
    for(unsigned j=0;j<64;j++)
        for(unsigned k=0;k<4;k++)assert(bio_activate(b,2*j,512+2*j)>=0);
    unsigned after=colocated(b);cache_probe(b,"after");
    assert(before==0 && after==64);
    uint64_t begin=now(),entered=0;
    bio_sample(b,86000,50,BIO_HOT,BIO_HOT,alert,&entered);
    assert(calls==1 && bio_bits(b)==2);
    printf("same-line held-out replay %u/64 -> %u/64; callback entry %llu ns\n",
           before,after,(unsigned long long)(entered-begin));
    for(unsigned j=0;j<1024;j++)assert(bio_read(b,j)==(int)(((j*7+j/16)%16)>>2));
    bio_sample(b,81000,15,BIO_HOT,BIO_HOT,alert,&entered);
    assert(calls==1 && bio_bits(b)==2);
    bio_sample(b,72000,23,BIO_HOT,BIO_HOT,alert,&entered);
    assert(bio_bits(b)==4);
    for(unsigned j=0;j<1024;j++)assert(bio_read(b,j)==(int)((j*7+j/16)%16));
    bio_close(b);return 0;
}
