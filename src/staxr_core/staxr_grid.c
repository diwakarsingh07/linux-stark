#define _GNU_SOURCE
#include "staxr_grid.h"
#include <errno.h>
#include <sched.h>
#include <fcntl.h>
#include <libgen.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct {
    char magic[8];
    uint32_t side,bits;
    uint64_t checksum;
    unsigned char reserved[40];
} Header;
_Static_assert(sizeof(Header)==64,"grid ABI");
static pthread_mutex_t mutex=PTHREAD_MUTEX_INITIALIZER;
static int fd=-1;
static Header *grid;
static size_t bytes;
/* SC pins protect mapping lifetime across grid_close; payload loads are relaxed. */
static Header *published;
static unsigned readers;
_Static_assert(__atomic_always_lock_free(8,0),"64-bit lock-free loads required");
static Header *pin(void){
    __atomic_add_fetch(&readers,1,__ATOMIC_SEQ_CST);
    return __atomic_load_n(&published,__ATOMIC_SEQ_CST);
}
static void unpin(void){ __atomic_sub_fetch(&readers,1,__ATOMIC_SEQ_CST); }
int grid_read_word(uint64_t word,uint64_t *out){
    Header *h=pin();
    int error=!h?EBADF:(!out || word>=((uint64_t)h->side*h->side*h->bits+63)/64)?EINVAL:0;
    if(!error)*out=__atomic_load_n((uint64_t *)(h+1)+word,__ATOMIC_RELAXED);
    unpin();
    if(error){errno=error;return -1;}
    return 0;
}
static int fast_read(uint32_t x,uint32_t y,unsigned bits){
    Header *h=pin();
    int error=!h?EBADF:(bits!=h->bits || x>=h->side || y>=h->side)?EINVAL:0;
    int result=-1;
    if(!error){
        uint64_t bit=xy_to_morton(x,y)*bits;
        uint64_t word=__atomic_load_n((uint64_t *)(h+1)+bit/64,__ATOMIC_RELAXED);
        result=(word>>(bit%64))&((1u<<bits)-1);
    }
    unpin();
    if(error)errno=error;
    return result;
}

