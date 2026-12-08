#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "titan.h"

#define MAX_LOGO_LINES 2048

static int char_density(char c)
{
    static const char ramp[] = " .:-=+*#%@";
    const char *p = strchr(ramp, c);
    if (p)
        return (int)(p - ramp);
    if (c == '\0' || c == ' ')
        return 0;
    return 5;
}

static char density_char(int idx)
{
    static const char ramp[] = " .:-=+*#%@";
    if (idx < 0)
        idx = 0;
    if (idx > 9)
        idx = 9;
    return ramp[idx];
}

typedef struct {
    char **lines;
    size_t height;
    size_t width;
} ascii_grid;

static void free_grid(ascii_grid *g)
{
    if (!g || !g->lines)
        return;
    for (size_t i = 0; i < g->height; i++)
        free(g->lines[i]);
    free(g->lines);
    g->lines = NULL;
    g->height = 0;
    g->width = 0;
}

static int load_grid(const char *path, ascii_grid *g)
{
    FILE *fp = fopen(path, "r");
    if (!fp)
        return 0;

    g->lines = calloc(MAX_LOGO_LINES, sizeof(char *));
    g->height = 0;
    g->width = 0;
    if (!g->lines) {
        fclose(fp);
        return 0;
    }

    char buf[4096];
    while (g->height < MAX_LOGO_LINES && fgets(buf, sizeof(buf), fp)) {
        buf[strcspn(buf, "\r\n")] = '\0';
        size_t len = strlen(buf);
        if (len > g->width)
            g->width = len;
        g->lines[g->height] = strdup(buf);
        if (!g->lines[g->height]) {
            fclose(fp);
            free_grid(g);
            return 0;
        }
        g->height++;
    }

    fclose(fp);
    return g->height > 0 && g->width > 0;
}

static int scale_grid(const ascii_grid *g, int out_w, int out_h, FILE *out)
{
    if (out_w < 8 || out_w > 400 || out_h < 4 || out_h > 200)
        return 0;

    for (int r = 0; r < out_h; r++) {
        size_t y0 = (size_t)r * g->height / (size_t)out_h;
        size_t y1 = (size_t)(r + 1) * g->height / (size_t)out_h;
        if (y1 <= y0)
            y1 = y0 + 1;
        if (y1 > g->height)
            y1 = g->height;

        for (int c = 0; c < out_w; c++) {
            size_t x0 = (size_t)c * g->width / (size_t)out_w;
            size_t x1 = (size_t)(c + 1) * g->width / (size_t)out_w;
            if (x1 <= x0)
                x1 = x0 + 1;
            if (x1 > g->width)
                x1 = g->width;

            long sum = 0;
            long samples = 0;
            for (size_t y = y0; y < y1; y++) {
                size_t linelen = strlen(g->lines[y]);
                for (size_t x = x0; x < x1; x++) {
                    char ch = (x < linelen) ? g->lines[y][x] : ' ';
                    sum += char_density(ch);
                    samples++;
                }
            }
            int avg = samples > 0 ? (int)((sum + samples / 2) / samples) : 0;
            fputc(density_char(avg), out);
        }
        fputc('\n', out);
    }
    return 1;
}

int titan_cmd_logo(int argc, char **argv)
{
    if (argc < 2) {
        titan_log_error("Usage: logo <scale|preview> <input_file> [width] [height] [out_file]");
        return 1;
    }

    const char *sub = argv[0];
    const char *in_path = argv[1];
    ascii_grid g;
    if (!load_grid(in_path, &g)) {
        titan_log_error("Cannot read ASCII logo file");
        return 1;
    }

    if (strcmp(sub, "preview") == 0) {
        printf("Source: %s (%zu lines x %zu cols)\n\n", in_path, g.height, g.width);
        scale_grid(&g, 78, 34, stdout);
        free_grid(&g);
        return 0;
    }

    if (strcmp(sub, "scale") == 0) {
        int out_w = (argc >= 3) ? atoi(argv[2]) : 78;
        int out_h = (argc >= 4) ? atoi(argv[3]) : 34;
        const char *out_path = (argc >= 5) ? argv[4] : NULL;

        FILE *out = stdout;
        if (out_path && *out_path) {
            out = fopen(out_path, "w");
            if (!out) {
                free_grid(&g);
                titan_log_error("Cannot open logo output path for writing");
                return 1;
            }
        }

        int ok = scale_grid(&g, out_w, out_h, out);
        if (out != stdout)
            fclose(out);
        free_grid(&g);
        if (!ok) {
            titan_log_error("Invalid logo target dimensions");
            return 1;
        }
        if (out_path)
            printf("Generated scaled logo (%dx%d): %s\n", out_w, out_h, out_path);
        return 0;
    }

    free_grid(&g);
    titan_log_error("Unknown logo subcommand (use 'scale' or 'preview')");
    return 1;
}
