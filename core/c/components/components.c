#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <string.h>
#include <sys/utsname.h>
#include "titan.h"

typedef struct {
    const char *layer;
    const char *title;
    const char *items;
} titan_layer_spec;

typedef struct {
    const char *dir;
    const char *role;
} titan_kernel_dir_spec;

static const titan_layer_spec TITAN_LAYERS[] = {
    { "1",  "HARDWARE LAYER",
      "CPU (ALU/MMU/FPU/Cores), Memory (RAM/Swap), Storage (HDD/SSD/NVMe/eMMC/USB), Input, Display/GPU, Net/UART/SPI/I2C" },
    { "2",  "FIRMWARE LAYER",
      "BIOS, UEFI, Device Firmware, ACPI Tables, SMBIOS, Device Tree" },
    { "3",  "BOOTLOADER",
      "GRUB, LILO, U-Boot, EFI Boot Manager, Kernel & Initramfs Loader" },
    { "4",  "LINUX KERNEL",
      "Core, Scheduler, Virtual Memory, Syscalls, Drivers, VFS/EXT4/BTRFS/FAT/NTFS, Net/TCP/IP, IPC, Security/LSM, Power, Block, KVM/Virtio, IRQ, Time, Multi-Arch, eBPF" },
    { "5",  "SYSTEM LIBRARIES",
      "glibc, musl, uClibc-ng, libpthread, libm, libdl, OpenSSL, zlib, libgcc" },
    { "6",  "INIT SYSTEM",
      "systemd, SysVinit, OpenRC, BusyBox init, Service Management, Runlevels/Targets" },
    { "7",  "SYSTEM SERVICES",
      "udev, D-Bus, NetworkManager, logind, journald, Cron, SSH, DNS, Firewall, Audio, Containers" },
    { "8",  "USER INTERFACE",
      "CLI (Bash/Zsh/Fish/Dash/BusyBox), X.Org, Wayland, DEs (GNOME/KDE/XFCE/LXQt/Cinnamon), WMs (i3/Openbox/Sway/Mutter)" },
    { "9",  "APPLICATION LAYER",
      "Web Browsers, Text Editors, Compilers, Dev Tools, Media Players, File Managers, Databases, Office, Games" },
    { "10", "DEV & ADMIN TOOLS",
      "GCC, Clang/LLVM, Binutils, GDB, Make, CMake, Git, strace, perf, ftrace, eBPF, iproute2, iptables, lsmod, modprobe, sysctl" }
};

static const titan_kernel_dir_spec KERNEL_DIRS[] = {
    { "arch/",          "Architecture-specific code (x86, arm64, riscv, mips, powerpc, loongarch)" },
    { "block/",         "Block I/O layer, bio, request queues, I/O schedulers" },
    { "certs/",         "Kernel module & X.509 signing certificates" },
    { "crypto/",        "Kernel cryptographic API & ciphers" },
    { "Documentation/", "Kernel subsystem & ABI documentation" },
    { "drivers/",       "Char, block, PCI, USB, GPU/DRM, network, audio, input, storage drivers" },
    { "fs/",            "VFS, page cache, EXT4, XFS, BTRFS, F2FS, FAT, NTFS, ISO9660, OverlayFS, procfs/sysfs" },
    { "include/",       "Kernel and UAPI headers" },
    { "init/",          "Kernel boot initialization and initramfs startup" },
    { "io_uring/",      "Asynchronous I/O ring subsystem" },
    { "ipc/",           "System V / POSIX IPC (SHM, semaphores, message queues)" },
    { "kernel/",        "Core scheduler, signals, timers, IRQ, locking, BPF, power, tracing" },
    { "lib/",           "Shared kernel utility libraries" },
    { "mm/",            "Virtual/physical memory, paging, SLAB/SLUB, compaction, OOM killer, swap" },
    { "net/",           "Sockets, TCP/UDP, IPv4/IPv6, Netfilter, bridge, VLAN, Wi-Fi/cfg80211" },
    { "rust/",          "Rust kernel bindings and abstractions" },
    { "samples/",       "Example kernel modules and eBPF programs" },
    { "scripts/",       "Kbuild/Kconfig build helpers" },
    { "security/",      "LSM, SELinux, AppArmor, Seccomp, capabilities, integrity" },
    { "sound/",         "ALSA and audio subsystem" },
    { "tools/",         "perf, bpftool, selftests, userspace kernel tools" },
    { "usr/",           "Initramfs generation support" },
    { "virt/",          "KVM hypervisor and virtualization support" }
};

