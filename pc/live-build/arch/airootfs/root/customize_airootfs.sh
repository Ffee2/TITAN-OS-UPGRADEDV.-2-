#!/usr/bin/env bash
# Path: pc/live-build/arch/airootfs/root/customize_airootfs.sh
set -euo pipefail

if [ -d /opt/titan-os-src ]; then
    mkdir -p /opt/titan-os
    cp -a /opt/titan-os-src/. /opt/titan-os/
    rm -rf /opt/titan-os-src

    if command -v clang >/dev/null 2>&1 || command -v gcc >/dev/null 2>&1; then
        make -C /opt/titan-os CC="$(command -v clang || command -v gcc)"
    fi

    chmod +x /opt/titan-os/ti/bin/ti /opt/titan-os/ti/bin/ti-apt \
             /opt/titan-os/ti/backend/pacman-cli.sh /opt/titan-os/titan/bin/titan \
             /opt/titan-os/titan/bin/tit /opt/titan-os/desktop/settings/titan-session
    ln -sf /opt/titan-os/titan/bin/titan /usr/local/bin/titan
    ln -sf /opt/titan-os/titan/bin/tit /usr/local/bin/tit
    ln -sf /opt/titan-os/ti/bin/ti /usr/local/bin/ti
    ln -sf /opt/titan-os/desktop/settings/titan-session /usr/local/bin/titan-session
    [ -x /opt/titan-os/build/titan-native ] && ln -sf /opt/titan-os/build/titan-native /usr/local/bin/titan-native

    mkdir -p /usr/share/titan-os/wallpapers
    [ -f /opt/titan-os/desktop/wallpapers/titan-os.svg ] && \
        cp -f /opt/titan-os/desktop/wallpapers/titan-os.svg /usr/share/titan-os/wallpapers/

    mkdir -p /etc/skel/.config/fastfetch /root/.config/fastfetch
    cp -f /opt/titan-os/fastfetch/logo.txt /etc/skel/.config/fastfetch/titan-logo.txt
    sed -e "s|@VERSION@|0.3.0|g" -e "s|@LOGO@|\$HOME/.config/fastfetch/titan-logo.txt|g" \
        /opt/titan-os/fastfetch/config.jsonc.in > /etc/skel/.config/fastfetch/config.jsonc
    cp -f /etc/skel/.config/fastfetch/* /root/.config/fastfetch/
fi

systemctl enable NetworkManager.service 2>/dev/null || true
systemctl enable sshd.service 2>/dev/null || true
for dm in gdm sddm lightdm; do
    if pacman -Q "$dm" >/dev/null 2>&1; then
        systemctl enable "${dm}.service" 2>/dev/null || true
        break
    fi
done
