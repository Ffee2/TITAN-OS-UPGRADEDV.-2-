#define _POSIX_C_SOURCE 200809L

#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include "titan.h"

static void print_sys_field(const char *label, const char *path)
{
    char buf[256];
    if (titan_read_line_file(path, buf, sizeof(buf))) {
        printf("%-18s: %s\n", label, buf);
    }
}

static void show_block_devices(void)
{
    DIR *dir = opendir("/sys/block");
    if (!dir) {
        printf("%-18s: unavailable\n", "Block devices");
        return;
    }

    int count = 0;
    struct dirent *ent;
    printf("%-18s:", "Block devices");
    while ((ent = readdir(dir)) != NULL) {
        if (ent->d_name[0] == '.')
            continue;
        if (strncmp(ent->d_name, "loop", 4) == 0 ||
            strncmp(ent->d_name, "ram", 3) == 0)
            continue;
        printf(" %s", ent->d_name);
        count++;
        if (count >= 12)
            break;
    }
    if (count == 0)
        printf(" none exposed");
    printf("\n");
    closedir(dir);
}

static void show_drm_cards(void)
{
    DIR *dir = opendir("/sys/class/drm");
    if (!dir) {
        printf("%-18s: unavailable\n", "Display/DRM");
        return;
    }

    int count = 0;
    struct dirent *ent;
    printf("%-18s:", "Display/DRM");
    while ((ent = readdir(dir)) != NULL) {
        if (strncmp(ent->d_name, "card", 4) != 0 || strchr(ent->d_name, '-'))
            continue;
        printf(" %s", ent->d_name);
        count++;
    }
    if (count == 0)
        printf(" none exposed (Android/headless or VM fallback)");
    printf("\n");
    closedir(dir);
}

static void show_input_devices(void)
{
    FILE *fp = fopen("/proc/bus/input/devices", "r");
    if (!fp) {
        printf("%-18s: unavailable (restricted)\n", "Input devices");
        return;
    }

    char line[256];
    int count = 0;
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "N: Name=", 8) == 0) {
            char *name = line + 8;
            name[strcspn(name, "\r\n")] = '\0';
            printf("  - %s\n", name);
            count++;
            if (count >= 8)
                break;
        }
    }
    fclose(fp);
    if (count == 0)
        printf("%-18s: none reported\n", "Input devices");
}

void titan_show_hardware(void)
{
    titan_heading("HARDWARE & FIRMWARE ENGINE");

    print_sys_field("Board Vendor", "/sys/class/dmi/id/sys_vendor");
    print_sys_field("Product Name", "/sys/class/dmi/id/product_name");
    print_sys_field("BIOS Version", "/sys/class/dmi/id/bios_version");
    print_sys_field("Device Tree", "/proc/device-tree/model");
    printf("%-18s: %s\n", "Firmware Mode",
           titan_path_exists("/sys/firmware/efi") ? "UEFI" : "BIOS / DeviceTree");
    printf("%-18s: %s\n", "ACPI Tables",
           titan_path_exists("/sys/firmware/acpi/tables") ? "present" : "unavailable");

    show_drm_cards();
    show_block_devices();

    printf("\nInput Devices:\n");
    show_input_devices();
}
