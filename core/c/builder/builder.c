#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "titan.h"

static int write_unique_lines(const char *path, const char *header,
                              const char *const *lists, size_t count)
{
    FILE *fp = fopen(path, "w");
    if (!fp)
        return 0;

    int ok = titan_fprint_unique_tokens(fp, header, lists, count);
    return fclose(fp) == 0 && ok;
}

static int collect_de_packages(const char *distro, const char *target,
                               const char **out_lists, size_t max_lists,
                               size_t *out_count)
{
    int is_deb = (strcmp(distro, "debian") == 0);
    size_t n = 0;

    if (strcmp(target, "all") == 0) {
        size_t total = 0;
        const titan_desktop_profile *all = titan_desktop_all(&total);
        for (size_t i = 0; i < total && n < max_lists; i++)
            out_lists[n++] = is_deb ? all[i].deb_packages : all[i].arch_packages;
    } else {
        const titan_desktop_profile *p = titan_desktop_find(target);
        if (!p)
            return 0;
        out_lists[n++] = is_deb ? p->deb_packages : p->arch_packages;
    }

    *out_count = n;
    return 1;
}

static int write_branding_files(const char *etc_dir, const char *id_like,
                                const char *base_label, const char *desktop_id)
{
    char path[1024], buf[2048], titan_dir[1024];

    snprintf(titan_dir, sizeof(titan_dir), "%s/titan-os", etc_dir);
    if (!titan_mkdir_p(etc_dir) || !titan_mkdir_p(titan_dir))
        return 0;

    snprintf(path, sizeof(path), "%s/os-release", etc_dir);
    snprintf(buf, sizeof(buf),
             "PRETTY_NAME=\"%s %s (%s)\"\n"
             "NAME=\"%s\"\n"
             "VERSION_ID=\"%s\"\n"
             "VERSION=\"%s\"\n"
             "ID=%s\n"
             "ID_LIKE=%s\n"
             "HOME_URL=\"https://github.com/Ffee2/TITAN-OS-UPGRADEDV.-2-\"\n",
             TITAN_NAME, TITAN_VERSION, base_label,
             TITAN_NAME, TITAN_VERSION, TITAN_VERSION, TITAN_ID, id_like);
    if (!titan_write_text_file(path, buf))
        return 0;

    snprintf(path, sizeof(path), "%s/issue", etc_dir);
    snprintf(buf, sizeof(buf),
             "%s %s (%s) \\n \\l\n"
             "Created by %s | Desktop Profile: %s\n\n",
             TITAN_NAME, TITAN_VERSION, base_label, TITAN_AUTHOR, desktop_id);
    if (!titan_write_text_file(path, buf))
        return 0;

    snprintf(path, sizeof(path), "%s/desktop.conf", titan_dir);
    snprintf(buf, sizeof(buf),
             "TITAN_DEFAULT_DESKTOP=%s\n"
             "TITAN_OS_VERSION=%s\n"
             "TITAN_BASE=%s\n",
             desktop_id, TITAN_VERSION, id_like);
    return titan_write_text_file(path, buf);
}

static int build_iso_manifest(const char *distro, const char *de,
                              const char *out_dir, const char *arch)
{
    int is_deb = (strcmp(distro, "debian") == 0);
    int is_arch = (strcmp(distro, "arch") == 0);
    if (!is_deb && !is_arch) {
        titan_log_error("ISO distro must be 'debian' or 'arch'");
        return 1;
    }

    int is_arm64 = (arch && (strcmp(arch, "arm64") == 0 || strcmp(arch, "aarch64") == 0));

    const char *lists[32];
    size_t n = 0;
    if (!collect_de_packages(distro, de, lists, 24, &n)) {
        titan_log_error("Unknown desktop target");
        return 1;
    }

    const char *deb_kernel = is_arm64
        ? "linux-image-arm64 grub-efi-arm64-bin"
        : "linux-image-amd64 grub-pc-bin grub-efi-amd64-bin";

    const char *deb_base =
        "live-boot systemd systemd-sysv udev dbus "
        "network-manager openssh-server cron sudo locales "
        "xorg xserver-xorg xinit xwayland wayland-protocols mesa-utils pipewire wireplumber "
        "bash zsh fish dash curl wget ca-certificates "
        "build-essential gcc g++ clang llvm lld gdb make cmake git strace binutils "
        "iproute2 iptables nftables dosfstools e2fsprogs ntfs-3g btrfs-progs squashfs-tools "
        "fastfetch vim nano tmux firefox-esr";

    const char *arch_base =
        "base linux linux-firmware systemd grub efibootmgr mkinitcpio-archiso syslinux "
        "networkmanager openssh cronie sudo dbus udev "
        "xorg-server xorg-xinit xorg-xwayland wayland mesa pipewire wireplumber "
        "bash zsh fish dash curl wget ca-certificates "
        "base-devel gcc clang llvm lld gdb make cmake git strace binutils "
        "iproute2 iptables-nft nftables dosfstools e2fsprogs ntfs-3g btrfs-progs squashfs-tools "
        "fastfetch vim nano tmux firefox";

    if (is_deb)
        lists[n++] = deb_kernel;
    lists[n++] = is_deb ? deb_base : arch_base;

    char pkg_dir[1024], pkg_file[1024], etc_dir[1024], skel_dir[1024], xinit_path[1024];
    if (is_deb) {
        snprintf(pkg_dir, sizeof(pkg_dir), "%s/config/package-lists", out_dir);
        snprintf(pkg_file, sizeof(pkg_file), "%s/titan.list.chroot", pkg_dir);
        snprintf(etc_dir, sizeof(etc_dir), "%s/config/includes.chroot/etc", out_dir);
        snprintf(skel_dir, sizeof(skel_dir), "%s/config/includes.chroot/etc/skel", out_dir);
    } else {
        snprintf(pkg_dir, sizeof(pkg_dir), "%s", out_dir);
        snprintf(pkg_file, sizeof(pkg_file), "%s/packages.x86_64", out_dir);
        snprintf(etc_dir, sizeof(etc_dir), "%s/airootfs/etc", out_dir);
        snprintf(skel_dir, sizeof(skel_dir), "%s/airootfs/etc/skel", out_dir);
    }

    if (!titan_mkdir_p(pkg_dir) || !titan_mkdir_p(skel_dir)) {
        titan_log_error("Failed to create ISO manifest directories");
        return 1;
    }

    if (!write_unique_lines(pkg_file,
                            "# TITAN OS live ISO packages (generated by titan-native)",
                            lists, n)) {
        titan_log_error("Failed to write ISO package list");
        return 1;
    }

    const char *default_de = strcmp(de, "all") == 0 ? "xfce" : de;
    if (!write_branding_files(etc_dir,
                              is_deb ? "debian" : "arch",
                              is_deb ? "Debian Trixie" : "Arch Linux",
                              default_de)) {
        titan_log_error("Failed to write OS branding files");
        return 1;
    }

    snprintf(xinit_path, sizeof(xinit_path), "%s/.xinitrc", skel_dir);
    char *xinit_argv[] = {"xinitrc", (char *)default_de, xinit_path};
    if (titan_cmd_desktop(3, xinit_argv) != 0)
        return 1;

    printf("Generated %s ISO manifest for desktop '%s' in %s\n", distro, de, out_dir);
    return 0;
}

