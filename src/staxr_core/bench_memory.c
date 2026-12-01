#define _POSIX_C_SOURCE 200809L
#include "staxr_grid.h"
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>
#include <sys/mman.h>

static double now(void){
    struct timespec t;
    if(clock_gettime(CLOCK_MONOTONIC,&t))abort();
    return t.tv_sec+t.tv_nsec*1e-9;
}
int main(void){
    enum {N=512, LOOKUPS=250000};
    uint32_t *plain=aligned_alloc(64,N*N*sizeof *plain);
    if(!plain)return 1;
    for(unsigned bits=2;bits<=4;bits+=2){
        if(grid_open(N,bits,1)){perror("exclusive grid creation");free(plain);return 1;}
        int failed=1;
        char file[]="/tmp/staxr-bench-XXXXXX";
        int f=mkstemp(file);
        if(f<0)goto cleanup;
        close(f);
        for(unsigned y=0;y<N;y++)for(unsigned x=0;x<N;x++){
            unsigned v=(x^y)&((1u<<bits)-1);
            plain[y*N+x]=v;
            if((bits==2?grid_write_2bit:grid_write_4bit)(x,y,v))goto cleanup;
        }
        unsigned expected=0;
        for(int packed=0;packed<=1;packed++){
            uint32_t seed=1,sum=0;
            double start=now();
            for(int k=0;k<LOOKUPS;k++){
                seed=seed*1664525u+1013904223u;
                unsigned x=(seed>>8)&(N-1),y=(seed>>20)&(N-1);
                int v=packed?(bits==2?grid_read_2bit:grid_read_4bit)(x,y):(int)plain[y*N+x];
                if(v<0)goto cleanup;
                sum+=(unsigned)v;
            }
            printf("%u-bit %s bytes=%zu ns/lookup=%.2f checksum=%u\n",bits,
                   packed?"packed synchronized":"plain",packed?grid_bytes():N*N*sizeof *plain,
                   (now()-start)*1e9/LOOKUPS,sum);
            if(packed && sum!=expected)goto cleanup;
            expected=sum;
        }
        double start=now();
        if(grid_save_snapshot(file))goto cleanup;
        double saved=now();
        if(grid_load_snapshot(file))goto cleanup;
        printf("save %.2f MiB/s load %.2f MiB/s\n",grid_bytes()/1048576./(saved-start),
               grid_bytes()/1048576./(now()-saved));
        failed=0;
cleanup:
        if(f>=0)unlink(file);
        grid_close();shm_unlink(GRID_NAME);
        if(failed){perror("benchmark failed");free(plain);return 1;}
    }
    free(plain);return 0;
}
