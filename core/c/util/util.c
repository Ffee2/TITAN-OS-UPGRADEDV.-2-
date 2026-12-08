#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "titan.h"

void titan_trim_ws(char *s)
{
    if (!s)
        return;

    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) {
        s[--len] = '\0';
    }

    size_t start = 0;
    while (s[start] && isspace((unsigned char)s[start])) {
        start++;
    }

    if (start > 0) {
        memmove(s, s + start, len - start + 1);
    }
}

int titan_read_line_file(const char *path, char *buf, size_t size)
{
    if (!path || !buf || size == 0)
        return 0;

    FILE *fp = fopen(path, "r");
    if (!fp)
        return 0;

    int ok = 0;
    if (fgets(buf, (int)size, fp) != NULL) {
        buf[strcspn(buf, "\r\n")] = '\0';
        titan_trim_ws(buf);
        ok = (buf[0] != '\0');
    }

    fclose(fp);
    return ok;
}

int titan_path_exists(const char *path)
{
    struct stat st;
    return path && stat(path, &st) == 0;
}

int titan_cmd_exists(const char *cmd)
{
    if (!cmd || !*cmd)
        return 0;

    if (strchr(cmd, '/'))
        return access(cmd, X_OK) == 0;

    const char *path_env = getenv("PATH");
    if (!path_env)
        return 0;

    char *copy = strdup(path_env);
    if (!copy)
        return 0;

    int found = 0;
    char *saveptr = NULL;
    for (char *dir = strtok_r(copy, ":", &saveptr);
         dir != NULL;
         dir = strtok_r(NULL, ":", &saveptr)) {
        char candidate[1024];
        if (!*dir)
            dir = ".";
        int n = snprintf(candidate, sizeof(candidate), "%s/%s", dir, cmd);
        if (n > 0 && (size_t)n < sizeof(candidate) && access(candidate, X_OK) == 0) {
            struct stat st;
            if (stat(candidate, &st) == 0 && S_ISREG(st.st_mode)) {
                found = 1;
                break;
            }
        }
    }

    free(copy);
    return found;
}

int titan_mkdir_p(const char *path)
{
    if (!path || !*path)
        return 0;

    char tmp[1024];
    size_t len = strlen(path);
    if (len >= sizeof(tmp))
        return 0;

    memcpy(tmp, path, len + 1);
    if (len > 1 && tmp[len - 1] == '/')
        tmp[len - 1] = '\0';

    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(tmp, 0755) != 0 && errno != EEXIST)
                return 0;
            *p = '/';
        }
    }

    if (mkdir(tmp, 0755) != 0 && errno != EEXIST)
        return 0;
    return 1;
}

int titan_write_text_file(const char *path, const char *content)
{
    if (!path || !content)
        return 0;

    FILE *fp = fopen(path, "w");
    if (!fp)
        return 0;

    size_t len = strlen(content);
    size_t written = fwrite(content, 1, len, fp);
    int closed = fclose(fp);
    return written == len && closed == 0;
}

int titan_safe_identifier(const char *s)
{
    if (!s || !*s)
        return 0;

    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        if (isalnum(*p) || *p == '-' || *p == '_')
            continue;
        return 0;
    }
    return 1;
}

int titan_fprint_unique_tokens(FILE *out, const char *header,
                               const char *const *lists, size_t count)
{
    if (!out || !lists)
        return 0;

    if (header && *header)
        fprintf(out, "%s\n", header);

    const char *seen[512];
    size_t seen_count = 0;

    for (size_t li = 0; li < count; li++) {
        if (!lists[li] || !*lists[li])
            continue;
        char *copy = strdup(lists[li]);
        if (!copy)
            continue;
        char *saveptr = NULL;
        for (char *tok = strtok_r(copy, " \t\r\n", &saveptr);
             tok != NULL;
             tok = strtok_r(NULL, " \t\r\n", &saveptr)) {
            int dup = 0;
            for (size_t s = 0; s < seen_count; s++) {
                if (strcmp(seen[s], tok) == 0) {
                    dup = 1;
                    break;
                }
            }
            if (!dup && seen_count < sizeof(seen) / sizeof(seen[0])) {
                seen[seen_count++] = strdup(tok);
                fprintf(out, "%s\n", tok);
            }
        }
        free(copy);
    }

    for (size_t s = 0; s < seen_count; s++)
        free((void *)seen[s]);

    return 1;
}
