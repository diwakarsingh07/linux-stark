#ifndef STAXR_GRID_H
#define STAXR_GRID_H
#include <stddef.h>
#include <stdint.h>
#define MAX_SHM_BYTES (128u * 1024u * 1024u)
#define GRID_NAME "/staxr_agi_grid"
/* Debian amd64, single active square power-of-two grid per process.
   All clients must use this API for writes. Reopen after fork (do not fork
   while another thread is inside the library). Return -1 and set errno on
   error; reads otherwise return the cell value. Close never unlinks. */
int grid_open(uint32_t side, unsigned bits, int create_exclusive);
void grid_close(void);
int grid_fd(void); /* owned duplicate for Python's mmap; caller closes */
size_t grid_bytes(void); /* mapped bytes including 64-byte header */
uint64_t xy_to_morton(uint32_t x,uint32_t y);
void morton_to_xy(uint64_t m,uint32_t *x,uint32_t *y);
/* Atomic Morton-order payload word. A sequence of loads can span a restore. */
int grid_read_word(uint64_t word,uint64_t *out);
int grid_read_2bit(uint32_t x,uint32_t y);
int grid_write_2bit(uint32_t x,uint32_t y,unsigned value);
int grid_read_4bit(uint32_t x,uint32_t y);
int grid_write_4bit(uint32_t x,uint32_t y,unsigned value);
/* Bit j*8+i in result indicates a match at (x+i,y+j). */
int grid_scan_block8x8(uint32_t x,uint32_t y,unsigned value,uint64_t *result);
int grid_save_snapshot(const char *filepath);
int grid_load_snapshot(const char *filepath);
#endif
