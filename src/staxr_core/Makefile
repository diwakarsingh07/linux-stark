CC ?= cc
CFLAGS ?= -O3 -march=native -Wall -Wextra -std=c11
LDLIBS += -pthread -lrt
all: libstaxr_grid.so bench_memory
libstaxr_grid.so: staxr_grid.c staxr_grid.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -shared -fPIC $(LDFLAGS) -o $@ $< $(LDLIBS)
bench_memory: bench_memory.c staxr_grid.h libstaxr_grid.so
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $< -L. -lstaxr_grid -Wl,-rpath,'$$ORIGIN' $(LDLIBS)
clean:
	rm -f libstaxr_grid.so bench_memory
.PHONY: all clean
