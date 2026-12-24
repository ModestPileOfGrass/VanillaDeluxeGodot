// nsmb_core.exe: the original game in its own small process. Started and owned by the display (link_client.cpp).
// It does what the shared memory asks for and ends when it is told to, or when the display is gone.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../coop/coop.h"
#include "../../coop/group.h"
#include "../../deluxe/deluxe.h"
#include "../../platform/platform.h"
#include "../link_os.h"
#include "host.h"
#include "../../net/net_api.h"
#include "../../net/net_host.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

extern "C" void (*hw_panic_hook)(const char *text);

LinkMemory *host_link;
static LinkMap memory_map, rom_map;
static void *request_event, *answer_event;

// Called for a crash of the game too (host_win.cpp). The display shows this text and offers a restart.
static void on_panic(const char *text) {
    snprintf(host_link->message, sizeof host_link->message, "%s", text);
    host_link->status = LINK_FAILED;
}

// The full report with the call stack goes to the log file, by the filter that host_win.cpp installs.
static LPTOP_LEVEL_EXCEPTION_FILTER report;
static LONG CALLBACK on_crash(EXCEPTION_POINTERS *e) {
    char text[200];
    snprintf(text, sizeof text, "crash %08lx at %p, picture %u, line %d", e->ExceptionRecord->ExceptionCode,
             e->ExceptionRecord->ExceptionAddress, hw_frame, hw_line);
    on_panic(text);
    return report ? report(e) : EXCEPTION_EXECUTE_HANDLER;
}

// The test picture (fake_core.exe) has no scheduler.
extern "C" {
bool host_no_ahead(void) { return false; }
int host_no_command(const LinkCommand *) { return -1; }
void host_no_stop(void) {}
int host_no_net(const char *) { return 2; }
}
#pragma comment(linker, "/alternatename:_net_host_command=_host_no_net")
extern "C" int host_no_coop(const CoopSession *) { return 1; }
#pragma comment(linker, "/alternatename:_coop_start=_host_no_coop")
extern "C" {
int host_no_group(int, char **) { return -1; }
void host_no_rom(void *, uint32_t) {}
int host_no_group_start(const CoopSession *, int) { return 1; }
const char *host_no_error(void) { return ""; }
int host_no_minigames(void) { return 1; }
}
#pragma comment(linker, "/alternatename:_group_main=_host_no_group")
extern "C" int host_not_running(void) { return 0; }
#pragma comment(linker, "/alternatename:_group_running=_host_not_running")
#pragma comment(linker, "/alternatename:_group_rom=_host_no_rom")
#pragma comment(linker, "/alternatename:_group_end=_host_no_stop")
#pragma comment(linker, "/alternatename:_group_start=_host_no_group_start")
#pragma comment(linker, "/alternatename:_group_error=_host_no_error")
#pragma comment(linker, "/alternatename:_core_start_minigames=_host_no_minigames")
extern "C" void host_no_deluxe(int) {}
#pragma comment(linker, "/alternatename:_deluxe_reset=_host_no_deluxe")
extern "C" void host_play_one(const LinkInput *in) { hw_step(in->pad[0] & 0xfffff, in->pen[0][0], in->pen[0][1]); }
#pragma comment(linker, "/alternatename:_host_play=_host_play_one")
#pragma comment(linker, "/alternatename:_net_host_close=_host_no_stop")
#pragma comment(linker, "/alternatename:_net_host_open=_host_no_stop")
#pragma comment(linker, "/alternatename:_net_playing=_host_no_ahead")
#pragma comment(linker, "/alternatename:_host_ahead_running=_host_no_ahead")
#pragma comment(linker, "/alternatename:_host_ahead_command=_host_no_command")
#pragma comment(linker, "/alternatename:_host_ahead_run=_host_no_ahead")
#pragma comment(linker, "/alternatename:_host_ahead_stop=_host_no_stop")

