#!/bin/bash
set -eu
cd "$(dirname "$0")"
test "$(id -u)" = 0
lb config --mirror-bootstrap https://deb.debian.org/debian --mirror-chroot https://deb.debian.org/debian --mode debian --distribution trixie --architectures amd64 --binary-images iso-hybrid --debian-installer none --archive-areas "main non-free-firmware" --bootappend-live "boot=live components quiet splash"
dest=config/includes.chroot/usr/local/bin
mkdir -p "$dest"
gcc -O2 -Wall -Wextra -Werror src/stats.c -o "$dest/staxr-stats"
gcc -O2 -Wall -Wextra -Werror src/disk.c -o "$dest/staxr-disk"
chmod +x "$dest"/staxr-*
lb build
