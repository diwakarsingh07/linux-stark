# Stark OS
A Debian live-build distribution for amd64 with Sway, Waybar and a native telemetry collector. Build on a clean Debian 13 amd64 machine with at least 15 GB free:
```sh
sudo apt update
sudo apt install live-build debootstrap gcc
sudo bash build.sh
```
Boot live-image-amd64.hybrid.iso in a VM first. Select the Sway session in LightDM if prompted. Super+Enter opens a terminal, Super+D opens the launcher, Super+B opens Firefox, Super+T opens the SOCKS profile. Tor must finish bootstrapping before the SOCKS profile can load pages. This profile is a Firefox proxy configuration, not Tor Browser. Super+J opens the assistant command prompt. A voice frontend can invoke the same dispatcher with a single intent. No disk installer is enabled.
