#!/usr/bin/env bash
set -euo pipefail

[ "$(id -u)" -eq 0 ] || {
    echo "Run with sudo or as root."
    exit 1
}

[ -r /etc/os-release ] || {
    echo "Cannot identify this Linux distribution."
    exit 1
}

. /etc/os-release

case " ${ID:-} ${ID_LIKE:-} " in
    *" arch "*|*" archlinux "*|*" archarm "*|*" debian "*|*" ubuntu "*) ;;
    *)
        echo "This installer supports Arch-based and Debian-based Linux systems."
        exit 1
        ;;
esac

SOURCE="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
DEST="/opt/titan-os"
STAMP="$(date +%Y%m%d-%H%M%S)"

mkdir -p "$DEST" /usr/share/titan-os/wallpapers

for item in core ti titan fastfetch terminal src desktop pc docs Makefile README.md LICENSE; do
    [ -e "$SOURCE/$item" ] && cp -a "$SOURCE/$item" "$DEST/"
done

if command -v make >/dev/null 2>&1 && { command -v clang >/dev/null 2>&1 || command -v gcc >/dev/null 2>&1; }; then
    make -C "$DEST" CC="$(command -v clang || command -v gcc)"
fi

[ -f "$DEST/desktop/wallpapers/titan-os.svg" ] && \
    cp -f "$DEST/desktop/wallpapers/titan-os.svg" /usr/share/titan-os/wallpapers/

link_cmd() {
    local target="$1" src="$2"
    if [ -L "$target" ]; then
        rm -f "$target"
    elif [ -e "$target" ]; then
        mv "$target" "$target.backup.$STAMP"
    fi
    ln -s "$src" "$target"
}

link_cmd "/usr/local/bin/ti" "$DEST/ti/bin/ti"
link_cmd "/usr/local/bin/titan" "$DEST/titan/bin/titan"
link_cmd "/usr/local/bin/tit" "$DEST/titan/bin/tit"
[ -x "$DEST/build/titan-native" ] && link_cmd "/usr/local/bin/titan-native" "$DEST/build/titan-native"
link_cmd "/usr/local/bin/titan-session" "$DEST/desktop/settings/titan-session"

chmod +x "$DEST/ti/bin/ti" "$DEST/ti/bin/ti-apt" \
         "$DEST/ti/backend/pacman-cli.sh" "$DEST/titan/bin/titan" "$DEST/titan/bin/tit" \
         "$DEST/desktop/settings/titan-session" "$DEST/pc/build-iso.sh"

echo "TITAN PC command installation completed."
echo "Installation: $DEST"
echo "Use 'sudo bash $DEST/pc/build-iso.sh --help' to stage or build a bootable TITAN OS Live ISO."
