#include <stdint.h>
#include <stddef.h>
#include "cmd_api.h"

#define MKDIR_PATH_MAX 256

static int mk_str_eq(const char* a, const char* b) {
    if (!a || !b) return 0;
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

static size_t mk_strlen(const char* s) {
    size_t n = 0;
    if (!s) return 0;
    while (s[n]) n++;
    return n;
}

static void mk_copy_str(char* dst, const char* src, size_t cap) {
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

static void mk_print_int(CmdAPI* api, int v) {
    char buf[16];
    int i = 0;
    if (v < 0) {
        api->print("-");
        v = -v;
    }
    if (v == 0) {
        buf[i++] = '0';
    } else {
        while (v > 0 && i < 15) {
            buf[i++] = (char)('0' + (v % 10));
            v /= 10;
        }
    }
    while (i > 0) {
        char ch[2] = { buf[--i], '\0' };
        api->print(ch);
    }
}

static void mk_log_mkdir(CmdAPI* api, const char* target, int has_fn, int rc) {
    if (!api || !api->print) return;
    api->print("[MKDIR-DBG] target='");
    api->print(target ? target : "(null)");
    api->print("' has_mkdir=");
    mk_print_int(api, has_fn);
    api->print(" rc=");
    mk_print_int(api, rc);
    api->print("\n");
}

static void mk_resolve_target(CmdAPI* api, const char* raw_path, char* out, size_t cap) {
    if (!out || cap == 0) return;
    out[0] = '\0';
    if (!raw_path || raw_path[0] == '\0') return;

    if (raw_path[0] == '/') {
        mk_copy_str(out, raw_path, cap);
    } else {
        char cwd[MKDIR_PATH_MAX];
        cwd[0] = '\0';
        if (api && api->get_cwd && api->get_cwd(cwd, sizeof(cwd)) >= 0 && cwd[0] != '\0') {
            size_t clen = mk_strlen(cwd);
            mk_copy_str(out, cwd, cap);
            if (clen > 0 && out[clen - 1] != '/' && clen + 1 < cap) {
                out[clen++] = '/';
                out[clen] = '\0';
            }
            size_t cur = mk_strlen(out);
            mk_copy_str(out + cur, raw_path, cap - cur);
        } else {
            mk_copy_str(out, raw_path, cap);
        }
    }

    /* Sondaki gereksiz '/' karakterlerini temizle (kok '/' haric) */
    size_t len = mk_strlen(out);
    while (len > 1 && out[len - 1] == '/') {
        out[--len] = '\0';
    }
}

static int mk_call_api_mkdir(CmdAPI* api, const char* path) {
    int has_fn = (api && api->mkdir) ? 1 : 0;
    int rc = -1;
    if (has_fn) {
        rc = api->mkdir(path);
    }
    mk_log_mkdir(api, path, has_fn, rc);
    return rc;
}

static int mk_create_one(CmdAPI* api, const char* path, int parents) {
    char resolved[MKDIR_PATH_MAX];
    mk_resolve_target(api, path, resolved, sizeof(resolved));
    if (resolved[0] == '\0') return -1;

    if (parents) {
        char cur[MKDIR_PATH_MAX];
        size_t len = mk_strlen(resolved);
        for (size_t i = 1; i <= len; i++) {
            if (resolved[i] == '/' || resolved[i] == '\0') {
                size_t seg_len = i;
                if (seg_len >= sizeof(cur)) seg_len = sizeof(cur) - 1;
                mk_copy_str(cur, resolved, seg_len + 1);
                cur[seg_len] = '\0';
                if (cur[0] == '\0') continue;

                /* Zaten dizin ise -p modunda hata verme */
                char probe[64];
                if (api->read_dir && api->read_dir(cur, probe, sizeof(probe)) >= 0) {
                    continue;
                }

                int rc = mk_call_api_mkdir(api, cur);
                if (rc < 0) {
                    api->print("mkdir: dizin olusturulamadi: ");
                    api->print(cur);
                    api->print("\n");
                    return -1;
                }
            }
        }
        return 0;
    }

    char probe[64];
    if (api->read_dir && api->read_dir(resolved, probe, sizeof(probe)) >= 0) {
        api->print("mkdir: '");
        api->print(resolved);
        api->print("' zaten mevcut\n");
        return -1;
    }

    int rc = mk_call_api_mkdir(api, resolved);
    if (rc < 0) {
        api->print("mkdir: dizin olusturulamadi: ");
        api->print(resolved);
        api->print("\n");
        return -1;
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
        if (mk_str_eq(argv[i], "-p")) {
            parents = 1;
        } else if (argv[i][0] == '-' && argv[i][1] != '\0') {
            api->print("mkdir: gecersiz bayrak: ");
            api->print(argv[i]);
            api->print("\n");
            return 1;
        } else {
            target_count++;
            if (mk_create_one(api, argv[i], parents) < 0) {
                exit_code = 1;
            }
        }
    }

    if (target_count == 0) {
        api->print("kullanim: mkdir [-p] <dizin...>\n");
        return 1;
    }

    return exit_code;
}