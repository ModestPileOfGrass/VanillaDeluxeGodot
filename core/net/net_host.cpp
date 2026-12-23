// See net_host.h
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include "coop.h"
#include "platform.h"
#include "net_ahead.h"
#include "net_api.h"
#include "net_host.h"

static void run(const uint32_t pad[4], int touch_x, int touch_y) {
    CoopPad p[COOP_MAX_PLAYERS];
    for (int i = 0; i < COOP_MAX_PLAYERS; i++) p[i] = {(uint16_t) pad[i], -1, -1};
    p[0].touch_x = (int16_t) touch_x;
    p[0].touch_y = (int16_t) touch_y;
    coop_step(p);
}

// Every PC starts the same game: an empty save memory, a fixed clock, and the settings of the host. Only the view differs.
static int prepare(const char *settings) {
    if (!hw_rom) return 1;
    static uint8_t blank[0x2000];
    memset(blank, 0xff, sizeof blank);
    const uint8_t *rom = hw_rom;
    const uint32_t size = hw_rom_size;
    hw_shutdown();
    hw_fixed_clock = 1;
    if (hw_save_set(blank, sizeof blank)) return 2;
    if (hw_boot(rom, size)) return 3;
    CoopSession s = {COOP_VERSUS, 2, net_host_own_character(), COOP_START_VERSUS, 1, 0, {}};
    if (strstr(settings, "\"coop\"")) return 4;       // the campaign for two is not ready for online play
    net::net_ahead_versus(true);
    return coop_start(&s) ? 5 : 0;
}

extern "C" {
void net_host_open(char (*status)[NET_STATUS_SIZE], volatile uint32_t *number, void *event) {
    net_prepare = prepare;
    net_run = run;
    net_publish(status, number, event);
}
int net_host_command(const char *line) { return net_command(line); }
void net_host_close(void) {
    net_command("leave");
    net_command("close");
}
int net_host_own_character(void) { return net_own_place(); }
}
