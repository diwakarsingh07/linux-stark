#!/usr/bin/env bash
# shellcheck disable=SC2034

iso_name="dsr-os"
iso_label="DSR_OS_2"
iso_publisher="Dsr OS <dsr@localhost>"
iso_application="Dsr OS 2 live desktop"
iso_version="2.0"
install_dir="staxr"
buildmodes=('iso')
bootmodes=('bios.syslinux'
           'uefi.systemd-boot')
pacman_conf="pacman.conf"
airootfs_image_type="squashfs"
airootfs_image_tool_options=('-comp' 'xz' '-Xbcj' 'x86' '-b' '1M' '-Xdict-size' '1M')
bootstrap_tarball_compression=('zstd' '-c' '-T0' '--auto-threads=logical' '--long' '-19')
kernel_params_x86_64="quiet loglevel=3 vt.global_cursor_default=0"
file_permissions=(
  ["/etc/shadow"]="0:0:400"
  ["/etc/gshadow"]="0:0:400"
  ["/etc/sudoers.d"]="0:0:750"
  ["/root"]="0:0:750"
  ["/usr/local/bin/staxr-assistant"]="0:0:755"
  ["/usr/local/bin/staxr-browser"]="0:0:755"
  ["/usr/local/bin/staxr-compute"]="0:0:755"
  ["/usr/local/bin/staxr-earth"]="0:0:755"
  ["/usr/local/bin/staxr-files"]="0:0:755"
  ["/usr/local/bin/staxr-hud"]="0:0:755"
  ["/usr/local/bin/staxr-menu"]="0:0:755"
  ["/usr/local/bin/staxr-install-tools"]="0:0:755"
  ["/usr/local/bin/staxr-orbit"]="0:0:755"
  ["/usr/local/bin/staxr-reactor"]="0:0:755"
  ["/usr/local/bin/staxr-jarvis-hud"]="0:0:755"
  ["/usr/local/libexec/staxr-account-setup"]="0:0:755"
)
