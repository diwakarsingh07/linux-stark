# Stark OS ~ use at ur own risk
A Debian live-build distribution for amd64 with Sway, Waybar and a native telemetry collector. Build on a clean Debian 13 amd64 machine with at least 15 GB free:
```sh
sudo apt update
sudo apt install live-build debootstrap gcc libc6-dev
sudo bash build.sh
```
Boot live-image-amd64.hybrid.iso in a VM first. Select the Sway session in LightDM if prompted. Super+Enter opens a terminal, Super+D opens the launcher, Super+B opens Firefox, Super+T opens the SOCKS profile. Tor must finish bootstrapping before the SOCKS profile can load pages. This profile is a Firefox proxy configuration, not Tor Browser. Super+J opens the assistant command prompt. A voice frontend can invoke the same dispatcher with a single intent. No disk installer is enabled.

Super+H opens the HUD. The map is a schematic backdrop; the graph measures local throughput. The disk counter aggregates whole physical block devices. MAC randomization applies to NetworkManager-managed profiles. Run `sudo stark-install-tools` for the optional forensics and diagnostics packages. The base image uses Debian packages only.

## Verification on a disposable VM
Check `systemctl status nftables NetworkManager tor@default`, `sudo nft list ruleset`, `sysctl kernel.kptr_restrict`, and Firefox's about:policies. Compare the interface address across reconnects. Confirm the proxy profile stops loading new sites when Tor is stopped. Test Wi-Fi, graphics, suspend, and memory use on the target laptop before installing anything to disk.
