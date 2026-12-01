#!/bin/bash
set -eu
cd "$(dirname "$0")"
test "$(id -u)" = 0
lb config --mirror-bootstrap https://deb.debian.org/debian --mirror-chroot https://deb.debian.org/debian --mode debian --distribution trixie --architectures amd64 --binary-images iso-hybrid --debian-installer none --archive-areas "main non-free-firmware" --bootappend-live "boot=live components quiet splash"
dest=config/includes.chroot/usr/local/bin
mkdir -p "$dest"
gcc -O2 -Wall -Wextra -Werror src/stats.c -o "$dest/staxr-stats"
gcc -O2 -Wall -Wextra -Werror src/disk.c -o "$dest/staxr-disk"
gcc -O2 -std=c11 -march=x86-64 -mtune=generic -Wall -Wextra -Werror src/staxr_core/telemetry.c -o "$dest/staxr-telemetry"
core=config/includes.chroot/usr/local/lib/staxr_core
mkdir -p "$core"
gcc -O3 -std=c11 -march=x86-64 -mtune=generic -shared -fPIC -pthread src/staxr_core/staxr_grid.c -lrt -o "$core/libstaxr_grid.so"
install -m 644 src/staxr_core/staxr_memory_bridge.py "$core/"
chmod +x "$dest"/staxr-*
lb build
