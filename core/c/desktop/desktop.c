#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "titan.h"

static const titan_desktop_profile TITAN_DESKTOPS[] = {
    {
        "xfce",
        "XFCE 4",
        "Desktop Environment",
        "x11",
        "xfce4-session",
        "startxfce4",
        "full",
        "full",
        "xfce4 xfce4-goodies xfce4-terminal dbus-x11 xinit",
        "xfce4 xfce4-goodies xfce4-terminal xorg-server xorg-xinit",
        "Fast GTK desktop; best full-featured DE under PRoot + X11/VNC."
    },
    {
        "lxqt",
        "LXQt",
        "Desktop Environment",
        "x11",
        "startlxqt",
        "startlxqt",
        "full",
        "full",
        "lxqt-core openbox qterminal dbus-x11 xinit",
        "lxqt openbox qterminal xorg-server xorg-xinit",
        "Lightweight Qt desktop; runs smoothly in PRoot and low-RAM PCs."
    },
    {
        "i3",
        "i3 Window Manager",
        "Window Manager",
        "x11",
        "i3",
        "i3",
        "full",
        "full",
        "i3 i3status dmenu xterm dbus-x11 xinit",
        "i3-wm i3status dmenu xterm xorg-server xorg-xinit",
        "Keyboard-driven tiling X11 window manager."
    },
    {
        "openbox",
        "Openbox",
        "Window Manager",
        "x11",
        "openbox-session",
        "openbox-session",
        "full",
        "full",
        "openbox obconf lxterminal tint2 dbus-x11 xinit",
        "openbox obconf lxterminal tint2 xorg-server xorg-xinit",
        "Minimal stacking X11 window manager; lowest RAM footprint."
    },
    {
        "gnome",
        "GNOME",
        "Desktop Environment",
        "wayland/x11",
        "gnome-session",
        "gnome-session",
        "experimental",
        "full",
        "gnome-core gnome-terminal gdm3 dbus-x11",
        "gnome gnome-terminal gdm",
        "Full PC support via systemd/DRM; experimental in PRoot (requires X11 fallback)."
    },
    {
        "kde",
        "KDE Plasma",
        "Desktop Environment",
        "wayland/x11",
        "startplasma-x11",
        "startplasma-x11",
        "experimental",
        "full",
        "kde-standard konsole sddm dbus-x11",
        "plasma konsole sddm",
        "Full PC support via systemd/DRM; heavy under PRoot software GL."
    },
    {
        "cinnamon",
        "Cinnamon",
        "Desktop Environment",
        "x11",
        "cinnamon-session",
        "cinnamon-session",
        "partial",
        "full",
        "cinnamon-desktop-environment gnome-terminal lightdm dbus-x11",
        "cinnamon gnome-terminal lightdm lightdm-gtk-greeter",
        "Full PC support; uses LLVMpipe software OpenGL under PRoot."
    },
    {
        "sway",
        "Sway",
        "Window Manager",
        "wayland",
        "sway",
        "sway",
        "partial",
        "full",
        "sway foot wmenu xwayland",
        "sway foot wmenu xorg-xwayland",
        "Tiling Wayland compositor; needs DRM/KMS on PC or WLR_BACKENDS=x11/headless."
    },
    {
        "mutter",
        "Mutter",
        "Window Manager",
        "wayland/x11",
        "mutter",
        "mutter --x11 --replace",
        "partial",
        "full",
        "mutter xterm dbus-x11",
        "mutter xterm",
        "GNOME compositor; runs standalone on X11 or Wayland DRM."
    }
};

static const char *DEB_TOOL_CORE =
    "bash zsh fish dash sudo locales curl wget ca-certificates "
    "build-essential gcc g++ clang llvm lld gdb make cmake git strace binutils "
    "iproute2 iptables nftables kmod procps psmisc openssh-client fastfetch vim nano tmux";

static const char *ARCH_TOOL_CORE =
    "bash zsh fish dash sudo curl wget ca-certificates "
    "base-devel gcc clang llvm lld gdb make cmake git strace binutils "
    "iproute2 iptables-nft nftables kmod procps-ng psmisc openssh fastfetch vim nano tmux";

static const char *DEB_PROOT_DISPLAY =
    "dbus-x11 tigervnc-standalone-server novnc python3-websockify x11-xserver-utils xterm";

const titan_desktop_profile *titan_desktop_all(size_t *count)
{
    if (count)
        *count = sizeof(TITAN_DESKTOPS) / sizeof(TITAN_DESKTOPS[0]);
    return TITAN_DESKTOPS;
}

const titan_desktop_profile *titan_desktop_find(const char *id)
{
    if (!id || !*id)
        return NULL;

    const char *canonical = id;
    if (strcmp(id, "plasma") == 0 || strcmp(id, "kde-plasma") == 0)
        canonical = "kde";
    else if (strcmp(id, "xfce4") == 0)
        canonical = "xfce";
    else if (strcmp(id, "i3wm") == 0)
        canonical = "i3";

    size_t count = 0;
    const titan_desktop_profile *all = titan_desktop_all(&count);
    for (size_t i = 0; i < count; i++) {
        if (strcmp(all[i].id, canonical) == 0)
            return &all[i];
    }
    return NULL;
}

static int desktop_list_cmd(void)
{
    size_t count = 0;
    const titan_desktop_profile *all = titan_desktop_all(&count);

    titan_heading("SUPPORTED DESKTOPS & WINDOW MANAGERS");
    printf("%-10s %-18s %-12s %-12s %-9s %s\n",
           "ID", "NAME", "PROTOCOL", "PROOT", "PC-ISO", "INSTALLED");
    printf("-------------------------------------------------------------------------\n");

    for (size_t i = 0; i < count; i++) {
        int present = titan_cmd_exists(all[i].session_bin);
        printf("%-10s %-18s %-12s %-12s %-9s %s\n",
               all[i].id,
               all[i].name,
               all[i].protocol,
               all[i].proot_support,
               all[i].iso_support,
               present ? "yes" : "no");
    }
    return 0;
}

