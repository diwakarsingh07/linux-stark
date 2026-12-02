#ifndef STAXR_BIOCORE_H
#define STAXR_BIOCORE_H
#include <stdint.h>
/* Single writer (serialize mutation calls), concurrent readers. Close after joining readers.
   One active working set of 1024 consecutive Morton IDs from a four-bit source.
   Projections preserve the source. Changes there become visible on refresh. */
enum { BIO_CELLS=1024, BIO_HOT=1, BIO_PRESSURE=2 };
typedef struct Bio Bio;
typedef void (*BioHook)(unsigned flags,void *context);
Bio *bio_open(uint64_t block);
void bio_close(Bio *b);
int bio_refresh(Bio *b);
int bio_read(Bio *b,unsigned id);
int bio_position(Bio *b,unsigned id);
unsigned bio_bits(Bio *b);
int bio_activate(Bio *b,unsigned a,unsigned c);
void bio_sample(Bio *b,int temperature_mc,int available_pct,unsigned mask,
                unsigned signature,BioHook hook,void *context);
#endif
