#!/usr/bin/env bash
# Path: android/setup.sh
# Sets up or updates the TITAN OS Debian ARM64 PRoot container, C engine,
# fastfetch branding, and optional desktop environment + tools.
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
TITAN_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
. "$TITAN_ROOT/core/lib/common.sh"

# shellcheck disable=SC1091
[ -r "$SCRIPT_DIR/config/titan-proot.conf" ] && . "$SCRIPT_DIR/config/titan-proot.conf"

CONTAINER="${TITAN_PROOT_CONTAINER:-titan}"
DESKTOP="${TITAN_DEFAULT_DESKTOP:-xfce}"
WITH_DESKTOP=0
DRY_RUN=0

usage() {
    cat <<USAGE
Usage: android/setup.sh [OPTIONS]

Provision and sync TITAN OS inside Termux proot-distro ($CONTAINER).

Options:
  --desktop NAME|all   Desktop profile: xfce, lxqt, i3, openbox,
                       gnome, kde, cinnamon, sway, mutter, all (default: xfce)
  --with-desktop       Install APT desktop, VNC/noVNC, and full dev toolchain
  --no-desktop         Sync TITAN OS scripts, C engine & fastfetch only (default)
  --dry-run            Print planned steps without modifying the container
  -y, --yes            Assume yes for prompts
  -h, --help           Show this help
USAGE
}

while [ $# -gt 0 ]; do
    case "$1" in
        --desktop)      DESKTOP="${2:-}"; shift 2 ;;
        --with-desktop) WITH_DESKTOP=1; shift ;;
        --no-desktop)   WITH_DESKTOP=0; shift ;;
        --dry-run)      DRY_RUN=1; shift ;;
        -y|--yes)       export TITAN_ASSUME_YES=1; shift ;;
        -h|--help)      usage; exit 0 ;;
        *) die "Unknown option: $1" ;;
    esac
done

require_cmd proot-distro tar || die "Install proot-distro and tar in Termux first"

NATIVE="$TITAN_ROOT/build/titan-native"
if [ ! -x "$NATIVE" ]; then
    log_info "Building host titan-native..."
    make -C "$TITAN_ROOT"
fi

# Validate desktop identifier via C engine
if [ "$DESKTOP" != "all" ]; then
    "$NATIVE" desktop info "$DESKTOP" >/dev/null || die "Invalid desktop '$DESKTOP'"
fi

CONTAINER_DIR="${PREFIX:-/data/data/com.termux/files/usr}/var/lib/proot-distro/containers/$CONTAINER"

if [ "$DRY_RUN" -eq 1 ]; then
    log_info "[dry-run] container=$CONTAINER dir=$CONTAINER_DIR desktop=$DESKTOP with_desktop=$WITH_DESKTOP"
    "$NATIVE" desktop packages debian "$DESKTOP" proot | tr '\n' ' '; echo
    exit 0
fi

if [ ! -d "$CONTAINER_DIR/rootfs" ]; then
    log_info "Installing Debian PRoot container '$CONTAINER'..."
    proot-distro install --override-alias "$CONTAINER" debian
fi

log_info "Syncing TITAN OS into PRoot container '$CONTAINER' (/opt/titan-os)..."
proot-distro login --isolated "$CONTAINER" -- mkdir -p /opt/titan-os /etc/titan-os /usr/share/titan-os/wallpapers
tar -C "$TITAN_ROOT" --exclude='.git' --exclude='build' -cf - . \
    | proot-distro login --isolated "$CONTAINER" -- tar -C /opt/titan-os -xf -

log_info "Compiling titan-native & installing TITAN OS commands inside PRoot..."
proot-distro login --isolated "$CONTAINER" -- env \
    TITAN_SETUP_DESKTOP="$DESKTOP" \
    TITAN_SETUP_WITH_DESKTOP="$WITH_DESKTOP" \
    TITAN_VER="$TITAN_VERSION" \
    bash -s <<'IN_PROOT'
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive

if ! command -v clang >/dev/null 2>&1 && ! command -v gcc >/dev/null 2>&1; then
    apt-get update -qq
    apt-get install -y --no-install-recommends clang make
fi

make -C /opt/titan-os CC="$(command -v clang || command -v gcc)" clean all
chmod +x /opt/titan-os/ti/bin/ti /opt/titan-os/ti/bin/ti-apt \
         /opt/titan-os/ti/backend/pacman-cli.sh /opt/titan-os/titan/bin/titan \
         /opt/titan-os/titan/bin/tit \
         /opt/titan-os/desktop/settings/titan-session \
         /opt/titan-os/desktop/themes/openbox-autostart.sh

ln -sf /opt/titan-os/titan/bin/titan /usr/local/bin/titan
ln -sf /opt/titan-os/titan/bin/tit /usr/local/bin/tit
ln -sf /opt/titan-os/ti/bin/ti /usr/local/bin/ti
ln -sf /opt/titan-os/build/titan-native /usr/local/bin/titan-native
ln -sf /opt/titan-os/desktop/settings/titan-session /usr/local/bin/titan-session

cp -f /opt/titan-os/desktop/wallpapers/titan-os.svg /usr/share/titan-os/wallpapers/titan-os.svg
/usr/local/bin/titan-native builder proot "$TITAN_SETUP_DESKTOP" /etc/titan-os
cp -f /etc/titan-os/xinitrc /root/.xinitrc
chmod +x /root/.xinitrc

# Fastfetch branding inside PRoot
mkdir -p /root/.config/fastfetch
cp -f /opt/titan-os/fastfetch/logo.txt /root/.config/fastfetch/titan-logo.txt
sed -e "s|@VERSION@|$TITAN_VER|g" -e "s|@LOGO@|/root/.config/fastfetch/titan-logo.txt|g" \
    /opt/titan-os/fastfetch/config.jsonc.in > /root/.config/fastfetch/config.jsonc

if [ "$TITAN_SETUP_WITH_DESKTOP" -eq 1 ]; then
    echo "[titan-setup] Updating APT and installing desktop '$TITAN_SETUP_DESKTOP' + toolchain..."
    apt-get update
    grep -v '^#' /etc/titan-os/packages.apt | xargs apt-get install -y --no-install-recommends \
        -o Dpkg::Options::="--force-confdef" -o Dpkg::Options::="--force-confold"
fi
IN_PROOT

log_info "TITAN OS PRoot setup complete (container=$CONTAINER, desktop=$DESKTOP)."
