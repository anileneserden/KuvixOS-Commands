#include <stdint.h>
#include <stddef.h>
#include "cmd_api.h"

#define RMDIR_PATH_MAX 256

static int rm_str_eq(const char* a, const char* b) {
    if (!a || !b) return 0;
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

static size_t rm_strlen(const char* s) {
    size_t n = 0;
    if (!s) return 0;
    while (s[n]) n++;
    return n;
}

static void rm_copy_str(char* dst, const char* src, size_t cap) {
    if (!dst || cap == 0) return;
    size_t i = 0;
    if (src) {
        while (src[i] && i + 1 < cap) {
            dst[i] = src[i];
            i++;
        }
    }
    dst[i] = '\0';
}

static void rm_resolve_target(CmdAPI* api, const char* raw_path, char* out, size_t cap) {
    if (!out || cap == 0) return;
    out[0] = '\0';
    if (!raw_path || raw_path[0] == '\0') return;

    if (raw_path[0] == '/') {
        rm_copy_str(out, raw_path, cap);
    } else {
        char cwd[RMDIR_PATH_MAX];
        cwd[0] = '\0';
        if (api && api->get_cwd && api->get_cwd(cwd, sizeof(cwd)) >= 0 && cwd[0] != '\0') {
            size_t clen = rm_strlen(cwd);
            rm_copy_str(out, cwd, cap);
            if (clen > 0 && out[clen - 1] != '/' && clen + 1 < cap) {
                out[clen++] = '/';
                out[clen] = '\0';
            }
            size_t cur = rm_strlen(out);
            rm_copy_str(out + cur, raw_path, cap - cur);
        } else {
            rm_copy_str(out, raw_path, cap);
        }
    }

    /* Kok '/' haric sondaki '/' karakterlerini temizle */
    size_t len = rm_strlen(out);
    while (len > 1 && out[len - 1] == '/') {
        out[--len] = '\0';
    }
}

static int rm_is_only_dots_or_empty(const char* buf) {
    if (!buf || buf[0] == '\0') return 1;

    const char* p = buf;
    while (*p) {
        const char* start = p;
        while (*p && *p != '\n') p++;
        size_t len = (size_t)(p - start);

        if (len > 0) {
            int is_dot = (len == 1 && start[0] == '.');
            int is_dotdot = (len == 2 && start[0] == '.' && start[1] == '.');
            if (!is_dot && !is_dotdot) return 0;
        }
        if (*p == '\n') p++;
    }
    return 1;
}

static int rm_is_empty_dir(CmdAPI* api, const char* path) {
    if (!api || !api->read_dir) return 1;
    char probe[256];
    int n = api->read_dir(path, probe, sizeof(probe) - 1);
    if (n < 0) return -1;
    if ((size_t)n >= sizeof(probe)) n = (int)(sizeof(probe) - 1);
    probe[n] = '\0';
    return rm_is_only_dots_or_empty(probe) ? 1 : 0;
}

static int rm_remove_one(CmdAPI* api, const char* raw_path, int parents) {
    char vfs_path[RMDIR_PATH_MAX];
    rm_resolve_target(api, raw_path, vfs_path, sizeof(vfs_path));
    if (vfs_path[0] == '\0' || rm_str_eq(vfs_path, "/")) {
        api->print("rmdir: gecersiz veya kok dizin silinemez\n");
        return -1;
    }

    if (!api->rmdir) {
        api->print("rmdir: cekirdek rmdir destegi yok\n");
        return -1;
    }

    int first = 1;
    while (1) {
        int empty = rm_is_empty_dir(api, vfs_path);
        if (empty < 0) {
            if (first) {
                api->print("rmdir: dizin bulunamadi: ");
                api->print(vfs_path);
                api->print("\n");
                return -1;
            }
            return 0;
        }
        if (empty == 0) {
            if (first) {
                api->print("rmdir: dizin bos degil: ");
                api->print(vfs_path);
                api->print("\n");
                return -1;
            }
            return 0;
        }

        if (api->rmdir(vfs_path) < 0) {
            if (first) {
                api->print("rmdir: dizin silinemedi: ");
                api->print(vfs_path);
                api->print("\n");
                return -1;
            }
            return 0;
        }

        first = 0;
        if (!parents) break;

        size_t len = rm_strlen(vfs_path);
        while (len > 1 && vfs_path[len - 1] != '/') len--;
        if (len <= 1) break;
        vfs_path[len - 1] = '\0';
    }

    return 0;
}

int main(int argc, char** argv, CmdAPI* api) {
    if (!api || !api->print) return 1;

    int parents = 0;
    int target_count = 0;
    int exit_code = 0;

    for (int i = 1; i < argc; i++) {
        if (!argv || !argv[i]) continue;
        if (rm_str_eq(argv[i], "-p")) {
            parents = 1;
        } else if (argv[i][0] == '-' && argv[i][1] != '\0') {
            api->print("rmdir: gecersiz bayrak: ");
            api->print(argv[i]);
            api->print("\n");
            return 1;
        } else {
            target_count++;
            if (rm_remove_one(api, argv[i], parents) < 0) {
                exit_code = 1;
            }
        }
    }

    if (target_count == 0) {
        api->print("kullanim: rmdir [-p] <dizin...>\n");
        return 1;
    }

    return exit_code;
}