static int run(const LinkCommand *c) {
    switch (c->type) {
        case LINK_BOOT: {
            if (!rom_map.data) return -1;
            group_end();
            const int result = host_boot((const uint8_t *) rom_map.data, host_link->rom_size, c);
            if (result == 0) host_link->status = LINK_RUNNING;
            return result;
        }
        case LINK_STEP: return host_step(c);
        case LINK_QUERY: return host_query(c);
        case LINK_RUN: return host_ahead_command(c);
        case LINK_NET: {
            net_host_open(host_link->net_status, &host_link->net_number, request_event);
            host_link->net_line[sizeof host_link->net_line - 1] = 0;
            const bool played = net_playing() != 0;
            const int result = net_host_command(host_link->net_line);
            if (played && !net_playing()) host_ahead_stop();   // the online game is over, nothing runs until the next LINK_RUN
            return result;
        }
        case LINK_MINIGAMES: {
            host_ahead_stop();
            group_end();
            int result;
            if (c->arg[0] < 2) {
                coop_start(nullptr);
                result = core_start_minigames();
            } else {                       // a console for each player: this process shows all of them and plays the first
                CoopSession all = {c->arg[2] ? COOP_VERSUS : COOP_MINIGAMES, c->arg[0], 0, c->arg[2] ? COOP_START_VERSUS : 0, (uint32_t) c->arg[1], 0, {}, {}};
                result = group_start(&all, -1);
                if (result) snprintf(host_link->message, sizeof host_link->message, "%s", group_error());
            }
            if (result == 0) host_link->status = LINK_RUNNING;
            return result;
        }
        case LINK_START: {
            group_end();
            host_ahead_stop();  // its saves belong to the game that ends here. The display sends LINK_RUN again
            const bool both = c->arg[1] == 2;  // Mario and Luigi play the campaign together on this PC
            int result = core_start(c->arg[0], both ? 0 : c->arg[1], c->arg[2]);
            if (result == 0) deluxe_reset(c->arg[3]);
            if (result == 0 && both) {
                CoopSession together = {COOP_CAMPAIGN, 2, 0, COOP_START_MAP, 1, 0, {}, {}};
                together.rules.deluxe = c->arg[3];
                result = coop_start(&together);
            }
            if (result == 0) host_link->status = LINK_RUNNING;
            return result;
        }
    }
    return -1;
}

// Arguments, all hexadecimal: memory, ROM memory, request event, answer event, size of the ROM memory, parent process
int main(int argc, char **argv) {
    const int console = group_main(argc, argv);  // one more console for the minigames, started by the first one
    if (console >= 0) return console;
    if (argc < 7) return 3;
    uint32_t a[6];
    for (int i = 0; i < 6; i++) a[i] = (uint32_t) strtoul(argv[i + 1], nullptr, 16);
    link_quiet_process();
    // Pointers that begin with 04 to 07 are taken for DS hardware (hw_ptr), so the ROM must not be placed there.
    link_reserve(0x027f0000, 0x02800000);
    link_reserve(0x04000000, 0x08000000);
    if (!link_map_open(&memory_map, a[0], sizeof(LinkMemory), true)) return 4;
    host_link = (LinkMemory *) memory_map.data;
    if (host_link->magic != LINK_MAGIC || host_link->version != LINK_VERSION || host_link->size != sizeof(LinkMemory)) return 5;
    if (!link_map_open(&rom_map, a[1], a[4], false)) return 4;
    group_rom((void *) (uintptr_t) a[1], a[4]);
    link_event_open(&request_event, a[2]);
    link_event_open(&answer_event, a[3]);
    void *parent = link_open_parent(a[5]);
    hw_panic_hook = on_panic;
    host_install_crash_reports();
    report = SetUnhandledExceptionFilter(on_crash);

    host_link->status = LINK_READY;
    uint32_t done = 0;
    for (;;) {
        if (host_ahead_running() && !host_ahead_run(done + 1, request_event, parent)) break;
        // The next step usually comes 16 ms later: a short look, then sleep.
        if (link_wait(&host_link->request, done + 1, &host_link->core_sleeps, request_event, parent, 50, 0) != LINK_WAIT_OK) break;
        host_link->time_seen = link_now();
        const LinkCommand c = host_link->command;
        if (c.type != LINK_QUIT) host_link->result = run(&c);
        host_link->time_answered = link_now();
        link_signal(&host_link->answer, ++done, &host_link->display_sleeps, answer_event);
        if (c.type == LINK_QUIT) break;
    }
    net_host_close();
    host_ahead_stop();
    group_end();
    hw_shutdown();
    return 0;
}
