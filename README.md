<div align="center">

<img src="desktop/wallpapers/titan-os.svg" alt="TITAN OS Banner" width="100%" />

# TITAN OS — Upgraded v2

### Terminal-First C11 System Toolkit · ARM64 PRoot Desktop · Debian & Arch Live-ISO Builder

**Built by BARATH**

[![Version](https://img.shields.io/badge/version-0.3.0-7c3aed?style=for-the-badge)](https://github.com/Ffee2/TITAN-OS-UPGRADEDV.-2-)
[![Core](https://img.shields.io/badge/core-C11_%2B_Bash-06b6d4?style=for-the-badge)](#-architecture)
[![Android](https://img.shields.io/badge/Android-Termux_%2B_PRoot-2ea44f?style=for-the-badge)](#-android-termux-setup)
[![Linux](https://img.shields.io/badge/Linux-Debian_%7C_Ubuntu_%7C_Arch-f59e0b?style=for-the-badge)](#-laptop--pc-linux-setup)
[![License](https://img.shields.io/badge/license-MIT-64748b?style=for-the-badge)](LICENSE)

[Download ZIP](https://github.com/Ffee2/TITAN-OS-UPGRADEDV.-2-/archive/refs/heads/main.zip) · [Android Termux Setup](#-android-termux-setup) · [Laptop / PC Linux Setup](#-laptop--pc-linux-setup) · [Desktop Environments](#-supported-desktops--window-managers) · [Command Reference](#-command-reference)

</div>

---

## Preview

<div align="center">
  <img src="screenshots/Screenshot_20261108_114858_Termux.jpg" alt="TITAN OS running in Termux" width="85%" />
</div>

---

## Architecture

TITAN OS `0.3.0` combines a zero-warning **C11 native engine** (`titan-native`), a unified **`tit` / `titan` / `ti` CLI**, an **ARM64 PRoot Debian desktop launcher** (TigerVNC + noVNC + Termux:X11) for Android, and a **Debian (`live-build`) / Arch (`archiso`) Live-ISO builder** for Laptop & PC systems.

```mermaid
flowchart LR
    U["tit / titan / ti CLI"] --> N["titan-native (C11 Engine)"]
    U --> T["Android Termux"]
    U --> L["Laptop / PC Linux"]
    T --> P["proot-distro Debian 13 (ARM64)"]
    P --> G["titan-session + TigerVNC / noVNC / X11"]
    L --> I["install-pc.sh (Native Toolkit)"]
    L --> B["pc/build-iso.sh (Debian live-build / Arch archiso)"]
    B --> Q["QEMU (pc/test-qemu.sh) / Live USB"]
```

| Component | Path | Description |
|---|---|---|
| **`tit`** | [`titan/bin/tit`](titan/bin/tit) | Primary launcher (`tit` enters PRoot Debian on Termux, `tit gui` starts desktop, `tit <cmd>` forwards to `titan`) |
| **`titan`** | [`titan/bin/titan`](titan/bin/titan) | System diagnostics, hardware/security probes, desktop manager, and Live-ISO CLI |
| **`ti`** | [`ti/bin/ti`](ti/bin/ti) | Unified package manager wrapper (APT on Debian/Termux, Pacman on Arch) |
| **`titan-native`** | [`src/main.c`](src/main.c) | C11 core engine (`hardware`, `performance`, `security`, `components`, `desktop`, `logo`, `builder`) |
| **Android PRoot** | [`android/`](android/) | Automated Debian 13 ARM64 PRoot provisioning + TigerVNC/noVNC & Termux:X11 launcher |
| **PC Live-ISO** | [`pc/`](pc/) | Bootable Debian (`live-build`) & Arch (`archiso`) ISO builder + QEMU runner |
| **Fastfetch Theme** | [`fastfetch/`](fastfetch/) | Custom TITAN emblem (`78x34` scaled + `logo-full.txt` original) & Fastfetch config |

---

## Android (Termux) Setup

> [!NOTE]
> On Android, TITAN OS runs inside Termux and a `proot-distro` Debian 13 ARM64 container using the device's existing Linux kernel. It never modifies your Android system partition or bootloader.

### 1. Install Prerequisites in Termux

```bash
pkg update -y && pkg install -y git clang make proot-distro fastfetch tar curl
```

*(Optional, only if you want native X11 rendering via the Termux:X11 app instead of browser noVNC):*
```bash
pkg install -y x11-repo && pkg install -y termux-x11-nightly
```

### 2. Clone & Install Commands (`tit`, `titan`, `ti`)

```bash
git clone https://github.com/Ffee2/TITAN-OS-UPGRADEDV.-2-.git
cd TITAN-OS-UPGRADEDV.-2-
make
bash install-android.sh
bash fastfetch/install.sh -y
bash terminal/setup.sh
source ~/.bashrc
```

### 3. Provision Debian 13 ARM64 PRoot + Desktop

Install the default **XFCE 4** desktop + TigerVNC/noVNC + dev toolchain (`gcc`, `clang`, `llvm`, `gdb`, `cmake`, `git`, `zsh`, `fish`, `tmux`):

```bash
tit desktop setup xfce
```

*(Or choose another desktop such as `lxqt`, `i3`, `openbox`, `gnome`, `kde`, `cinnamon`, `sway`, or `mutter` — e.g. `tit desktop setup lxqt`.)*

### 4. Start TITAN OS

```bash
tit                  # Enter the TITAN OS PRoot Debian 13 shell (runs Fastfetch banner)
tit gui              # Start XFCE graphical desktop (noVNC + TigerVNC)
tit gui lxqt         # Start a specific installed desktop
tit gui status       # Check running desktop processes
tit gui stop         # Stop VNC / noVNC / desktop session cleanly
```

- **Browser Desktop (noVNC):** Open `http://127.0.0.1:6080/vnc.html`
- **VNC Client:** Connect to `127.0.0.1:5901` (or launch VNC-only with `tit gui --mode vnc`)
- **Termux:X11:** Launch with `tit gui --mode x11`

---

## Laptop / PC Linux Setup

TITAN OS supports **two workflows** on Laptop & PC Linux (Debian, Ubuntu, and Arch Linux):

### Option A — Install TITAN OS Directly on Your Linux Laptop/PC

#### 1. Install Dependencies
- **Debian / Ubuntu:**
  ```bash
  sudo apt update && sudo apt install -y git clang make fastfetch
  ```
- **Arch Linux:**
  ```bash
  sudo pacman -Syu --needed git clang make fastfetch
  ```

#### 2. Clone, Build & Install
```bash
git clone https://github.com/Ffee2/TITAN-OS-UPGRADEDV.-2-.git
cd TITAN-OS-UPGRADEDV.-2-
make
sudo bash install-pc.sh
bash fastfetch/install.sh -y
```

This installs `tit`, `titan`, `ti`, `titan-native`, and `titan-session` into `/usr/local/bin` (sourced from `/opt/titan-os`).

#### 3. Install & Launch a Desktop Profile (Optional)
```bash
sudo titan desktop setup xfce    # Install XFCE (or lxqt, i3, openbox, gnome, kde, cinnamon, sway, mutter)
titan desktop start xfce         # Start session via titan-session (X11/Wayland)
```

---

### Option B — Build a Bootable TITAN OS Live ISO (USB / VM)

Stage ISO build trees anywhere (even on Termux) with `--prepare-only`, or build full bootable `.iso` images on a Linux PC:

#### 1. Debian Trixie Live ISO (`x86_64` / `amd64` or `arm64`)
On a Debian or Ubuntu PC:
```bash
sudo apt update && sudo apt install -y live-build debootstrap xorriso squashfs-tools
sudo bash pc/build-iso.sh --distro debian --desktop xfce --arch amd64
```
To include **all 9 desktops** in one Live ISO:
```bash
sudo bash pc/build-iso.sh --distro debian --desktop all --arch amd64
```

#### 2. Arch Linux Live ISO (`x86_64`)
On an Arch Linux PC:
```bash
sudo pacman -Syu --needed archiso xorriso squashfs-tools
sudo bash pc/build-iso.sh --distro arch --desktop xfce
```

#### 3. Stage Manifests Without Building (Works Anywhere)
```bash
titan iso --distro debian --desktop xfce --prepare-only
titan iso --distro arch --desktop all --prepare-only
```

#### 4. Test the ISO in QEMU or Flash to USB
```bash
# Test in QEMU (auto-enables KVM if /dev/kvm is available)
bash pc/test-qemu.sh build/iso-debian-xfce/live-image-amd64.hybrid.iso x86_64 2048
```

> [!WARNING]
> Before flashing an ISO to USB, double-check your target block device with `lsblk` — writing to the wrong drive will erase its data:
> ```bash
> lsblk
> sudo dd if=path/to/titan-os.iso of=/dev/sdX bs=4M status=progress oflag=sync
> ```

---

## Supported Desktops & Window Managers

All 9 desktop environments and window managers are modeled in [`core/c/desktop/desktop.c`](core/c/desktop/desktop.c):

| ID | Name | Protocol | PRoot (Android) | PC Live ISO |
|---|---|---|---|---|
| `xfce` | XFCE 4 | X11 | Full *(recommended default)* | Full |
| `lxqt` | LXQt | X11 | Full | Full |
| `i3` | i3 Window Manager | X11 | Full | Full |
| `openbox` | Openbox | X11 | Full | Full |
| `cinnamon` | Cinnamon | X11 | Partial *(LLVMpipe GL)* | Full |
| `sway` | Sway | Wayland | Partial *(X11/headless backend)* | Full |
| `mutter` | Mutter | Wayland / X11 | Partial *(`--x11` mode)* | Full |
| `gnome` | GNOME | Wayland / X11 | Experimental *(needs systemd/DRM)* | Full |
| `kde` | KDE Plasma | Wayland / X11 | Experimental *(heavy software GL)* | Full |

> [!TIP]
> Inspect any profile's exact Debian & Arch packages anytime with `tit desktop list` or `tit desktop info <id>`.

---

## Command Reference

<details>
<summary><strong>Click to expand: tit / titan / ti / titan-native commands</strong></summary>

### Launcher (`tit`)
```bash
tit                         # Termux: enter PRoot Debian shell | PRoot/Linux: Fastfetch + titan info
tit gui [DESKTOP]           # Start graphical desktop (default: xfce via noVNC)
tit gui --mode x11          # Start desktop via Termux:X11
tit gui status              # Show running desktop/VNC processes
tit gui stop                # Stop running desktop session
tit <command> [args]        # Forward any subcommand to 'titan'
```

### System & Diagnostics (`titan` / `titan-native`)
```bash
titan info                  # OS, platform, kernel, CPU, RAM overview
titan status                # Quick CPU, RAM, storage, battery, network snapshot
titan hardware              # Firmware, DMI, DRM/GPU, block & input device detection
titan performance           # Load, uptime, CPU frequencies & thermal zones
titan security              # PRoot/UID, Seccomp, LSM/MAC, firewall & TCP socket checks
titan components list       # 10-layer OS architecture specification
titan components kernel     # 23 Linux kernel subsystems reference
titan components audit      # Audit installed shells, desktops, compilers & tools
titan desktop list          # List all 9 desktops + install status
titan desktop info gnome    # Show Debian/Arch packages & notes for a profile
titan doctor                # Check host readability & required tools
```

### Package Manager (`ti`)
```bash
ti doctor                   # Check APT/Pacman health
ti update && ti upgrade     # Refresh & upgrade packages
ti search <query>           # Search packages
ti add <pkg>                # Install package
ti remove <pkg>             # Remove package (with confirmation & safety guard)
```

</details>

---

## Testing

Run all 6 automated test suites (read-only and non-destructive):

```bash
for t in tests/test_*.sh; do
  echo "=== $t ==="
  bash "$t" || exit 1
done
```

---

## Credits & License

- **Creator:** **BARATH** (`TITAN OS v0.3.0`)
- **Requirements Guide:** [`REQUIREMENTS.md`](REQUIREMENTS.md)
- **Architecture Specs:** [`docs/architecture/components.txt`](docs/architecture/components.txt) · [`docs/architecture/kernal.txt`](docs/architecture/kernal.txt)
- **License:** [MIT License](LICENSE)
