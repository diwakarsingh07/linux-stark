# Staxr OS 2.0 — Stark HUD

Staxr OS is an Arch Linux live desktop built around **Hyprland** and a Stark Industries–style heads-up interface. It boots straight into a JARVIS-themed session: a cyan HUD bar, a pinned arc-reactor core with live telemetry, the Working Lab in the centre, and a reactor-glowing lock screen. It targets laptops with integrated graphics.

Version 2 replaces the Debian 13 / live-build / Xfce + Sway session with an **archiso** image and a **Hyprland** session.

## License

Copyright © 2026 Diwakar. The [Staxr Industries Personal Proprietary License](LICENSE) requires prior written permission to use Diwakar’s original materials, including for education and research. The instructions below are for authorized users.

## Download and boot

1. Download the latest successful [ISO build](https://github.com/diwakarsingh07/linux-stark/actions/workflows/build.yml) artifact (`Dsr OS 2 iso`, the file is `Dsr-OS-2-x86_64.iso`).
2. Write it to a USB stick or attach it to a virtual machine (UEFI or BIOS).
3. At the sign-in screen choose the password for `dsr` on first boot, then sign in.
4. **STAXR Desktop** starts Hyprland and the Working Lab.

## The Stark HUD

| Surface | What it is |
| --- | --- |
| HUD bar | Floating frosted `waybar` strip: reactor status, workspaces as reactor cells, CPU/MEM/disk/temp, network, audio, battery, reactor clock |
| JARVIS overlay | Pinned bottom-right reactor core with rotating reticles, CPU and memory arcs, live uplink rate and a scrolling diagnostics line |
| Reactor gauges | Desktop arc gauges for CPU and memory next to the globe button |
| Working Lab | The centre console: network interfaces, Orbit atlas, calendar, telemetry, JARVIS console |
| Sign-in | Stark HUD GTK greeter (`greetd` + `gtkgreet` in `cage`) with the black BMW night wallpaper |
| Lock screen | `hyprlock` reactor ring, `$TIME`, passcode field and "Stark Industries · authorized personnel only" |
| Launcher | `fuzzel` command console (`◈` prompt) |
| Console | `kitty` with the reactor palette, glass opacity and powerline tabs |

Visual language: reactor cyan `#00f0ff` on near-black `#050a0e`, 14 px rounded windows, 7 px three-pass blur with vibrancy, cyan glow shadows, 45° gradient borders, spring animations, and a black BMW with red headlights as the wallpaper.

## Hyprland shortcuts

Super is the Windows-logo key on most PC keyboards.

| Shortcut | Action |
| --- | --- |
| Super + Return | Open the kitty console |
| Super + D | Open the command console (fuzzel) |
| Super + H | Open Working Lab |
| Super + G | Open Staxr Orbit atlas |
| Super + E | Open the file browser |
| Super + B | Open Firefox with the Stark HUD profile |
| Super + J | Open the JARVIS command prompt |
| Super + L | Lock the session (reactor lock screen) |
| Super + F / V / P | Fullscreen / float / pseudo |
| Super + 1…0 | Switch workspace |
| Super + Shift + 1…0 | Move the window to a workspace |
| Super + Shift + Q | Close the session |
| Super + S | Scratchpad ("magic" workspace) |
| Print / Super + Print | Screenshot to the clipboard |

## Orbit and JARVIS

Drag the globe to rotate the offline atlas. Open **Instruments** to search satellite catalogues, display predicted ground tracks, inspect terrain, or load news, weather and transport feeds. Low Detail is the default; High Detail raises rendering resolution and orbit samples. Online layers depend on their providers. World AIS needs an `AISSTREAM_API_KEY` in the app environment. Saved Routes replays observations recorded locally.

JARVIS runs a fixed set of commands, including `status`, `network` and `orbit`. For optional diagnostics and forensics packages, run `sudo staxr-install-tools` in the live session.

## Privacy

`nftables` drops unsolicited inbound traffic, AppArmor-style kernel hardening sysctls are applied, and NetworkManager randomizes MAC addresses for Wi-Fi and Ethernet connections. Firefox's Stark profile uses DNS-over-HTTPS. The optional Tor Browser path uses `torbrowser-launcher` and is not installed on the image.

To check a booted image: `systemctl status greetd NetworkManager nftables`, `sudo nft list ruleset`, `sysctl kernel.kptr_restrict`, and `hyprctl version`.

## Build from source

On any Arch Linux system (or the `archlinux:latest` container), allow at least 15 GB of free disk space and an internet connection:

```sh
sudo pacman -Sy --needed archiso gcc git
git clone https://github.com/diwakarsingh07/linux-stark.git
cd linux-stark
sudo bash build.sh
```

The ISO appears in `out/`. `build.sh` compiles the native cores into the profile, writes the owner marker, then runs `mkarchiso`. To build on GitHub, open **Build Dsr OS 2 live ISO**, select **Run workflow**, and download the `Dsr OS 2 iso` artifact from the successful run. The separate **Desktop verification** workflow checks the Hyprland profile in Arch: Python syntax, shell syntax, `luac -p` on `hyprland.lua`, the waybar config and the C cores.

### Profile layout

```
archiso/
  profiledef.sh              ISO identity, boot modes, file permissions
  packages.x86_64            Arch packages (Hyprland, waybar, greetd, apps)
  pacman.conf                build-time pacman configuration
  efiboot/ syslinux/ grub/   systemd-boot, syslinux and GRUB menus
  airootfs/
    etc/greetd/              greetd + gtkgreet sign-in and its CSS
    etc/skel/                the Stark HUD dotfiles copied to new accounts
    etc/systemd/system/      first-boot account setup, enabled services
    usr/local/bin/           Working Lab, Orbit, JARVIS, reactor and launchers
    usr/share/staxr/orbit/   offline atlas data and feed loaders
    usr/share/backgrounds/   black BMW wallpaper (`bmw-red.jpg`)
src/                         native telemetry, disk and grid cores
```

### Editing the HUD

- Session: `~/.config/hypr/hyprland.lua` (Hyprland 0.55+ Lua API). It reloads on save; `hyprctl reload` forces it.
- Bar: `~/.config/waybar/config.jsonc` and `style.css`.
- Lock screen: `~/.config/hypr/hyprlock.conf`; idle: `hypridle.conf`; wallpaper: `hyprpaper.conf`.
- Console: `~/.config/kitty/kitty.conf`; launcher: `~/.config/fuzzel/fuzzel.ini`.
- Accents: `~/.config/gtk-3.0/gtk.css` and `~/.config/gtk-4.0/gtk.css`.
- System-wide look (greeter, wallpaper path, skeleton): `archiso/airootfs/`.

### Status of version 2

Shipped: Arch base, Hyprland session, HUD bar, JARVIS overlay, reactor gauges, Working Lab, Orbit atlas, GTK sign-in, lock screen, launcher, console, wallpaper, build script and CI.

Not carried over from 1.x: the signed self-update client (`dpkg` + Sigstore), the VirtualBox settings-disk persistence flow, and the LightDM greeter package. Arch packages its own software, so update delivery and persistence need to be designed again before they return.
