#!/bin/bash
set -eu
cd "$(dirname "$0")"
test "$(id -u)" = 0
arch=$(dpkg --print-architecture)
case "$arch" in
    amd64) baseline=(-march=x86-64 -mtune=generic); kernel=linux-image-amd64; boot=syslinux,grub-efi ;;
    arm64) baseline=(-march=armv8-a); kernel=linux-image-arm64; boot=grub-efi ;;
    *) echo "Unsupported native builder: $arch" >&2; exit 2 ;;
esac
# Expand the kernel metapackage for this builder.
sed "s/linux-image-amd64/$kernel/g" config/package-lists/staxr.packages > config/package-lists/staxr.list.chroot
lb config --mirror-bootstrap https://deb.debian.org/debian --mirror-chroot https://deb.debian.org/debian --mode debian --distribution trixie --architectures "$arch" --bootloaders "$boot" --binary-images iso-hybrid --debian-installer none --archive-areas "main non-free-firmware" --bootappend-live "boot=live components persistence persistence-label=staxr-data username=dsr noautologin quiet splash"
dest=config/includes.chroot/usr/local/bin
mkdir -p "$dest"
gcc -O2 -Wall -Wextra -Werror src/stats.c -o "$dest/staxr-stats"
gcc -O2 -Wall -Wextra -Werror src/disk.c -o "$dest/staxr-disk"
gcc -O2 -std=c11 "${baseline[@]}" -Wall -Wextra -Werror src/staxr_core/{telemetry,stark_biocore,staxr_grid}.c -pthread -lrt -o "$dest/staxr-telemetry"
core=config/includes.chroot/usr/local/lib/staxr_core
mkdir -p "$core"
gcc -O3 -std=c11 "${baseline[@]}" -shared -fPIC -pthread src/staxr_core/staxr_grid.c -lrt -o "$core/libstaxr_grid.so"
gcc -O3 -std=c11 "${baseline[@]}" -DBIO_LIBRARY -shared -fPIC src/staxr_core/{telemetry,stark_biocore}.c -L"$core" -lstaxr_grid -Wl,-rpath,'$ORIGIN' -o "$core/libstaxr_biocore.so"
install -m 644 src/staxr_core/{staxr_memory_bridge,stark_biocore}.py "$core/"
chmod +x "$dest"/staxr-*
# Register the native greeter as a Debian package so APT knows it supplies
# LightDM's greeter interface, including during subsequent package upgrades.
greeter=$(mktemp -d)
trap 'rm -rf "$greeter"' EXIT
install -Dm644 packaging/staxr-greeter/control "$greeter/DEBIAN/control"
for path in usr/share/xgreeters/staxr-login.desktop usr/local/libexec/staxr-login; do
    install -D --preserve-timestamps --mode="$(stat -c %a "config/includes.chroot/$path")" "config/includes.chroot/$path" "$greeter/$path"
done
mkdir -p config/packages.chroot
dpkg-deb --root-owner-group --build "$greeter" config/packages.chroot/staxr-greeter_1.0-1_all.deb
baseline_pkg=config/includes.chroot/var/lib/staxr-update/baseline
mkdir -p "$baseline_pkg"
updates/package 0 "$baseline_pkg/package.deb"
cp "$baseline_pkg/package.deb" config/packages.chroot/staxr-desktop_1.0_all.deb
lb build
