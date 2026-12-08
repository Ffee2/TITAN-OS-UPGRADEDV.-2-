#include <stdio.h>
#include <string.h>
#include "titan.h"

static void titan_help(void)
{
    titan_heading("COMMAND CENTER");

    printf("info        System information\n");
    printf("cpu         CPU information\n");
    printf("memory      RAM information\n");
    printf("storage     Storage information\n");
    printf("network     Network diagnostics\n");
    printf("processes   Process monitoring\n");
    printf("battery     Battery information\n");
    printf("hardware    Hardware, firmware & DRM/block detection\n");
    printf("performance CPU governor, load & thermals\n");
    printf("security    Security posture & TCP listeners\n");
    printf("components  OS architecture layers, kernel tree & audit\n");
    printf("desktop     Desktop environments & WM package/xinitrc manager\n");
    printf("logo        Fastfetch ASCII logo scaler & preview\n");
    printf("builder     Debian/Arch Live-ISO & PRoot manifest generator\n");
    printf("help        Show commands\n");
    printf("--version   Show version\n");
}

int main(int argc, char *argv[])
{
    if (argc < 2 || strcmp(argv[1], "info") == 0) {
        titan_show_info();
        return 0;
    }

    const char *cmd = argv[1];
    if (strcmp(cmd, "cpu") == 0) {
        titan_show_cpu();
    } else if (strcmp(cmd, "memory") == 0) {
        titan_show_memory();
    } else if (strcmp(cmd, "storage") == 0) {
        titan_show_storage();
    } else if (strcmp(cmd, "network") == 0) {
        titan_show_network();
    } else if (strcmp(cmd, "processes") == 0) {
        titan_show_processes();
    } else if (strcmp(cmd, "battery") == 0) {
        show_battery();
    } else if (strcmp(cmd, "hardware") == 0) {
        titan_show_hardware();
    } else if (strcmp(cmd, "performance") == 0) {
        titan_show_performance();
    } else if (strcmp(cmd, "security") == 0) {
        titan_show_security();
    } else if (strcmp(cmd, "components") == 0) {
        return titan_cmd_components(argc - 2, argv + 2);
    } else if (strcmp(cmd, "desktop") == 0) {
        return titan_cmd_desktop(argc - 2, argv + 2);
    } else if (strcmp(cmd, "logo") == 0) {
        return titan_cmd_logo(argc - 2, argv + 2);
    } else if (strcmp(cmd, "builder") == 0) {
        return titan_cmd_builder(argc - 2, argv + 2);
    } else if (strcmp(cmd, "help") == 0 || strcmp(cmd, "--help") == 0 || strcmp(cmd, "-h") == 0) {
        titan_help();
    } else if (strcmp(cmd, "--version") == 0 || strcmp(cmd, "version") == 0) {
        printf("TITAN OS Native Engine v%s\n", TITAN_VERSION);
        printf("Created by %s\n", TITAN_AUTHOR);
    } else {
        titan_log_error("Unknown command. Use: titan-native help");
        return 1;
    }

    return 0;
}
