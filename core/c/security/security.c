#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "titan.h"

static void show_seccomp_status(void)
{
    FILE *fp = fopen("/proc/self/status", "r");
    if (!fp) {
        printf("Seccomp      : unavailable\n");
        return;
    }

    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "Seccomp:", 8) == 0) {
            int mode = 0;
            if (sscanf(line + 8, "%d", &mode) == 1) {
                const char *desc = mode == 0 ? "disabled" :
                                   mode == 1 ? "strict" : "filter (active)";
                printf("Seccomp      : %s (%d)\n", desc, mode);
            }
            break;
        }
    }
    fclose(fp);
}

static void show_listening_tcp(void)
{
    FILE *fp = fopen("/proc/net/tcp", "r");
    if (!fp) {
        printf("TCP sockets  : unavailable (restricted by kernel)\n");
        return;
    }

    char line[512];
    int count = 0;
    if (fgets(line, sizeof(line), fp)) {
        while (fgets(line, sizeof(line), fp)) {
            unsigned int port = 0, state = 0;
            if (sscanf(line, " %*d: %*x:%x %*x:%*x %x", &port, &state) == 2 &&
                state == 0x0A) {
                printf("  LISTEN tcp :%u\n", port);
                count++;
                if (count >= 12)
                    break;
            }
        }
    }
    fclose(fp);
    if (count == 0)
        printf("TCP sockets  : none listening in current view\n");
}

void titan_show_security(void)
{
    const char *fw_tools[] = {"nft", "ufw", "iptables", "firewall-cmd"};
    char buf[256];

    titan_heading("SECURITY ENGINE");

    printf("Effective UID: %u (%s)\n", (unsigned)geteuid(),
           geteuid() == 0 ? (titan_is_proot_env() ? "proot fake-root" : "root")
                          : "unprivileged user");
    printf("PRoot Mode   : %s\n", titan_is_proot_env() ? "yes" : "no");

    show_seccomp_status();

    if (titan_read_line_file("/proc/sys/kernel/yama/ptrace_scope", buf, sizeof(buf)))
        printf("Yama ptrace  : scope %s\n", buf);

    printf("LSM / MAC    : SELinux=%s AppArmor=%s\n",
           titan_path_exists("/sys/fs/selinux") ? "present" : "not exposed",
           titan_path_exists("/sys/kernel/security/apparmor") ? "present" : "not exposed");

    printf("Firewall     :");
    int fw_count = 0;
    for (size_t i = 0; i < sizeof(fw_tools) / sizeof(fw_tools[0]); i++) {
        if (titan_cmd_exists(fw_tools[i])) {
            printf(" %s", fw_tools[i]);
            fw_count++;
        }
    }
    if (fw_count == 0)
        printf(" none installed");
    printf("\n");

    mode_t u = umask(0);
    umask(u);
    printf("Process umask: %04o\n", (unsigned)u);

    printf("Listening TCP:\n");
    show_listening_tcp();
}
