#include <cmd_api.h>

static int str_eq(const char* a, const char* b) {
    if (!a || !b) return 0;
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

static void print_key(CmdAPI* api, const char* key, const char* header) {
    char buf[1024];
    for (uint32_t i = 0; i < sizeof(buf); i++) buf[i] = 0;

    int rc = api->get_driver_value("ehci", key, buf, sizeof(buf) - 1);
    if (rc < 0 || buf[0] == '\0') {
        api->print(header);
        api->print(" (desteklenmiyor veya bos)\n");
        return;
    }
    api->print(header);
    api->print(buf);
    if (buf[0] && buf[rc > 0 ? (uint32_t)(rc - 1) : 0] != '\n') {
        api->print("\n");
    }
}

void main(int argc, char** argv, CmdAPI* api) {
    if (!api || !api->print || !api->get_driver_value) return;

    int verbose = 0;
    for (int i = 1; i < argc; i++) {
        if (str_eq(argv[i], "-v") || str_eq(argv[i], "--verbose")) {
            verbose = 1;
        }
    }

    print_key(api, "usb_devs", "USB Aygitlari:\n");
    if (verbose) {
        print_key(api, "usb_msc_list", "USB Mass Storage:\n");
    }
}