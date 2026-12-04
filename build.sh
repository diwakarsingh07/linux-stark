#!/bin/bash
# STAXR OS 2.0 - Arch Linux + Hyprland live image
set -euo pipefail
cd "$(dirname "$0")"

if [ "$(id -u)" != 0 ] && ! unshare --user --map-root-user true 2>/dev/null; then
    echo "Run as root, or with user namespaces available for mkarchiso." >&2
    exit 2
fi
command -v mkarchiso >/dev/null || {
    echo "Install archiso first: sudo pacman -S archiso" >&2
    exit 2
}

# --- native cores -----------------------------------------------------------
bin=archiso/airootfs/usr/local/bin
core=archiso/airootfs/usr/local/lib/staxr_core
mkdir -p "$bin" "$core"

case "$(uname -m)" in
    x86_64)  baseline=(-march=x86-64 -mtune=generic) ;;
    aarch64) baseline=(-march=armv8-a) ;;
    *) echo "Unsupported builder architecture: $(uname -m)" >&2; exit 2 ;;
esac

gcc -O2 -Wall -Wextra -Werror src/stats.c -o "$bin/staxr-stats"
gcc -O2 -Wall -Wextra -Werror src/disk.c -o "$bin/staxr-disk"
gcc -O2 -std=c11 "${baseline[@]}" -Wall -Wextra -Werror \
    src/staxr_core/{telemetry,stark_biocore,staxr_grid}.c -pthread -lrt -o "$bin/staxr-telemetry"

gcc -O3 -std=c11 "${baseline[@]}" -shared -fPIC -pthread \
    src/staxr_core/staxr_grid.c -lrt -o "$core/libstaxr_grid.so"
gcc -O3 -std=c11 "${baseline[@]}" -DBIO_LIBRARY -shared -fPIC \
    src/staxr_core/{telemetry,stark_biocore}.c -L"$core" -lstaxr_grid \
    -Wl,-rpath,'$ORIGIN' -o "$core/libstaxr_biocore.so"
install -m 644 src/staxr_core/{staxr_memory_bridge,stark_biocore}.py "$core/"

# --- owner marker for the JARVIS greeting ----------------------------------
mkdir -p archiso/airootfs/etc/staxr
printf 'Diwakar\n' > archiso/airootfs/etc/staxr/owner
chmod 0444 archiso/airootfs/etc/staxr/owner

# --- build ------------------------------------------------------------------
rm -rf work
mkarchiso -v -w work -o out archiso
echo
echo "ISO written to $(pwd)/out"
