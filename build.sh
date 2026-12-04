#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
[[ $(id -u) == 0 && $(uname -m) == x86_64 ]]
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
profile=$work/profile
cp -a /usr/share/archiso/configs/releng "$profile"
root=$profile/airootfs
base=config/includes.chroot
cat arch/packages >> "$profile/packages.x86_64"
sort -u -o "$profile/packages.x86_64" "$profile/packages.x86_64"
sed -i 's/^iso_name=.*/iso_name="staxr-arch"/;s/^iso_application=.*/iso_application="STAXR Hyprland Live"/' "$profile/profiledef.sh"
# Preserve releng boot loaders and initramfs while replacing its rescue login.
units=$root/etc/systemd/system
rm -f "$units/getty@tty1.service.d/autologin.conf" "$units/multi-user.target.wants/"{sshd,iwd,systemd-networkd}.service "$units/sockets.target.wants/systemd-networkd.socket" "$units/network-online.target.wants/systemd-networkd-wait-online.service" "$units/dbus-org.freedesktop.network1.service" "$root/etc/systemd/logind.conf.d/do-not-suspend.conf"
sed -i 's/^root::/root:!:/' "$root/etc/shadow"
for path in usr/local/bin usr/local/libexec usr/share/staxr usr/share/backgrounds/staxr usr/share/applications usr/share/xgreeters usr/share/polkit-1/actions etc/NetworkManager etc/sysctl.d etc/lightdm etc/systemd/system; do
    mkdir -p "$root/$path"
    cp -a "$base/$path/." "$root/$path/"
done
install -Dm644 "$base/etc/nftables.conf" "$root/etc/nftables.conf"
install -Dm644 "$base/usr/lib/firefox-esr/distribution/policies.json" "$root/usr/lib/firefox/distribution/policies.json"
install -Dm644 arch/hypr/border.frag "$root/usr/share/hypr/shaders/border.frag"
install -Dm644 arch/hypr/hyprland.lua "$root/etc/skel/.config/hypr/hyprland.lua"
install -Dm644 arch/waybar/config "$root/etc/skel/.config/waybar/config"
install -Dm644 arch/waybar/style.css "$root/etc/skel/.config/waybar/style.css"
dest=$root/usr/local/bin
install -Dm644 arch/coastlines.json "$root/usr/share/staxr/coastlines.json"
for script in staxr-quick staxr-lab-tools staxr-profile staxr-recover staxr-control staxr-update staxr-reactor; do install -m755 "arch/$script" "$dest/"; done
install -d "$root/etc/plymouth" "$root/usr/share/plymouth/themes"
cp -a "$base/usr/share/plymouth/themes/staxr" "$root/usr/share/plymouth/themes/"
printf '[Daemon]\nTheme=staxr\n' > "$root/etc/plymouth/plymouthd.conf"
sed -i 's/base udev /base udev plymouth /' "$root/etc/mkinitcpio.conf.d/archiso.conf"
find "$profile/syslinux" "$profile/grub" "$profile/efiboot" -type f \( -name '*.cfg' -o -name '*.conf' \) -exec sed -i '/accessibility=on/!s/archisobasedir=/quiet splash archisobasedir=/' {} +
sed -i 's/Checking GitHub/Checking Arch mirrors/;s/"boot=live" in Path("\/proc\/cmdline").read_text().split()/any(arg.startswith("archisobasedir=") for arg in Path("\/proc\/cmdline").read_text().split())/' "$dest/staxr-update-center"
install -Dm644 "$base/etc/issue" "$root/etc/issue"
install -Dm644 arch/welcome.bash "$root/etc/staxr/welcome.bash"
printf '\nsource /etc/staxr/welcome.bash\n' >> "$root/etc/skel/.bashrc"
bash arch/bundle-tor-browser "$root"
sed -i 's/exec firefox-esr /exec firefox /' "$dest/staxr-browser"
sed -i 's/x-terminal-emulator/foot/g' "$dest/staxr-hud"
sed -i 's/user-session=xfce/user-session=hyprland/' "$root/etc/lightdm/lightdm.conf.d/80-staxr.conf"
sed -i '/^for name, title, path in /,/)):$/c\for name, title, path in [("hyprland","STAXR Hyprland","/usr/share/wayland-sessions/hyprland.desktop")]:' "$root/usr/local/libexec/staxr-login"
sed -i '/^set -eu$/a\if ! id dsr >/dev/null 2>\&1; then useradd -m -s /bin/bash dsr; fi' "$root/usr/local/libexec/staxr-account-setup"
sed -i 's/After=live-config.service /After=/' "$units/staxr-account-setup.service"
ln -sfn /usr/lib/systemd/system/lightdm.service "$units/display-manager.service"
ln -sfn /usr/lib/systemd/system/graphical.target "$units/default.target"
for service in NetworkManager nftables tor bluetooth; do ln -sfn "/usr/lib/systemd/system/$service.service" "$units/multi-user.target.wants/$service.service"; done
gcc -O2 src/stats.c -o "$dest/staxr-stats"
gcc -O2 src/disk.c -o "$dest/staxr-disk"
core=$root/usr/local/lib/staxr_core
mkdir -p "$core"
gcc -DSTAXR_URING -O2 -std=c11 src/staxr_core/{telemetry,stark_biocore,staxr_grid}.c -pthread -lrt -luring -o "$dest/staxr-telemetry"
gcc -O3 -shared -fPIC src/staxr_core/staxr_grid.c -pthread -lrt -o "$core/libstaxr_grid.so"
gcc -O3 -DBIO_LIBRARY -shared -fPIC src/staxr_core/{telemetry,stark_biocore}.c -L"$core" -lstaxr_grid -Wl,-rpath,'$ORIGIN' -o "$core/libstaxr_biocore.so"
cp src/staxr_core/{staxr_memory_bridge,stark_biocore}.py "$core/"
# Archiso overrides overlay modes unless explicitly declared.
for path in "$dest"/staxr-* "$root"/usr/local/libexec/staxr-*; do
    printf 'file_permissions["%s"]="0:0:755"\n' "${path#"$root"}" >> "$profile/profiledef.sh"
done
make -C src/staxr_core CFLAGS="-O3 -march=x86-64 -Wall -Wextra -std=c11" bench_memory bench_biocore
install -m755 src/staxr_core/bench_{memory,biocore} "$core/"
mkdir -p "$root/etc/systemd"
printf '[zram0]\nzram-size = min(ram / 2, 4096)\nswap-priority = 100\n' > "$root/etc/systemd/zram-generator.conf"
printf '[Unit]\nDescription=STAXR automatic power profile\nAfter=power-profiles-daemon.service\n[Service]\nExecStart=/usr/local/bin/staxr-profile\nRestart=on-failure\n' > "$units/staxr-profile.service"
ln -s ../staxr-profile.service "$units/multi-user.target.wants/staxr-profile.service"
mkarchiso -w "$work/build" -o "$PWD/out" "$profile"
