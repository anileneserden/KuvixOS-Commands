#include <stdint.h>
#include <stddef.h>
#include "cmd_api.h"

#define LS_MAX_ENTRIES 128
#define LS_NAME_MAX    128
#define LS_PATH_MAX    256

typedef struct {
    char     name[LS_NAME_MAX];
    uint32_t size;
    uint8_t  is_dir;
} ls_entry_t;

static int ls_str_eq(const char* a, const char* b) {
    if (!a || !b) return 0;
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

static void ls_copy_str(char* dst, const char* src, uint32_t cap) {
    if (!dst || cap == 0u) return;
    uint32_t i = 0u;
    if (src) {
        while (src[i] && i + 1u < cap) {
            dst[i] = src[i];
            i++;
        }
    }
    dst[i] = '\0';
}

static void ls_join_path(char* out, uint32_t cap, const char* base, const char* name) {
    if (!out || cap == 0u) return;
    uint32_t pos = 0u;

    if (base && base[0] != '\0') {
        while (base[pos] && pos + 1u < cap) {
            out[pos] = base[pos];
            pos++;
        }
        if (pos > 0u && out[pos - 1u] != '/' && pos + 1u < cap) {
            out[pos++] = '/';
        }
    }

    if (name) {
        uint32_t i = 0u;
        while (name[i] && pos + 1u < cap) {
            out[pos++] = name[i++];
        }
    }
    out[pos] = '\0';
}

static void ls_print_uint(CmdAPI* api, uint32_t v) {
    char buf[16];
    int i = 0;
    if (v == 0u) {
        buf[i++] = '0';
    } else {
        while (v > 0u && i < 15) {
            buf[i++] = (char)('0' + (v % 10u));
            v /= 10u;
        }
    }
    while (i > 0) {
        char ch[2] = { buf[--i], '\0' };
        api->print(ch);
    }
}

static int ls_parse_entries(const char* text, ls_entry_t* out, int max_cnt) {
    if (!text || !out || max_cnt <= 0) return 0;
    int count = 0;
    const char* p = text;

    while (*p && count < max_cnt) {
        while (*p == '\n' || *p == '\r') p++;
        if (!*p) break;

        ls_entry_t ent;
        ent.name[0] = '\0';
        ent.size = 0u;
        ent.is_dir = 0u;

        /* Satir formati: "d 0 bin" / "f 13968 lsusb" veya yalnizca isim */
        if ((p[0] == 'd' || p[0] == 'f') && p[1] == ' ') {
            ent.is_dir = (p[0] == 'd') ? 1u : 0u;
            p += 2;
            uint32_t sz = 0u;
            while (*p >= '0' && *p <= '9') {
                sz = sz * 10u + (uint32_t)(*p - '0');
                p++;
            }
            ent.size = sz;
            while (*p == ' ') p++;
        }

        uint32_t n = 0u;
        while (*p && *p != '\n' && *p != '\r' && n + 1u < LS_NAME_MAX) {
            ent.name[n++] = *p++;
        }
        ent.name[n] = '\0';
        while (*p && *p != '\n' && *p != '\r') p++;

        if (ent.name[0] != '\0') {
            out[count++] = ent;
        }
    }
    return count;
}

int main(int argc, char** argv, CmdAPI* api) {
    if (!api || !api->print || !api->read_dir) return 1;

    int long_fmt = 0;
    const char* target = NULL;

    for (int i = 1; i < argc; i++) {
        if (!argv || !argv[i]) continue;
        if (ls_str_eq(argv[i], "-l")) {
            long_fmt = 1;
        } else if (argv[i][0] != '-') {
            target = argv[i];
        } else {
            api->print("ls: gecersiz bayrak: ");
            api->print(argv[i]);
            api->print("\n");
            return 1;
        }
    }

    char path[LS_PATH_MAX];
    path[0] = '\0';

    if (!target || ls_str_eq(target, ".")) {
        if (api->get_cwd && api->get_cwd(path, sizeof(path)) >= 0 && path[0] != '\0') {
            /* cwd alindi */
        } else {
            ls_copy_str(path, "/", sizeof(path));
        }
    } else {
        ls_copy_str(path, target, sizeof(path));
    }

    char raw[4096];
    raw[0] = '\0';

    int rc = api->read_dir(path, raw, sizeof(raw));
    if (rc < 0) {
        api->print("ls: dizin okunamadi: ");
        api->print(path);
        api->print("\n");
        return 1;
    }

    ls_entry_t entries[LS_MAX_ENTRIES];
    int count = ls_parse_entries(raw, entries, LS_MAX_ENTRIES);

    for (int i = 0; i < count; i++) {
        if (long_fmt) {
            uint32_t sz = entries[i].size;
            if (!entries[i].is_dir && sz == 0u && api->get_file_size) {
                char full[LS_PATH_MAX];
                ls_join_path(full, sizeof(full), path, entries[i].name);
                int fsz = api->get_file_size(full);
                if (fsz >= 0) sz = (uint32_t)fsz;
            }
            api->print(entries[i].is_dir ? "d " : "- ");
            ls_print_uint(api, sz);
            api->print(" ");
        }
        api->print(entries[i].name);
        api->print(long_fmt ? "\n" : "  ");
    }

    if (!long_fmt && count > 0) {
        api->print("\n");
    }
    return 0;
}