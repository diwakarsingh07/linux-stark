"""A read-only adaptive working set over an open four-bit staxr_memory_bridge.Grid."""
import ctypes as C
import os
import threading
from pathlib import Path

lib = C.CDLL(str(Path(__file__).with_name("libstaxr_biocore.so").resolve()), use_errno=True)
P, U, I = C.c_void_p, C.c_uint, C.c_int
Hook = C.CFUNCTYPE(None, U, P)
for name, result, args in [
    ("open", P, [C.c_uint64]), ("close", None, [P]), ("refresh", I, [P]),
    ("read", I, [P,U]), ("position", I, [P,U]), ("bits", U, [P]),
    ("activate", I, [P,U,U]), ("sample", None, [P,I,I,U,U,Hook,P]),
    ("listen", I, [P,I,I,U,U,Hook,P]),
]:
    fn = getattr(lib, "bio_" + name)
    fn.argtypes, fn.restype = args, result

def checked(result):
    if result < 0:
        error = C.get_errno()
        raise OSError(error, os.strerror(error))
    return result

class Core:
    """Use with an open Grid. Finish listener/readers before exiting the context."""
    def __init__(self, grid, block=0):
        if grid.bits != 4 or not 0 <= block < 2**64:
            raise ValueError("Expected a four-bit grid and unsigned block index")
        self.grid = grid
        self.writer = threading.Lock()
        self.handle = lib.bio_open(block)
        if not self.handle:
            checked(-1)

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        lib.bio_close(self._ptr())
        self.handle = None

    def _ptr(self):
        if not self.handle:
            raise ValueError("Core is closed")
        return self.handle

    @staticmethod
    def _id(value):
        if not 0 <= value < 1024:
            raise ValueError("Expected block-local Morton ID in [0,1023]")
        return value

    def read(self, cell):
        return checked(lib.bio_read(self._ptr(), self._id(cell)))

    @property
    def bits(self):
        return lib.bio_bits(self._ptr())

    def activate(self, a, b):
        with self.writer:
            return bool(checked(lib.bio_activate(self._ptr(), self._id(a), self._id(b))))

    def refresh(self):
        with self.writer:
            checked(lib.bio_refresh(self._ptr()))

    def listen_once(self, callback, mask=2, signature=2):
        """Consume one real ring sample. Callbacks may read, but must not mutate the core."""
        errors = []
        def dispatch(flags, _):
            try:
                callback(flags)
            except BaseException as error:
                errors.append(error)
        with self.writer:
            result = lib.bio_listen(self._ptr(), 1, 0, mask, signature, Hook(dispatch), None)
        if errors:
            raise errors[0]
        if result:
            raise RuntimeError("Telemetry sampler failed")
