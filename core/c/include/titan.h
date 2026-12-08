#ifndef TITAN_H
#define TITAN_H

#include <stddef.h>
#include <stdio.h>

#define TITAN_VERSION "0.3.0"
#define TITAN_AUTHOR "BARATH"
#define TITAN_NAME "TITAN OS"
#define TITAN_ID "titan-os"

/* Shared formatting & logging (core/c/core.c) */
void titan_heading(const char *name);
void titan_log_error(const char *message);

/* Platform & utility helpers (core/c/system/platform.c, core/c/util/util.c) */
const char *titan_platform_name(void);
int titan_is_proot_env(void);
int titan_read_line_file(const char *path, char *buf, size_t size);
int titan_path_exists(const char *path);
int titan_cmd_exists(const char *cmd);
void titan_trim_ws(char *s);
int titan_mkdir_p(const char *path);
int titan_write_text_file(const char *path, const char *content);
int titan_safe_identifier(const char *s);
int titan_fprint_unique_tokens(FILE *out, const char *header,
                               const char *const *lists, size_t count);

/* Core diagnostic modules */
void titan_show_info(void);
void titan_show_cpu(void);
void titan_show_memory(void);
void titan_show_storage(void);
void titan_show_network(void);
void titan_show_processes(void);
void show_battery(void);
void titan_show_hardware(void);
void titan_show_performance(void);
void titan_show_security(void);

/* OS architecture, desktop, logo & image builder modules */
int titan_cmd_components(int argc, char **argv);
int titan_cmd_desktop(int argc, char **argv);
int titan_cmd_logo(int argc, char **argv);
int titan_cmd_builder(int argc, char **argv);

/* Internal lookup helpers shared between desktop & builder modules */
typedef struct {
    const char *id;
    const char *name;
    const char *kind;          /* "Desktop Environment" or "Window Manager" */
    const char *protocol;      /* "x11", "wayland", "wayland/x11" */
    const char *session_bin;
    const char *start_cmd;
    const char *proot_support; /* "full", "partial", "experimental" */
    const char *iso_support;   /* "full" */
    const char *deb_packages;
    const char *arch_packages;
    const char *notes;
} titan_desktop_profile;

const titan_desktop_profile *titan_desktop_all(size_t *count);
const titan_desktop_profile *titan_desktop_find(const char *id);

#endif
