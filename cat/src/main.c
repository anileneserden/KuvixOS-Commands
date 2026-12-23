#include <cmd_api.h>

static size_t c_strlen(const char* s) {
    size_t n = 0;
    if (!s) return 0;
    while (s[n] != '\0') n++;
    return n;
}

static void build_path(char* out, size_t out_cap, const char* path, CmdAPI* api) {
    if (!out || out_cap == 0) return;
    out[0] = '\0';
    if (!path || path[0] == '\0') return;

    if (path[0] == '/') {
        size_t i = 0;
        while (path[i] != '\0' && i + 1 < out_cap) {
            out[i] = path[i];
            i++;
        }
        out[i] = '\0';
        return;
    }

    char cwd[192];
    cwd[0] = '\0';
    if (api && api->get_cwd) {
        api->get_cwd(cwd, sizeof(cwd));
    }

    size_t pos = 0;
    if (cwd[0] == '/') {
        size_t clen = c_strlen(cwd);
        while (pos < clen && pos + 1 < out_cap) {
            out[pos] = cwd[pos];
            pos++;
        }
        if (pos > 1 && out[pos - 1] != '/' && pos + 1 < out_cap) {
            out[pos++] = '/';
        }
    } else {
        const char* prefix = "/home/anil/";
        size_t plen = c_strlen(prefix);
        for (size_t i = 0; i < plen && pos + 1 < out_cap; i++) {
            out[pos++] = prefix[i];
        }
    }

    size_t i = 0;
    while (path[i] != '\0' && pos + 1 < out_cap) {
        out[pos++] = path[i++];
    }
    out[pos] = '\0';
}

void main(int argc, char** argv, CmdAPI* api) {
    if (!api || !api->print) return;

    if (argc < 2 || !argv || !argv[1] || argv[1][0] == '\0') {
        api->print("Kullanim: cat <dosya_adi>\n");
        return;
    }

    if (!api->read_file) {
        api->print("Hata: read_file API bagli degil!\n");
        return;
    }

    char resolved[256];
    build_path(resolved, sizeof(resolved), argv[1], api);

    char buffer[1024];
    int bytes = api->read_file(resolved, buffer, sizeof(buffer) - 1);

    /* Bazi implementasyonlar bulunamayan dosyada 0 dondurebilir */
    if (bytes < 0) {
        api->print("Hata: Dosya bulunamadi veya okunamadi!\n");
        return;
    }

    if (bytes == 0 && api->get_file_size) {
        size_t fsz = api->get_file_size(resolved);
        if (fsz == 0) {
            api->print("Hata: Dosya bulunamadi veya okunamadi!\n");
            return;
        }
    }

    if (bytes >= (int)sizeof(buffer)) {
        bytes = (int)sizeof(buffer) - 1;
    }
    buffer[bytes] = '\0';

    api->print(buffer);

    if (bytes > 0 && buffer[bytes - 1] != '\n') {
        api->print("\n");
    }
}