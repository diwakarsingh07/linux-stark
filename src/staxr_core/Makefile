CC ?= cc
CFLAGS ?= -O3 -march=native -Wall -Wextra -std=c11
LDLIBS += -pthread -lrt
all: libstaxr_grid.so bench_memory
libstaxr_grid.so: staxr_grid.c staxr_grid.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -shared -fPIC $(LDFLAGS) -o $@ $< $(LDLIBS)
bench_memory: bench_memory.c staxr_grid.h libstaxr_grid.so
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $< -L. -lstaxr_grid -Wl,-rpath,'$$ORIGIN' $(LDLIBS)
clean:
	rm -f libstaxr_grid.so bench_memory libstaxr_biocore.so bench_biocore
.PHONY: all clean

BIO_SRC = stark_biocore.c telemetry.c
all: libstaxr_biocore.so bench_biocore
libstaxr_biocore.so: $(BIO_SRC) stark_biocore.h staxr_grid.h libstaxr_grid.so
	$(CC) $(CPPFLAGS) $(CFLAGS) -DBIO_LIBRARY -shared -fPIC $(LDFLAGS) -o $@ $(BIO_SRC) -L. -lstaxr_grid -Wl,-rpath,'$$ORIGIN' $(LDLIBS)
bench_biocore: bench_biocore.c libstaxr_biocore.so
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $< -L. -lstaxr_biocore -lstaxr_grid -Wl,-rpath,'$$ORIGIN' $(LDLIBS)
