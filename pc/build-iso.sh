#!/usr/bin/env bash
# Path: pc/build-iso.sh
# TITAN OS Live-ISO Builder for Debian (live-build) and Arch Linux (archiso).
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
TITAN_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
. "$TITAN_ROOT/core/lib/common.sh"

DISTRO="debian"
DESKTOP="xfce"
ARCH="amd64"
OUT_DIR=""
PREPARE_ONLY=0

usage() {
    cat <<USAGE
Usage: pc/build-iso.sh [OPTIONS]

Build or stage a bootable TITAN OS PC Live ISO.

Options:
  --distro debian|arch        Base Linux distribution (default: debian)
  --desktop NAME|all          Desktop profile: xfce, lxqt, i3, openbox,
                              gnome, kde, cinnamon, sway, mutter, all (default: xfce)
  --arch amd64|arm64|x86_64   Target CPU architecture (default: amd64)
  --output DIR                Staging/output directory
  --prepare-only              Generate ISO build workspace & manifests without building .iso
  -h, --help                  Show this help
USAGE
}

while [ $# -gt 0 ]; do
    case "$1" in
        --distro)  DISTRO="${2:-}"; shift 2 ;;
        --desktop) DESKTOP="${2:-}"; shift 2 ;;
        --arch)    ARCH="${2:-}"; shift 2 ;;
        --output)  OUT_DIR="${2:-}"; shift 2 ;;
        --prepare-only) PREPARE_ONLY=1; shift ;;
        -h|--help) usage; exit 0 ;;
        *) die "Unknown option: $1" ;;
    esac
done

case "$DISTRO" in
    debian|arch) ;;
    *) die "Unsupported distro '$DISTRO' (expected debian or arch)" ;;
esac

if [ "$ARCH" = "x86_64" ] && [ "$DISTRO" = "debian" ]; then
    ARCH="amd64"
elif [ "$ARCH" = "amd64" ] && [ "$DISTRO" = "arch" ]; then
    ARCH="x86_64"
fi

NATIVE="$TITAN_ROOT/build/titan-native"
if [ ! -x "$NATIVE" ]; then
    log_info "Building titan-native C engine..."
    make -C "$TITAN_ROOT"
fi

if [ -z "$OUT_DIR" ]; then
    OUT_DIR="$TITAN_ROOT/build/iso-${DISTRO}-${DESKTOP}"
fi

mkdir -p "$OUT_DIR"

log_info "Generating $DISTRO ISO workspace (desktop=$DESKTOP, arch=$ARCH)..."
"$NATIVE" builder iso "$DISTRO" "$DESKTOP" "$OUT_DIR" "$ARCH"

# Copy TITAN OS source tree + fastfetch + themes into the chroot staging overlay
if [ "$DISTRO" = "debian" ]; then
    CHROOT_DIR="$OUT_DIR/config/includes.chroot"
    HOOK_DIR="$OUT_DIR/config/hooks/live"
    BOOT_DIR="$OUT_DIR/config/bootloaders/grub-pc"
    mkdir -p "$CHROOT_DIR/opt/titan-os-src" "$HOOK_DIR" "$BOOT_DIR"
    cp -a "$TITAN_ROOT/pc/live-build/debian/config/hooks/live/." "$HOOK_DIR/"
    cp -f "$TITAN_ROOT/pc/config/grub.cfg" "$BOOT_DIR/grub.cfg"
else
    CHROOT_DIR="$OUT_DIR/airootfs"
    mkdir -p "$CHROOT_DIR/opt/titan-os-src" "$CHROOT_DIR/root" "$OUT_DIR/grub"
    cp -f "$TITAN_ROOT/pc/live-build/arch/profiledef.sh" "$OUT_DIR/profiledef.sh"
    cp -f "$TITAN_ROOT/pc/live-build/arch/pacman.conf" "$OUT_DIR/pacman.conf"
    cp -f "$TITAN_ROOT/pc/live-build/arch/airootfs/root/customize_airootfs.sh" "$CHROOT_DIR/root/customize_airootfs.sh"
    chmod +x "$CHROOT_DIR/root/customize_airootfs.sh"
    cp -f "$TITAN_ROOT/pc/config/grub.cfg" "$OUT_DIR/grub/grub.cfg"
fi

for item in core src ti titan fastfetch desktop docs Makefile LICENSE README.md; do
    [ -e "$TITAN_ROOT/$item" ] && cp -a "$TITAN_ROOT/$item" "$CHROOT_DIR/opt/titan-os-src/"
done

# Store desktop & arch package snapshot under pc/packages/
mkdir -p "$TITAN_ROOT/pc/packages"
"$NATIVE" desktop packages "$DISTRO" "$DESKTOP" > "$TITAN_ROOT/pc/packages/${DISTRO}-${DESKTOP}.list"

if [ "$PREPARE_ONLY" -eq 1 ]; then
    log_info "Prepared ISO build tree at: $OUT_DIR"
    if [ "$DISTRO" = "debian" ]; then
        echo "Next on a Debian/Ubuntu PC host (as root):"
        echo "  cd '$OUT_DIR' && sudo lb config --distribution trixie --architecture $ARCH --debian-installer live && sudo lb build"
    else
        echo "Next on an Arch Linux PC host (as root):"
        echo "  sudo mkarchiso -v -w '$OUT_DIR/work' -o '$OUT_DIR/out' '$OUT_DIR'"
    fi
    exit 0
fi

[ "$(id -u)" -eq 0 ] || die "Building a bootable ISO requires root privileges (or pass --prepare-only)."

if [ "$DISTRO" = "debian" ]; then
    require_cmd lb debootstrap xorriso mksquashfs || die "Install Debian ISO tools: sudo apt install live-build debootstrap xorriso squashfs-tools"
    cd "$OUT_DIR"
    lb config --distribution trixie --architecture "$ARCH" \
        --archive-areas "main contrib non-free-firmware" \
        --bootappend-live "boot=live components locales=en_US.UTF-8" \
        --iso-application "TITAN OS" \
        --iso-publisher "BARATH" \
        --iso-volume "TITAN_OS"
    lb build
else
    require_cmd mkarchiso pacman xorriso mksquashfs || die "Install Arch ISO tools: sudo pacman -S archiso"
    mkarchiso -v -w "$OUT_DIR/work" -o "$OUT_DIR/out" "$OUT_DIR"
fi

log_info "TITAN OS ISO build complete under $OUT_DIR"
