#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
profile=$work/profile
cp -a /usr/share/archiso/configs/releng "$profile"
root=$profile/airootfs
dest=$root/usr/local/bin
core=$root/usr/local/lib/staxr_core
mkdir -p "$dest" "$core"
# Keep the standard Arch live console. Start Hyprland as an ordinary user.
printf '%s\n' hyprland foot mesa python python-numpy liburing numactl openmpi openucx python-mpi4py python-pyopencl rdma-core ndctl >> "$profile/packages.x86_64"
sort -u -o "$profile/packages.x86_64" "$profile/packages.x86_64"
sed -i 's/^iso_name=.*/iso_name="staxr-core"/' "$profile/profiledef.sh"
install -Dm644 /dev/stdin "$root/etc/sysusers.d/staxr.conf" <<'EOF'
u dsr - "STAXR user" /home/dsr /bin/bash
EOF
install -Dm644 /dev/stdin "$root/etc/tmpfiles.d/staxr.conf" <<'EOF'
d /home/dsr 0750 dsr dsr -
EOF
install -Dm644 /dev/stdin "$root/etc/hypr/staxr-core.lua" <<'EOF'
hl.monitor({output="", mode="preferred", position="auto", scale="auto"})
hl.bind("SUPER + Return",hl.dsp.exec_cmd("foot"))
hl.bind("SUPER + SHIFT + Q",hl.dsp.window.close())
EOF
gcc -O2 src/stats.c -o "$dest/staxr-stats"
gcc -O2 src/disk.c -o "$dest/staxr-disk"
gcc -DSTAXR_URING -O2 -std=c11 src/staxr_core/{telemetry,stark_biocore,staxr_grid}.c -pthread -lrt -luring -o "$dest/staxr-telemetry"
gcc -O3 -shared -fPIC src/staxr_core/staxr_grid.c -pthread -lrt -o "$core/libstaxr_grid.so"
gcc -O3 -DBIO_LIBRARY -shared -fPIC src/staxr_core/{telemetry,stark_biocore}.c -L"$core" -lstaxr_grid -Wl,-rpath,'$ORIGIN' -o "$core/libstaxr_biocore.so"
cp src/staxr_core/{staxr_memory_bridge,stark_biocore}.py "$core/"
install -m755 config/includes.chroot/usr/local/bin/staxr-{compute,fabric} "$dest/"
make -B -C src/staxr_core CFLAGS="-O3 -march=x86-64 -Wall -Wextra -std=c11" bench_memory bench_biocore
install -m755 src/staxr_core/bench_{memory,biocore} "$core/"
for exe in "$dest"/* "$core"/bench_*; do
    printf 'file_permissions["%s"]="0:0:755"\n' "${exe#"$root"}" >> "$profile/profiledef.sh"
done
mkarchiso -w "$work/build" -o "$PWD/out" "$profile"
