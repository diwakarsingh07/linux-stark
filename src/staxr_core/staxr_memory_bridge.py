"""One Grid per process. All mutations use the coordinated C API."""
import ctypes as C
import mmap
import os
from pathlib import Path

lib = C.CDLL(str(Path(__file__).with_name("libstaxr_grid.so")), use_errno=True)
u = C.c_uint32
for name, args in {
    "grid_open":[u,u,C.c_int], "grid_close":[], "grid_fd":[], "grid_bytes":[],
    "grid_read_2bit":[u,u], "grid_read_4bit":[u,u],
    "grid_write_2bit":[u,u,u], "grid_write_4bit":[u,u,u],
    "grid_scan_block8x8":[u,u,u,C.POINTER(C.c_uint64)],
    "grid_save_snapshot":[C.c_char_p], "grid_load_snapshot":[C.c_char_p],
}.items():
    getattr(lib,name).argtypes=args
lib.grid_close.restype=None
lib.grid_bytes.restype=C.c_size_t

def checked(result):
    if result < 0:
        e=C.get_errno()
        raise OSError(e,os.strerror(e))
    return result

def unsigned(value):
    if not isinstance(value,int) or not 0 <= value <= 0xffffffff:
        raise ValueError("Expected uint32")
    return value

class Grid:
    def __init__(self, side, bits, create=False):
        checked(lib.grid_open(unsigned(side),unsigned(bits),bool(create)))
        self.bits=bits
        self._map=None
        try:
            fd=checked(lib.grid_fd())
            try:
                self._map=mmap.mmap(fd,lib.grid_bytes(),access=mmap.ACCESS_WRITE)
            finally:
                os.close(fd)
            self._payload=C.c_uint64.from_buffer(self._map,64)
        except BaseException:
            self.close()
            raise

    def _active(self):
        if self._map is None:
            raise ValueError("Grid is closed")

    def read(self,x,y):
        self._active()
        return checked(getattr(lib,f"grid_read_{self.bits}bit")(unsigned(x),unsigned(y)))

    def write(self,x,y,value):
        self._active()
        checked(getattr(lib,f"grid_write_{self.bits}bit")(unsigned(x),unsigned(y),unsigned(value)))

    def scan_8x8(self,x,y,value):
        self._active()
        mask=C.c_uint64()
        checked(lib.grid_scan_block8x8(unsigned(x),unsigned(y),unsigned(value),C.byref(mask)))
        return mask.value

    def save_snapshot(self,path):
        self._active()
        checked(lib.grid_save_snapshot(os.fsencode(path)))

    def load_snapshot(self,path):
        self._active()
        checked(lib.grid_load_snapshot(os.fsencode(path)))

    def close(self):
        if hasattr(self,"_payload"):
            del self._payload
        if self._map is not None:
            self._map.close()
            self._map=None
        if not getattr(self,"_closed",False):
            lib.grid_close()
            self._closed=True

    def __enter__(self):
        return self

    def __exit__(self,*exc):
        self.close()
