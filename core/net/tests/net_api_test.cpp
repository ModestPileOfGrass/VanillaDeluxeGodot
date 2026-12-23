// Plays through the text commands of net_api.h, as the core process will. Start it twice:
//   net_api_test ROM host FILE        writes its invitation into FILE
//   net_api_test ROM join FILE        reads it there
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <string>
#include <vector>
#include "ahead.h"
#include "coop.h"
#include "platform.h"
#include "state.h"
#include "../net_ahead.h"
#include "../net_api.h"

static std::vector<uint8_t> sRom;
static bool sHost;

static int prepare(const char *settings) {
    printf("[%s] settings: %s\n", sHost ? "host" : "join", settings);
    if (hw_boot(sRom.data(), (uint32_t) sRom.size())) return 1;
    net::net_ahead_versus(true);
    CoopSession s = {COOP_VERSUS, 2, sHost ? 0 : 1, COOP_START_VERSUS, 1, 0, {}};
    return coop_start(&s);
}
static void run(const uint32_t pad[4], const int *, const int *) {
    CoopPad p[COOP_MAX_PLAYERS];
    for (int i = 0; i < COOP_MAX_PLAYERS; i++) p[i] = {(uint16_t) pad[i], -1, -1};
    coop_step(p);
}
static std::string value(const std::string &json, const std::string &name) {
    const size_t at = json.find("\"" + name + "\":");
    if (at == std::string::npos) return "";
    size_t b = at + name.size() + 3;
    if (json[b] != '"') return json.substr(b, json.find_first_of(",}", b) - b);
    b++;
    return json.substr(b, json.find('"', b) - b);
}

int main(int argc, char **argv) {
    if (argc < 4) return 1;
    setvbuf(stdout, nullptr, _IONBF, 0);
    host_install_crash_reports();
    hw_fixed_clock = 1;
    snd_muted = 1;
    hw_no_draw = 1;
    sHost = !strcmp(argv[2], "host");
    if (FILE *f = fopen(argv[1], "rb")) {
        sRom.resize(32 << 20);
        sRom.resize(fread(sRom.data(), 1, sRom.size(), f));
        fclose(f);
    }
    net_prepare = prepare;
    net_run = run;
    net_command("open");
    net_command(sHost ? "name Anna" : "name Ben");
    if (sHost) {
        net_command("settings {\"mode\":\"versus\"}");
        net_command("host-direct");
        const std::string text = value(net_status_json(), "invitation1");
        if (FILE *f = fopen(argv[3], "w")) fputs(text.c_str(), f), fclose(f);
    } else {
        char text[600] = "";
        for (int i = 0; i < 100 && !text[0]; i++) {
            Sleep(100);
            if (FILE *f = fopen(argv[3], "r")) {
                if (!fgets(text, sizeof text, f)) text[0] = 0;
                fclose(f);
            }
        }
        if (net_command((std::string("join-direct ") + text).c_str())) printf("[join] %s\n", net_status_json());
        net_command("ready 1");
    }
    const DWORD begin = GetTickCount();
    bool started = false;
    while (GetTickCount() - begin < 40000) {
        if (sHost && !started) started = net_command("start") == 0;
        net_input((GetTickCount() / 300 + sHost) % 2 ? PADB_A : 0, -1, -1);
        if (!net_playing() || !net_work()) net_wait(5);
        if (net_playing() && atoi(value(net_status_json(), "final").c_str()) >= 900) break;
    }
    printf("[%s] %s\n", sHost ? "host" : "join", net_status_json());
    Sleep(500);
    net_command("leave");
    net_command("close");
    TerminateProcess(GetCurrentProcess(), 0);
}
