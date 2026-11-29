#!/bin/bash
set -eu
cd "$(dirname "$0")"
test "$(id -u)" = 0
lb config --mode debian --distribution trixie --architectures amd64 --binary-images iso-hybrid --debian-installer none --archive-areas "main non-free-firmware" --bootappend-live "boot=live components"
dest=config/includes.chroot/usr/local/bin
mkdir -p "$dest"
gcc -O2 -Wall -Wextra -Werror src/stats.c -o "$dest/stark-stats"
chmod +x "$dest"/stark-*
chmod +x config/hooks/live/*.hook.chroot
lb build
