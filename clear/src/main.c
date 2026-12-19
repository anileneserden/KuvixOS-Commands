#include <cmd_api.h>

void main(int argc, char** argv, CmdAPI* api) {
    (void)argc;
    (void)argv;

    if (!api) return;
    if (!api->clear) {
        if (api->print) api->print("[clear] api->clear == NULL\n");
        return;
    }

    if (api->print) api->print("[clear] calling clear()\n");
    api->clear();
}