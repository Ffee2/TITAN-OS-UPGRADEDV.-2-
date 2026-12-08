#define _POSIX_C_SOURCE 200809L

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "titan.h"

void titan_show_performance(void)
{
    char buf[256];

    titan_heading("PERFORMANCE ENGINE");

    if (titan_read_line_file("/proc/loadavg", buf, sizeof(buf))) {
        printf("Load average : %s\n", buf);
    } else {
        printf("Load average : unavailable\n");
    }

    FILE *up = fopen("/proc/uptime", "r");
    if (up) {
        double secs = 0.0;
        if (fscanf(up, "%lf", &secs) == 1) {
            long total = (long)secs;
            long days = total / 86400;
            long hrs = (total % 86400) / 3600;
            long mins = (total % 3600) / 60;
            printf("Uptime       : %ldd %ldh %ldm\n", days, hrs, mins);
        }
        fclose(up);
    }

    if (titan_read_line_file(
            "/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor",
            buf, sizeof(buf))) {
        printf("Governor     : %s\n", buf);
    } else {
        printf("Governor     : unavailable (restricted or VM)\n");
    }

    long cpus = sysconf(_SC_NPROCESSORS_ONLN);
    int freq_printed = 0;
    for (long i = 0; i < cpus && i < 16; i++) {
        char path[128];
        snprintf(path, sizeof(path),
                 "/sys/devices/system/cpu/cpu%ld/cpufreq/scaling_cur_freq", i);
        if (titan_read_line_file(path, buf, sizeof(buf))) {
            long khz = atol(buf);
            if (khz > 0) {
                printf("CPU%-2ld freq   : %ld MHz\n", i, khz / 1000);
                freq_printed = 1;
            }
        }
    }
    if (!freq_printed)
        printf("CPU freqs    : unavailable (restricted or VM)\n");

    DIR *therm = opendir("/sys/class/thermal");
    if (therm) {
        struct dirent *ent;
        int tcount = 0;
        while ((ent = readdir(therm)) != NULL) {
            if (strncmp(ent->d_name, "thermal_zone", 12) != 0)
                continue;
            char tpath[256], ttype[64] = "zone", tval[64];
            snprintf(tpath, sizeof(tpath), "/sys/class/thermal/%s/type", ent->d_name);
            titan_read_line_file(tpath, ttype, sizeof(ttype));
            snprintf(tpath, sizeof(tpath), "/sys/class/thermal/%s/temp", ent->d_name);
            if (titan_read_line_file(tpath, tval, sizeof(tval))) {
                long mc = atol(tval);
                printf("Thermal %-12.12s: %.1f C\n", ttype, mc / 1000.0);
                tcount++;
                if (tcount >= 6)
                    break;
            }
        }
        closedir(therm);
    }
}
