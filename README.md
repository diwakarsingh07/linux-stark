# Staxr OS

Staxr OS is a Debian 13 amd64 live desktop built around Sway and Waybar. Its native Working Lab puts a network view, calendar or interactive globe in the centre and keeps CPU, memory, disk and network readings visible alongside it. The desktop targets laptops with integrated graphics, including 11th-generation Intel Core i3 systems.

## License

Copyright © 2026 Diwakar. The [Staxr Industries Personal Proprietary License](LICENSE) requires prior written permission to use Diwakar’s original materials, including for education and research. The instructions below are for authorized users.

## Download and boot

1. Sign in to GitHub and [download the Staxr OS build ZIP](https://github.com/diwakarsingh07/linux-stark/actions/runs/46420669034/artifacts/15379956444) (about 1.50 GB).
2. Extract `live-image-amd64.hybrid.iso`. Attach it to a virtual machine as an optical disk and boot the live session. Select **Sway** if LightDM asks for a session. The image is live-only.
3. Working Lab is configured to open at login. Select **Orbit** to open the globe in the centre panel, or **Network** to view the local interfaces. The BMW wallpaper appears behind desktop windows.

GitHub Actions built and uploaded this image on 30 November 2026 from commit `2e2ab81`. Hardware boot, Wi-Fi, suspend and desktop performance on the target i3 still need verification. If the artifact expires, use the build instructions below. [Build log](https://github.com/diwakarsingh07/linux-stark/actions/runs/46420669034)

**SHA-256 of the downloaded ZIP** (before extraction):

```text
22e4b93b6ddab0636402dc342499d46d3f694a76eadaddea98c83d9e21eec17d
```

## Desktop shortcuts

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