static int desktop_info_cmd(const char *id)
{
    const titan_desktop_profile *p = titan_desktop_find(id);
    if (!p) {
        titan_log_error("Unknown desktop. Use: titan-native desktop list");
        return 1;
    }

    titan_heading("DESKTOP PROFILE");
    printf("ID            : %s\n", p->id);
    printf("Name          : %s\n", p->name);
    printf("Type          : %s\n", p->kind);
    printf("Protocol      : %s\n", p->protocol);
    printf("Session Bin   : %s (%s)\n", p->session_bin,
           titan_cmd_exists(p->session_bin) ? "installed" : "not installed");
    printf("Launch Cmd    : %s\n", p->start_cmd);
    printf("PRoot Support : %s\n", p->proot_support);
    printf("PC ISO Support: %s\n", p->iso_support);
    printf("Debian Pkgs   : %s\n", p->deb_packages);
    printf("Arch Pkgs     : %s\n", p->arch_packages);
    printf("Notes         : %s\n", p->notes);
    return 0;
}

static int desktop_packages_cmd(const char *distro, const char *target, const char *mode)
{
    int is_deb = (strcmp(distro, "debian") == 0);
    int is_arch = (strcmp(distro, "arch") == 0);
    if (!is_deb && !is_arch) {
        titan_log_error("Distro must be 'debian' or 'arch'");
        return 1;
    }

    const char *lists[32];
    size_t n = 0;

    if (strcmp(target, "all") == 0) {
        size_t count = 0;
        const titan_desktop_profile *all = titan_desktop_all(&count);
        for (size_t i = 0; i < count && n < 24; i++) {
            lists[n++] = is_deb ? all[i].deb_packages : all[i].arch_packages;
        }
    } else {
        const titan_desktop_profile *p = titan_desktop_find(target);
        if (!p) {
            titan_log_error("Unknown desktop target (try 'xfce' or 'all')");
            return 1;
        }
        lists[n++] = is_deb ? p->deb_packages : p->arch_packages;
    }

    if (!mode || strcmp(mode, "minimal") != 0) {
        lists[n++] = is_deb ? DEB_TOOL_CORE : ARCH_TOOL_CORE;
        if (is_deb && mode && strcmp(mode, "proot") == 0)
            lists[n++] = DEB_PROOT_DISPLAY;
    }

    titan_fprint_unique_tokens(stdout, NULL, lists, n);
    return 0;
}

static int desktop_xinitrc_cmd(const char *id, const char *out_path)
{
    const titan_desktop_profile *p = titan_desktop_find(id);
    if (!p) {
        titan_log_error("Unknown desktop for xinitrc");
        return 1;
    }

    char script[2048];
    snprintf(script, sizeof(script),
             "#!/bin/sh\n"
             "# Generated by TITAN OS v%s (desktop=%s)\n"
             "export XDG_SESSION_TYPE=x11\n"
             "export XDG_CURRENT_DESKTOP=\"TITAN-%s\"\n"
             "export LIBGL_ALWAYS_SOFTWARE=1\n"
             "export GALLIUM_DRIVER=llvmpipe\n"
             "export MOZ_ENABLE_WAYLAND=0\n"
             "if [ -r \"$HOME/.Xresources\" ] && command -v xrdb >/dev/null 2>&1; then\n"
             "  xrdb -merge \"$HOME/.Xresources\"\n"
             "fi\n"
             "if [ -z \"${DBUS_SESSION_BUS_ADDRESS:-}\" ] && command -v dbus-launch >/dev/null 2>&1; then\n"
             "  exec dbus-launch --exit-with-session %s\n"
             "fi\n"
             "exec %s\n",
             TITAN_VERSION, p->id, p->id, p->start_cmd, p->start_cmd);

    if (out_path && *out_path) {
        if (!titan_write_text_file(out_path, script)) {
            titan_log_error("Failed to write xinitrc file");
            return 1;
        }
        printf("Wrote %s (%s)\n", out_path, p->name);
        return 0;
    }

    printf("%s", script);
    return 0;
}

int titan_cmd_desktop(int argc, char **argv)
{
    if (argc < 1 || strcmp(argv[0], "list") == 0)
        return desktop_list_cmd();

    if (strcmp(argv[0], "info") == 0) {
        if (argc < 2) {
            titan_log_error("Usage: desktop info <xfce|lxqt|i3|openbox|gnome|kde|cinnamon|sway|mutter>");
            return 1;
        }
        return desktop_info_cmd(argv[1]);
    }

    if (strcmp(argv[0], "packages") == 0) {
        if (argc < 3) {
            titan_log_error("Usage: desktop packages <debian|arch> <desktop|all> [tools|minimal|proot]");
            return 1;
        }
        return desktop_packages_cmd(argv[1], argv[2], argc >= 4 ? argv[3] : "tools");
    }

    if (strcmp(argv[0], "xinitrc") == 0) {
        if (argc < 2) {
            titan_log_error("Usage: desktop xinitrc <desktop> [output_file]");
            return 1;
        }
        return desktop_xinitrc_cmd(argv[1], argc >= 3 ? argv[2] : NULL);
    }

    titan_log_error("Unknown desktop subcommand (list, info, packages, xinitrc)");
    return 1;
}
