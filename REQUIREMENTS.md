# TITAN OS — System & Platform Requirements

> **Version:** `0.3.0` · **Repository:** `https://github.com/Ffee2/TITAN-OS-UPGRADEDV.-2-`

---

## 1. Android (Termux + ARM64 PRoot)

### Minimum Requirements (CLI + Native C11 Engine)
- Android device with **Termux** (F-Droid / GitHub build recommended)
- Architecture: `aarch64` (`arm64`), `armhf`, or `x86_64`
- Internet connection
- Packages: `git`, `clang`, `make`, `fastfetch`, `tar`

### Additional Requirements (PRoot Linux + Graphical Desktop)
- `proot-distro` (ARM64 Debian 13 Trixie container, ~1.1–2.0 GB storage)
- ~250–600 MB extra storage depending on desktop choice (`xfce`, `lxqt`, `i3`, `openbox`, `gnome`, `kde`, `cinnamon`, `sway`, `mutter`)
- Graphical viewer:
  - **Browser (noVNC, default):** Any modern mobile browser at `http://127.0.0.1:6080/vnc.html`
  - **VNC Client:** Any VNC app connecting to `127.0.0.1:5901`
  - **Termux:X11 (optional):** Termux:X11 Android app + `pkg install x11-repo && pkg install termux-x11-nightly`

### Quick Install
```bash
pkg update -y && pkg install -y git clang make proot-distro fastfetch tar
git clone https://github.com/Ffee2/TITAN-OS-UPGRADEDV.-2-.git
cd TITAN-OS-UPGRADEDV.-2-
make
bash install-android.sh
bash fastfetch/install.sh -y
bash terminal/setup.sh
bash android/setup.sh --desktop xfce --with-desktop
```

---

## 2. Laptop / PC Linux (Debian, Ubuntu, Arch Linux)

### Native CLI & Desktop Manager Installation
- **Supported distros:** Debian, Ubuntu (or Debian-based), Arch Linux (or Arch-based)
- **Architectures:** `x86_64` (`amd64`) or `aarch64` (`arm64`)
- **Privileges:** `sudo` / root access for system-wide install into `/opt/titan-os` and `/usr/local/bin`
- **Dependencies:**
  - Debian / Ubuntu: `git`, `clang` (or `gcc`), `make`, `fastfetch`
  - Arch Linux: `git`, `clang` (or `gcc`), `make`, `fastfetch`, `pacman` / `pacman-conf`

### Bootable PC Live-ISO Builder (`pc/build-iso.sh`)
- **Staging manifests (`--prepare-only`):** Works on any host (including Termux) using `titan-native`
- **Building a Debian Live ISO (`--distro debian`):**
  - Debian/Ubuntu host as root (`sudo`)
  - Packages: `live-build`, `debootstrap`, `xorriso`, `squashfs-tools`
- **Building an Arch Live ISO (`--distro arch`):**
  - Arch Linux host as root (`sudo`)
  - Packages: `archiso`, `xorriso`, `squashfs-tools`
- **Testing Built ISOs in QEMU (`pc/test-qemu.sh`):**
  - `qemu-system-x86_64` (with optional `/dev/kvm`) or `qemu-system-aarch64`

---

## Important Scope Notes

- **On Android (Termux):** Termux and `proot-distro` share the device's Android Linux kernel (`uname -r` reports the host kernel). TITAN OS never replaces Android's kernel or bootloader.
- **On PC / Laptop:** Native `install-pc.sh` installs the TITAN OS toolkit onto your Linux system, and `pc/build-iso.sh` builds real bootable Debian or Arch Live ISOs using `live-build` or `archiso`.
