# STAXR OS · Arch / Hyprland migration

Build the x86_64 live image on Arch Linux with `sudo pacman -Syu archiso base-devel git` and `sudo bash build.sh`. The ISO is written to `out/`. Boot it and choose a password for `dsr`. A nonpersistent live boot loses changes on restart.

The Arch profile overlays the shared STAXR applications, splash, greeter and C telemetry from `config/includes.chroot` and `src/` onto archiso releng. Hyprland starts the Working Lab and Waybar. Super+Return opens Foot, Super+E opens Thunar, Super+G opens Marble, and Super+U opens Updates. Arch system updates use pacman. Existing Debian installations require a fresh boot image to switch distributions. The earlier Debian documentation follows for legacy builds.

---

# Staxr OS

Staxr OS is a Debian 13 amd64 and arm64 live desktop with Xfce and an optional Sway session. Its native Working Lab puts a network view, calendar or interactive globe in the centre and keeps CPU, memory, disk and network readings visible alongside it. The desktop targets laptops with integrated graphics, including 11th-generation Intel Core i3 systems.

## License

Copyright © 2026 Diwakar. The [Staxr Industries Personal Proprietary License](LICENSE) requires prior written permission to use Diwakar’s original materials, including for education and research. The instructions below are for authorized users.

## Download and boot

1. Download your architecture from the latest successful [ISO build](https://github.com/diwakarsingh07/linux-stark/actions/workflows/build.yml). For Intel PCs select amd64.
2. Extract and attach the ISO to the virtual optical drive. Attach the optional settings disk before first boot.
3. Select STAXR Desktop at sign-in. Open Working Lab from the dock.

## Sway desktop shortcuts

Super is the Windows-logo key on most PC keyboards.

| Shortcut | Action |
| --- | --- |
| Super + H | Open Working Lab |
| Super + G | Open Staxr Orbit in a separate window |
| Super + Enter | Open the foot terminal with the MR.DSR greeting |
| Super + D | Open the launcher |
| Super + B | Open Firefox ESR for direct browsing |
| Super + T | Open the bundled Tor Browser |
| Super + J | Open the JARVIS command prompt |
| Super + Shift + Q | Close the focused window |

## Orbit and JARVIS

Drag the globe to rotate the offline atlas. Open **Instruments** to search satellite catalogues, display predicted ground tracks, inspect terrain, or load news, weather and transport feeds. Low Detail is the default. High Detail increases rendering resolution and the number of orbit samples. Online layers depend on their providers. World AIS needs an `AISSTREAM_API_KEY` in the app environment. Saved Routes replays observations recorded locally.

JARVIS runs a fixed set of commands, including `status`, `network` and `orbit`. For optional diagnostics and forensics packages, run `sudo staxr-install-tools` in the live session.

## Privacy and verification

The build checks the official Tor Browser archive against the Tor Browser Developers signing key. Tor Browser connects through Tor; Firefox's direct profile and other applications use their own network connections. The image configures nftables, AppArmor, kernel hardening and MAC randomization for NetworkManager connections.

To check a booted image, inspect `systemctl status nftables apparmor NetworkManager`, `sudo nft list ruleset`, `sudo aa-status` and Firefox's `about:policies`. Confirm browser connectivity and DNS behaviour separately for each browser.

## Build from source

On a clean Debian 13 amd64 system, allow at least 15 GB of free disk space and an internet connection:

```sh
sudo apt update
sudo apt install git live-build debootstrap gcc libc6-dev
git clone https://github.com/diwakarsingh07/linux-stark.git
cd linux-stark
sudo bash build.sh
```

The ISO appears in the repository root. To build on GitHub, open **Build Staxr live ISO**, select **Run workflow**, and download `staxr-amd64` from the successful run's Artifacts section. The separate Working Lab verification workflow exercises the desktop on a virtual display. [ISO workflow](https://github.com/diwakarsingh07/linux-stark/actions/workflows/build.yml) · [Desktop verification](https://github.com/diwakarsingh07/linux-stark/actions/workflows/verify-lab.yml)

### STAXR updates from GitHub

Push desktop changes to main under `config/includes.chroot/usr/local/bin` or
`config/includes.chroot/usr/share/staxr/orbit`. GitHub Actions packages the six desktop
launchers and Orbit data, tests a package upgrade and downgrade, then publishes
a numbered GitHub Release with a Sigstore bundle. The client checks the signing
workflow identity and main branch before handing the package to dpkg.

Open **Updates** in Working Lab or run `staxr-update check`. In an administrator
shell use `staxr-update apply` or `staxr-update rollback`, then reopen Working Lab.
On live media add `--live-session` to explicitly change the overlay. Booting
without persistence discards that overlay. Changes to the kernel, drivers, core
libraries, updater or login system are delivered in the full architecture-specific
ISO from the Build Staxr live ISO workflow. Existing ISOs need one replacement
with an updater-enabled build.

Working Lab → Updates now opens a graphical update center. Check the release,
download its signed desktop and sign-in packages, then install the cached
version. The active local user authenticates for these two operations. Login
changes take effect the next time the greeter starts. On live media, keep the
VM running unless persistence is configured. Kernel and boot image changes
still use the full ISO. Existing updater-equipped images can bootstrap the
new client using the previous privileged desktop apply command.

### STAXR desktop and saved sessions

Select STAXR Desktop at sign-in for Xfce, Thunar, Settings, a searchable Start
menu and a centred launcher panel. The upper panel restores minimized windows and
opens the session power dialog. Sleep availability depends on the machine.
The desktop telemetry overlay displays actual CPU, memory and disk readings.
Sway remains selectable.

For VirtualBox persistence download the settings-disk artifact from the same
ISO build. Extract the VDI once and attach it as an existing SATA hard disk
with the VM powered off. Keep the ISO in the optical drive and boot from it.
Set the password on the first boot with that VDI attached. Subsequent live
boots reuse the same password, settings and files. Keep that same VDI when
updating the ISO. The disk is unencrypted; keep it private. With no matching
settings disk attached, sessions remain temporary.

### Earth and reactor gauges

Choose **Explore Earth** from Working Lab, Orbit, or the desktop gauges. Marble
opens the worldwide OpenStreetMap theme. Rotate the globe, search for a place
(include district and country for ambiguous names), then zoom for streets.
New tiles and online place searches require internet. Earth is a cartographic
globe; available village names and local detail depend on map coverage.
Orbit's offline outline view and instrument layers remain available separately.
On an older ISO install the native dependencies before applying the desktop update:

    sudo apt update
    sudo apt install marble marble-plugins python3-gi-cairo