static void audit_group(const char *label, const char *const *cmds, size_t n)
{
    int found = 0;
    printf("%-16s:", label);
    for (size_t i = 0; i < n; i++) {
        if (titan_cmd_exists(cmds[i])) {
            printf(" %s", cmds[i]);
            found++;
        }
    }
    if (found == 0)
        printf(" none detected");
    printf("\n");
}

static int show_layers(void)
{
    titan_heading("TITAN OS ARCHITECTURE LAYERS (components.txt)");
    for (size_t i = 0; i < sizeof(TITAN_LAYERS) / sizeof(TITAN_LAYERS[0]); i++) {
        printf("[%2s] %-18s : %s\n",
               TITAN_LAYERS[i].layer,
               TITAN_LAYERS[i].title,
               TITAN_LAYERS[i].items);
    }
    return 0;
}

static int show_kernel_tree(void)
{
    struct utsname u;
    char buf[256];

    titan_heading("LINUX KERNEL SUBSYSTEM TREE (kernal.txt)");
    if (uname(&u) == 0) {
        printf("Running Kernel  : %s (%s %s)\n", u.release, u.sysname, u.machine);
    }
    if (titan_read_line_file("/proc/sys/kernel/osrelease", buf, sizeof(buf))) {
        printf("Kernel Release  : %s\n", buf);
    }
    printf("Filesystems API : %s\n",
           titan_path_exists("/proc/filesystems") ? "/proc/filesystems readable" : "restricted");
    printf("Cgroups API     : %s\n",
           titan_path_exists("/proc/cgroups") ? "/proc/cgroups readable" : "restricted");
    printf("Modules API     : %s\n\n",
           titan_path_exists("/proc/modules") ? "/proc/modules readable" : "restricted");

    for (size_t i = 0; i < sizeof(KERNEL_DIRS) / sizeof(KERNEL_DIRS[0]); i++) {
        printf("  %-15s %s\n", KERNEL_DIRS[i].dir, KERNEL_DIRS[i].role);
    }
    return 0;
}

static int show_audit(void)
{
    const char *shells[]    = {"bash", "zsh", "fish", "dash", "sh"};
    const char *displays[]  = {"Xorg", "Xvnc", "Xwayland", "wayland-scanner", "termux-x11"};
    const char *desktops[]  = {"xfce4-session", "startlxqt", "i3", "openbox-session",
                               "gnome-session", "startplasma-x11", "cinnamon-session",
                               "sway", "mutter"};
    const char *compilers[] = {"gcc", "clang", "llvm-as", "ld", "ld.lld", "gdb",
                               "make", "cmake", "git", "strace", "perf"};
    const char *admin[]     = {"ip", "iptables", "nft", "sysctl", "lsmod", "modprobe",
                               "systemctl", "dbus-daemon", "fastfetch", "proot"};

    titan_heading("LIVE COMPONENT AUDIT");
    printf("%-16s: %s\n", "Platform", titan_platform_name());
    printf("%-16s: %s\n", "/etc/os-release",
           titan_path_exists("/etc/os-release") ? "present" : "not present (Termux host)");

    audit_group("Shells", shells, sizeof(shells) / sizeof(shells[0]));
    audit_group("Display Servers", displays, sizeof(displays) / sizeof(displays[0]));
    audit_group("Desktops/WMs", desktops, sizeof(desktops) / sizeof(desktops[0]));
    audit_group("Dev Toolchain", compilers, sizeof(compilers) / sizeof(compilers[0]));
    audit_group("Admin/Services", admin, sizeof(admin) / sizeof(admin[0]));
    return 0;
}

int titan_cmd_components(int argc, char **argv)
{
    if (argc < 1 || strcmp(argv[0], "list") == 0)
        return show_layers();
    if (strcmp(argv[0], "kernel") == 0 || strcmp(argv[0], "kernel-tree") == 0)
        return show_kernel_tree();
    if (strcmp(argv[0], "audit") == 0)
        return show_audit();

    titan_log_error("Usage: components [list|kernel|audit]");
    return 1;
}
