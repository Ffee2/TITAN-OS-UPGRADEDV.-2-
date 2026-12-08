#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "titan.h"

int titan_is_proot_env(void)
{
    const char *l2s = getenv("PROOT_L2S_DIR");
    if (l2s && *l2s)
        return 1;

    FILE *fp = fopen("/proc/self/status", "r");
    if (!fp)
        return 0;

    char line[256];
    int proot = 0;
    while (fgets(line, sizeof(line), fp)) {
        int tracer = 0;
        if (sscanf(line, "TracerPid:\t%d", &tracer) == 1 && tracer > 0) {
            proot = 1;
            break;
        }
    }
    fclose(fp);
    return proot;
}

const char *titan_platform_name(void)
{
    if (titan_is_proot_env())
        return "Android PRoot Linux";
#ifdef __ANDROID__
    return "Android (Termux)";
#else
    if (getenv("TERMUX_VERSION"))
        return "Android (Termux)";
    return "Linux";
#endif
}
