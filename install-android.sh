#!/usr/bin/env bash
set -euo pipefail

[ -n "${PREFIX:-}" ] || {
    echo "Run this installer inside Termux."
    exit 1
}

SOURCE="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
DEST="$HOME/.local/share/titan-os"
mkdir -p "$DEST"
BIN="$PREFIX/bin"
STAMP="$(date +%Y%m%d-%H%M%S)"

for item in core ti titan fastfetch terminal src android desktop pc docs Makefile README.md LICENSE; do
    [ -e "$SOURCE/$item" ] && cp -a "$SOURCE/$item" "$DEST/"
done

if command -v make >/dev/null 2>&1 && { command -v clang >/dev/null 2>&1 || command -v gcc >/dev/null 2>&1; }; then
    make -C "$DEST" CC="$(command -v clang || command -v gcc)"
fi

mkdir -p "$BIN"

link_cmd() {
    local target="$1" src="$2"
    if [ -L "$target" ]; then
        rm -f "$target"
    elif [ -e "$target" ]; then
        mv "$target" "$target.backup.$STAMP"
    fi
    ln -s "$src" "$target"
}

link_cmd "$BIN/ti" "$DEST/ti/bin/ti"
link_cmd "$BIN/titan" "$DEST/titan/bin/titan"
link_cmd "$BIN/tit" "$DEST/titan/bin/tit"
[ -x "$DEST/build/titan-native" ] && link_cmd "$BIN/titan-native" "$DEST/build/titan-native"
link_cmd "$BIN/titan-session" "$DEST/desktop/settings/titan-session"

chmod +x "$DEST/ti/bin/ti" "$DEST/ti/bin/ti-apt" \
         "$DEST/ti/backend/pacman-cli.sh" "$DEST/titan/bin/titan" "$DEST/titan/bin/tit" \
         "$DEST/android/setup.sh" "$DEST/android/launcher.sh" \
         "$DEST/desktop/settings/titan-session" "$DEST/pc/build-iso.sh"

echo "TITAN Android command installation completed."
echo "Installation: $DEST"
echo "Run 'bash $DEST/android/setup.sh --with-desktop --desktop xfce' to provision the ARM64 PRoot desktop."
