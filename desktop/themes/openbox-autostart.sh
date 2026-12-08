#!/bin/sh
# TITAN OS Openbox autostart
if command -v xsetroot >/dev/null 2>&1; then
    xsetroot -solid "#0d0f17"
fi
if command -v feh >/dev/null 2>&1 && [ -f /usr/share/titan-os/wallpapers/titan-os.svg ]; then
    feh --bg-scale /usr/share/titan-os/wallpapers/titan-os.svg &
fi
if command -v tint2 >/dev/null 2>&1; then
    tint2 &
fi