static int fail(int e){errno=e;return -1;}
static int lockfile(int f,int op){
    int r;
    do r=flock(f,op); while(r<0 && errno==EINTR);
    return r;
}
static size_t layout(uint32_t n,unsigned b){
    if(!n || n>65536 || (n&(n-1)) || (b!=2 && b!=4))return 0;
    uint64_t words=((uint64_t)n*n*b+63)/64;
    uint64_t len=64+((words*8+63)&~UINT64_C(63));
    return len<=MAX_SHM_BYTES?(size_t)len:0;
}
static uint64_t spread(uint64_t x){
    x=(x|(x<<16))&0x0000ffff0000ffffULL;
    x=(x|(x<<8))&0x00ff00ff00ff00ffULL;
    x=(x|(x<<4))&0x0f0f0f0f0f0f0f0fULL;
    x=(x|(x<<2))&0x3333333333333333ULL;
    return (x|(x<<1))&0x5555555555555555ULL;
}
uint64_t xy_to_morton(uint32_t x,uint32_t y){return spread(x)|(spread(y)<<1);}
static uint32_t compact(uint64_t x){
    x&=0x5555555555555555ULL;
    x=(x|(x>>1))&0x3333333333333333ULL;
    x=(x|(x>>2))&0x0f0f0f0f0f0f0f0fULL;
    x=(x|(x>>4))&0x00ff00ff00ff00ffULL;
    x=(x|(x>>8))&0x0000ffff0000ffffULL;
    return (uint32_t)(x|(x>>16));
}
void morton_to_xy(uint64_t m,uint32_t *x,uint32_t *y){
    if(x)*x=compact(m);
    if(y)*y=compact(m>>1);
}
int grid_open(uint32_t side,unsigned bits,int create){
    size_t n=layout(side,bits);
    if(!n)return fail(EINVAL);
    pthread_mutex_lock(&mutex);
    if(fd>=0){pthread_mutex_unlock(&mutex);return fail(EBUSY);}
    int f=shm_open(GRID_NAME,O_RDWR|(create?O_CREAT|O_EXCL:0),0600);
    if(f<0)goto error;
    if(lockfile(f,LOCK_EX)<0)goto cleanup;
    if(create){
        int e=posix_fallocate(f,0,n);
        if(e){errno=e;goto cleanup;}
    }
    struct stat st;
    if(fstat(f,&st)<0)goto cleanup;
    if(st.st_size!=(off_t)n){errno=EINVAL;goto cleanup;}
    Header *h=mmap(NULL,n,PROT_READ|PROT_WRITE,MAP_SHARED,f,0);
    if(h==MAP_FAILED)goto cleanup;
    if(create)*h=(Header){.magic="STGRID1",.side=side,.bits=bits};
    if(memcmp(h->magic,"STGRID1",8)||h->side!=side||h->bits!=bits){
        munmap(h,n);errno=EINVAL;goto cleanup;
    }
    grid=h;bytes=n;fd=f;
    __atomic_store_n(&published,h,__ATOMIC_SEQ_CST);
    lockfile(f,LOCK_UN);
    pthread_mutex_unlock(&mutex);
    return 0;
cleanup:{
    int e=errno;
    if(create)shm_unlink(GRID_NAME);
    close(f);errno=e;
}
error:
    pthread_mutex_unlock(&mutex);return -1;
}
void grid_close(void){
    pthread_mutex_lock(&mutex);
    __atomic_store_n(&published,NULL,__ATOMIC_SEQ_CST);
    while(__atomic_load_n(&readers,__ATOMIC_SEQ_CST))sched_yield();
    if(fd>=0){munmap(grid,bytes);close(fd);fd=-1;grid=NULL;bytes=0;}
    pthread_mutex_unlock(&mutex);
}
size_t grid_bytes(void){
    pthread_mutex_lock(&mutex);size_t n=bytes;pthread_mutex_unlock(&mutex);return n;
}
int grid_fd(void){
    pthread_mutex_lock(&mutex);
    int f=fd<0?fail(EBADF):fcntl(fd,F_DUPFD_CLOEXEC,0);
    pthread_mutex_unlock(&mutex);return f;
}
static int enter(int op){
    pthread_mutex_lock(&mutex);
    if(fd>=0 && lockfile(fd,op)==0)return 0;
    if(fd<0)errno=EBADF;
    pthread_mutex_unlock(&mutex);return -1;
}
static int leave(int r){
    int e=errno;lockfile(fd,LOCK_UN);pthread_mutex_unlock(&mutex);errno=e;return r;
}
static unsigned cell(uint64_t index,unsigned bits,int write,unsigned val){
    uint64_t *words=(uint64_t *)(grid+1);
    uint64_t offset=index*bits;
    unsigned shift=offset%64,mask=(1u<<bits)-1;
    uint64_t *word=&words[offset/64];
    uint64_t current=__atomic_load_n(word,__ATOMIC_RELAXED);
    if(write){
        current=(current&~((uint64_t)mask<<shift))|((uint64_t)val<<shift);
        __atomic_store_n(word,current,__ATOMIC_RELAXED);
    }
    return (current>>shift)&mask;
}
static int access_cell(uint32_t x,uint32_t y,unsigned b,int write,unsigned v){
    if(enter(write?LOCK_EX:LOCK_SH)<0)return -1;
    if(grid->bits!=b||x>=grid->side||y>=grid->side||v>=(1u<<b))
        return leave(fail(EINVAL));
    unsigned r=cell(xy_to_morton(x,y),b,write,v);
    return leave(write?0:(int)r);
}
int grid_read_2bit(uint32_t x,uint32_t y){return fast_read(x,y,2);}
int grid_read_4bit(uint32_t x,uint32_t y){return fast_read(x,y,4);}
int grid_write_2bit(uint32_t x,uint32_t y,unsigned v){return access_cell(x,y,2,1,v);}
int grid_write_4bit(uint32_t x,uint32_t y,unsigned v){return access_cell(x,y,4,1,v);}
int grid_scan_block8x8(uint32_t x,uint32_t y,unsigned v,uint64_t *out){
    if(enter(LOCK_SH)<0)return -1;
    if(!out||grid->side<8||x>grid->side-8||y>grid->side-8||v>=(1u<<grid->bits))
        return leave(fail(EINVAL));
    uint64_t mask=0,base=xy_to_morton(x,y);
    int aligned=((x|y)&7)==0;
    for(unsigned j=0;j<8;j++)for(unsigned i=0;i<8;i++){
        uint64_t m=aligned?base+xy_to_morton(i,j):xy_to_morton(x+i,y+j);
        if(cell(m,grid->bits,0,0)==v)mask|=UINT64_C(1)<<(8*j+i);
    }
    *out=mask;return leave(0);
}
static uint64_t digest(const unsigned char *p,size_t n){
    uint64_t h=UINT64_C(14695981039346656037);
    while(n--)h=(h^*p++)*UINT64_C(1099511628211);
    return h;
}
static int transfer(int f,void *buf,size_t n,int writing){
    char *p=buf;
    while(n){
        ssize_t k=writing?write(f,p,n):read(f,p,n);
        if(k<0 && errno==EINTR)continue;
        if(k<=0)return k? -1:fail(EIO);
        p+=k;n-=(size_t)k;
    }
    return 0;
}
int grid_save_snapshot(const char *path){
    if(!path||!*path)return fail(EINVAL);
    if(enter(LOCK_SH)<0)return -1;
    char *tmp=NULL,*dir=strdup(path);
    int f=-1,d=-1,r=-1;
    if(!dir||asprintf(&tmp,"%s.tmp.XXXXXX",path)<0)goto end;
    struct stat live,dest;
    if(fstat(fd,&live)<0)goto end;
    if(stat(path,&dest)==0 && dest.st_dev==live.st_dev && dest.st_ino==live.st_ino){
        errno=EINVAL;goto end;
    }
    d=open(dirname(dir),O_DIRECTORY|O_RDONLY|O_CLOEXEC);
    if(d<0||msync(grid,bytes,MS_SYNC)<0)goto end;
    f=mkostemp(tmp,O_CLOEXEC);
    if(f<0)goto end;
    Header h=*grid;
    h.checksum=digest((unsigned char *)(grid+1),bytes-64);
    if(transfer(f,&h,64,1)||transfer(f,grid+1,bytes-64,1)||fsync(f))goto end;
    if(rename(tmp,path)||fsync(d))goto end;
    r=0;
end:{
    int e=errno;
    if(f>=0){close(f);if(r)unlink(tmp);}
    if(d>=0)close(d);
    free(tmp);free(dir);errno=e;return leave(r);
}}
int grid_load_snapshot(const char *path){
    if(!path||!*path)return fail(EINVAL);
    if(enter(LOCK_EX)<0)return -1;
    int f=open(path,O_RDONLY|O_CLOEXEC|O_NONBLOCK),r=-1;
    void *data=NULL;Header h;struct stat st;
    if(f<0||fstat(f,&st)<0)goto end;
    if(!S_ISREG(st.st_mode)||st.st_size!=(off_t)bytes){errno=EINVAL;goto end;}
    if(transfer(f,&h,64,0))goto end;
    if(memcmp(h.magic,grid->magic,8)||h.bits!=grid->bits||h.side!=grid->side){
        errno=EINVAL;goto end;
    }
    data=aligned_alloc(64,bytes-64);
    if(!data||transfer(f,data,bytes-64,0))goto end;
    if(digest(data,bytes-64)!=h.checksum){errno=EBADMSG;goto end;}
    for(size_t i=0;i<(bytes-64)/8;i++)
        __atomic_store_n((uint64_t *)(grid+1)+i,((uint64_t *)data)[i],__ATOMIC_RELAXED);
    r=0;
end:{
    int e=errno;if(f>=0)close(f);free(data);errno=e;return leave(r);
}}
