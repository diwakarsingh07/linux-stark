#include "stark_biocore.h"
#include "staxr_grid.h"
#include <errno.h>
#include <sched.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <stdio.h>
#include <stddef.h>

/* Linux abstract datagram socket: no stale pathname after viewer exit. */
static void notify_fold(uint64_t block, unsigned bits, unsigned a, unsigned c,
                        unsigned from, unsigned target) {
    struct sockaddr_un addr = {.sun_family = AF_UNIX};
    int n = snprintf(addr.sun_path + 1, sizeof(addr.sun_path)-1,
                     "staxr-fold-%lu", (unsigned long)getuid());
    int fd = socket(AF_UNIX, SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    if (fd < 0) return;
    char msg[128];
    int len = snprintf(msg, sizeof(msg), "%llu %u %u %u %u %u",
                       (unsigned long long)block, bits, a, c, from, target);
    sendto(fd, msg, len, MSG_DONTWAIT, (struct sockaddr *)&addr,
           offsetof(struct sockaddr_un, sun_path) + 1 + n);
    close(fd);
}
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

/* Publish complete layouts. The writer can wait only for readers of the
   retired bank. A preempted writer never prevents reads of the current bank. */
typedef struct {
    _Alignas(64) uint64_t words[BIO_CELLS/16];
    uint16_t pos[BIO_CELLS],owner[BIO_CELLS];
    unsigned bits;
} Bank;
typedef struct {unsigned a,c;} Pair;
struct Bio {
    Bank banks[2];
    atomic_uint active,pins[2];
    uint64_t source[BIO_CELLS/16],block;
    Pair history[32];
    unsigned cursor,used,flags;
};
static unsigned acquire(Bio *b){
    for(;;){
        unsigned i=atomic_load(&b->active);
        atomic_fetch_add(&b->pins[i],1);
        if(i==atomic_load(&b->active))return i;
        atomic_fetch_sub(&b->pins[i],1);
    }
}
static unsigned prepare(Bio *b){
    unsigned i=1-atomic_load(&b->active);
    while(atomic_load(&b->pins[i]))sched_yield();
    b->banks[i]=b->banks[1-i];
    return i;
}
static void pack(Bio *b,Bank *v){
    memset(v->words,0,sizeof v->words);
    for(unsigned id=0;id<BIO_CELLS;id++){
        unsigned val=(b->source[id/16]>>(4*(id%16)))&15;
        unsigned bit=v->pos[id]*v->bits;
        v->words[bit/64]|=(uint64_t)(val>>(4-v->bits))<<(bit%64);
    }
}
int bio_refresh(Bio *b){
    uint64_t words[BIO_CELLS/16];
    for(unsigned j=0;j<BIO_CELLS/16;j++)
        if(grid_read_word(b->block*(BIO_CELLS/16)+j,&words[j]))return -1;
    memcpy(b->source,words,sizeof words);
    unsigned i=prepare(b);
    pack(b,&b->banks[i]);atomic_store(&b->active,i);return 0;
}
Bio *bio_open(uint64_t block){
    if(block>=MAX_SHM_BYTES/(BIO_CELLS/2)){errno=EINVAL;return NULL;}
    if(grid_read_4bit(0,0)<0)return NULL;
    Bio *b=aligned_alloc(64,sizeof *b);
    if(!b)return NULL;
    memset(b,0,sizeof *b);b->block=block;
    atomic_init(&b->active,0);atomic_init(&b->pins[0],0);atomic_init(&b->pins[1],0);
    b->banks[0].bits=4;
    for(unsigned j=0;j<BIO_CELLS;j++)b->banks[0].pos[j]=b->banks[0].owner[j]=j;
    if(bio_refresh(b)){free(b);return NULL;}
    return b;
}
void bio_close(Bio *b){free(b);}
unsigned bio_bits(Bio *b){
    unsigned i=acquire(b),bits=b->banks[i].bits;
    atomic_fetch_sub(&b->pins[i],1);return bits;
}
static int lookup(Bio *b,unsigned id,int position){
    if(id>=BIO_CELLS){errno=EINVAL;return -1;}
    unsigned i=acquire(b);
    Bank *v=&b->banks[i];
    unsigned p=v->pos[id],bit=p*v->bits;
    int result=position?p:(v->words[bit/64]>>(bit%64))&((1u<<v->bits)-1);
    atomic_fetch_sub(&b->pins[i],1);return result;
}
int bio_read(Bio *b,unsigned id){return lookup(b,id,0);}
int bio_position(Bio *b,unsigned id){return lookup(b,id,1);}
int bio_activate(Bio *b,unsigned a,unsigned c){
    if(a>=BIO_CELLS||c>=BIO_CELLS||a==c){errno=EINVAL;return -1;}
    if(a>c){unsigned t=a;a=c;c=t;}
    b->history[b->cursor]=(Pair){a,c};
    b->cursor=(b->cursor+1)%32;
    if(b->used<32)b->used++;
    unsigned hits=0;
    for(unsigned j=0;j<b->used;j++)
        hits+=b->history[j].a==a && b->history[j].c==c;
    Bank *old=&b->banks[atomic_load(&b->active)];
    unsigned target=old->pos[a]^1,from=old->pos[c];
    if(hits<4||target==from)return 0;
    unsigned i=prepare(b);
    Bank *v=&b->banks[i];
    unsigned displaced=v->owner[target];
    v->pos[c]=target;v->owner[target]=c;
    v->pos[displaced]=from;v->owner[from]=displaced;
    pack(b,v);atomic_store(&b->active,i);
    notify_fold(b->block,v->bits,a,c,from,target);
    return 1;
}
void bio_sample(Bio *b,int temp,int avail,unsigned mask,unsigned sig,BioHook hook,void *ctx){
    unsigned prev=b->flags,f=prev;
    if(temp>=85000)f|=BIO_HOT;
    else if(temp>=0 && temp<=75000)f&=~BIO_HOT;
    if(avail>=0 && avail<=10)f|=BIO_PRESSURE;
    else if(avail>=20 && avail<=100)f&=~BIO_PRESSURE;
    b->flags=f;
    if(hook && (f&mask)==sig && (prev&mask)!=sig)hook(f,ctx);
    unsigned bits=f?2:4;
    if(bits!=bio_bits(b)){
        unsigned i=prepare(b);b->banks[i].bits=bits;
        pack(b,&b->banks[i]);atomic_store(&b->active,i);
    }
}