static int build_proot_manifest(const char *de, const char *out_dir)
{
    const char *lists[32];
    size_t n = 0;
    if (!collect_de_packages("debian", de, lists, 24, &n)) {
        titan_log_error("Unknown desktop target for PRoot");
        return 1;
    }

    const char *proot_base =
        "dbus-x11 tigervnc-standalone-server novnc python3-websockify "
        "x11-xserver-utils xterm bash zsh fish dash sudo locales curl wget "
        "build-essential gcc g++ clang llvm lld gdb make cmake git strace "
        "iproute2 fastfetch vim nano tmux";
    lists[n++] = proot_base;

    if (!titan_mkdir_p(out_dir)) {
        titan_log_error("Failed to create PRoot config directory");
        return 1;
    }

    char pkg_file[1024], xinit_path[1024], conf_path[1024], conf_buf[512];
    snprintf(pkg_file, sizeof(pkg_file), "%s/packages.apt", out_dir);
    if (!write_unique_lines(pkg_file,
                            "# TITAN OS ARM64 PRoot APT packages (generated by titan-native)",
                            lists, n)) {
        titan_log_error("Failed to write PRoot package list");
        return 1;
    }

    const char *default_de = strcmp(de, "all") == 0 ? "xfce" : de;
    snprintf(xinit_path, sizeof(xinit_path), "%s/xinitrc", out_dir);
    char *xinit_argv[] = {"xinitrc", (char *)default_de, xinit_path};
    if (titan_cmd_desktop(3, xinit_argv) != 0)
        return 1;

    snprintf(conf_path, sizeof(conf_path), "%s/desktop.conf", out_dir);
    snprintf(conf_buf, sizeof(conf_buf),
             "TITAN_PROOT_CONTAINER=titan\n"
             "TITAN_DEFAULT_DESKTOP=%s\n"
             "TITAN_DISPLAY_MODE=vnc\n"
             "TITAN_VNC_DISPLAY=:1\n"
             "TITAN_VNC_GEOMETRY=1280x720\n"
             "TITAN_NOVNC_PORT=6080\n",
             default_de);
    if (!titan_write_text_file(conf_path, conf_buf)) {
        titan_log_error("Failed to write PRoot desktop.conf");
        return 1;
    }

    printf("Generated ARM64 PRoot desktop manifest (%s) in %s\n", de, out_dir);
    return 0;
}

int titan_cmd_builder(int argc, char **argv)
{
    if (argc < 1) {
        titan_log_error("Usage: builder <iso|proot> ...");
        return 1;
    }

    if (strcmp(argv[0], "iso") == 0) {
        if (argc < 4) {
            titan_log_error("Usage: builder iso <debian|arch> <desktop|all> <out_dir> [arch]");
            return 1;
        }
        return build_iso_manifest(argv[1], argv[2], argv[3], argc >= 5 ? argv[4] : "amd64");
    }

    if (strcmp(argv[0], "proot") == 0) {
        if (argc < 3) {
            titan_log_error("Usage: builder proot <desktop|all> <out_dir>");
            return 1;
        }
        return build_proot_manifest(argv[1], argv[2]);
    }

    titan_log_error("Unknown builder target (use 'iso' or 'proot')");
    return 1;
}
