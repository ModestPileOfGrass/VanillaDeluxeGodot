// See net_api.h
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include "ahead.h"
#include "platform.h"
#include "state.h"
#include "hub.h"
#include "net_ahead.h"
#include "net_api.h"
#include "room.h"

using namespace net;

extern "C" {
int (*net_prepare)(const char *settings);
void (*net_run)(const uint32_t pad[4], int touch_x, int touch_y);
}

namespace {

struct CoreGame : Game {      // the scheduler of ahead.h runs the game; the session needs only the first checksum
    void save(Step) override {}
    bool load(Step) override { return false; }
    void forget_before(Step) override {}
    void run(Step, const Input *, bool) override {}
    uint32_t checksum() override { return net_ahead_checksum(); }
};

std::recursive_mutex sLock;             // hub, room and the pointers. The session has its own lock
Hub sHub;
Room sRoom(sHub);
Seats sSeats(sHub, sRoom);
CoreGame sGame;
std::unique_ptr<Session> sSession;
std::unique_ptr<NetAhead> sAhead;
Config sConfig;
Address sMeet;
bool sHasMeet, sOwnRoom;
std::string sSettings, sError, sCode, sStatus, sBuildText;
std::vector<std::string> sLog;
HANDLE sThread, sWake;
std::atomic<bool> sStop, sPlaying;

bool prepare(void *, const Setup &s) {
    ahead_stop();
    if (state_is_open()) state_close();
    const std::string text((const char *) s.game.data(), s.game.size());
    if (net_prepare) return net_prepare(text.c_str()) == 0;
    return true;
}
void run(const Input in[MAX_PLAYERS]) {
    uint32_t pad[4];
    for (int p = 0; p < 4; p++) pad[p] = in[p].pad;
    const int x = in[0].touch ? in[0].x : -1, y = in[0].touch ? in[0].y : -1;
    if (net_run) net_run(pad, x, y);
    else hw_step(pad[0], x, y);
}

void begin(int players) {
    sConfig.players = players;
    sConfig.outside = true;
    sConfig.setup.game.assign(sSettings.begin(), sSettings.end());
    sAhead.reset();
    sSession = std::make_unique<Session>(sGame, sOwnRoom ? (Transport &) sSeats : sHub, sConfig);
    sSession->prepare = prepare;
    GameHooks h;
    h.run = run;
    sAhead = std::make_unique<NetAhead>(*sSession, h);
    sPlaying = true;
}

DWORD WINAPI pump_thread(void *) {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);   // short work, but it must be on time
    HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, 2 /* high resolution */, TIMER_ALL_ACCESS);
    if (!timer) timer = CreateWaitableTimerW(nullptr, FALSE, nullptr);
    while (!sStop) {
        LARGE_INTEGER t;
        t.QuadPart = -10000;    // one millisecond
        SetWaitableTimer(timer, &t, 0, nullptr, nullptr, FALSE);
        WaitForSingleObject(timer, 20);
        std::lock_guard<std::recursive_mutex> hold(sLock);
        const Micros now = now_us();
        if (sSession) sSession->pump(now);
        else sHub.tick(now);
        if (sOwnRoom) {
            sRoom.tick(now);
            if (sRoom.started() && !sSession) {
                sSettings = sRoom.settings;
                sConfig.local = sRoom.seat();
                begin(sRoom.players());
            }
        }
        SetEvent(sWake);
    }
    CloseHandle(timer);
    return 0;
}

void add_text(std::string &o, const std::string &s) {
    o += '"';
    for (const char c : s) {
        if (c == '"' || c == '\\') o += '\\', o += c;
        else if ((uint8_t) c < 32) o += ' ';
        else o += c;
    }
    o += '"';
}
void add(std::string &o, const char *format, ...) {
    char t[400];
    va_list v;
    va_start(v, format);
    vsnprintf(t, sizeof t, format, v);
    va_end(v);
    o += t;
}

void stop_game() {
    sPlaying = false;
    // The game thread may be inside net_work(): it holds a reference by the lock below
    sAhead.reset();
    sSession.reset();
}

int fail(const char *why) { sError = why; return 1; }
bool address(const char *text, Address *a) {
    if (Address::parse(text, a)) return true;
    const char *colon = strrchr(text, ':');
    if (!colon) return false;
    return Address::find(std::string(text, (size_t) (colon - text)).c_str(), (uint16_t) atoi(colon + 1), false, a);
}
}  // namespace

extern "C" {

int net_command(const char *line) {
    std::string all(line), word = all.substr(0, all.find(' ')), rest = all.size() > word.size() ? all.substr(word.size() + 1) : "";
    // Name lookups may take seconds: before the lock
    Address found;
    if (word == "meet" || word == "stun") {
        if (!address(rest.c_str(), &found)) {
            std::lock_guard<std::recursive_mutex> hold(sLock);
            return fail("The server's address could not be found. Is this PC online?");
        }
    }
    std::lock_guard<std::recursive_mutex> hold(sLock);
    if (word != "peer") sError.clear();
    if (word == "open") {
        if (sThread) return 0;
        if (!sHub.open((uint16_t) atoi(rest.c_str())) && !sHub.open(0)) return fail("This PC does not allow a network connection.");
        if (!sWake) sWake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        sStop = false;
        sConfig.build = state_build_id();
        sThread = CreateThread(nullptr, 0, pump_thread, nullptr, 0, nullptr);
        return 0;
    }
    if (word == "name") sConfig.name = sRoom.name = rest.substr(0, 32);
    else if (word == "build") sBuildText = rest;
    else if (word == "rom") {
        for (size_t i = 0; i < 20 && i * 2 + 1 < rest.size(); i++) sConfig.rom[i] = (uint8_t) strtoul(rest.substr(i * 2, 2).c_str(), nullptr, 16);
    } else if (word == "delay") sConfig.setup.delay = atoi(rest.c_str()) > 3 ? 3 : atoi(rest.c_str());
    else if (word == "relay-only") sHub.relay_only(rest == "1");
    else if (word == "stun") sHub.ask_outside(found);
    else if (word == "meet") sMeet = found, sHasMeet = true;
    else if (!sThread) return fail("Not connected yet.");
    else if (word == "close") {
        sStop = true;
        HANDLE t = sThread;
        sThread = nullptr;
        stop_game();
        sLock.unlock();
        WaitForSingleObject(t, 1000);
        sLock.lock();
        CloseHandle(t);
        sHub.close();
        sOwnRoom = false;
    } else if (word == "leave") {
        const Micros now = now_us();
        if (sSession) sSession->leave("The player left the game.", now);
        if (sOwnRoom) sRoom.leave(now);
        stop_game();
        sOwnRoom = false;
        sCode.clear();
    } else if (sSession) return fail("A game is already running.");
    else if (word == "host-code" || word == "join-code") {
        if (!sHasMeet) return fail("No meeting server is set. Use an invitation instead.");
        sRoom.build = sConfig.build;
        memcpy(&sRoom.rom, sConfig.rom, 4);
        char code[16] = "";
        if (word == "host-code" ? !sRoom.host_code(sMeet, code) : !sRoom.join_code(sMeet, rest.c_str())) return fail(sRoom.error.c_str());
        sCode = code;
        sOwnRoom = true;
        sRoom.settings = sSettings;
    } else if (word == "host-direct" || word == "join-direct") {
        sRoom.build = sConfig.build;
        memcpy(&sRoom.rom, sConfig.rom, 4);
        if (word == "host-direct") sRoom.host_direct();
        else if (!sRoom.join_invitation(rest.c_str())) return fail(sRoom.error.c_str());
        sOwnRoom = true;
        sRoom.settings = sSettings;
    } else if (word == "answer") {
        if (!sOwnRoom || !sRoom.take_answer(rest.c_str())) return fail(sOwnRoom ? sRoom.error.c_str() : "There is no room.");
    } else if (word == "ready") sRoom.ready = rest == "1";
    else if (word == "settings") sSettings = rest, sRoom.settings = rest;
    else if (word == "start") {
        if (!sOwnRoom) return fail("There is no room.");
        sRoom.start();
        if (!sRoom.started()) return fail(sRoom.error.c_str());
    } else if (word == "room") {
        uint8_t key[32];
        const int place = rest.size() > 65 ? atoi(rest.c_str() + 65) : -1;
        for (size_t i = 0; i < 32 && rest.size() >= 64; i++) key[i] = (uint8_t) strtoul(rest.substr(i * 2, 2).c_str(), nullptr, 16);
        if (place < 0 || place >= MAX_PLAYERS) return fail("The room data is not complete.");
        sOwnRoom = false;
        sConfig.local = place;
        sHub.room(key, place);
    } else if (word == "peer") {
        const int place = atoi(rest.c_str());
        if (place < 0 || place >= MAX_PLAYERS) return fail("The room data is not complete.");
        sHub.add_player(place);
        for (size_t at = rest.find(' '); at != std::string::npos; at = rest.find(' ', at + 1)) {
            Address a;
            if (Address::parse(rest.substr(at + 1, rest.find(' ', at + 1) - at - 1).c_str(), &a)) sHub.add_address(place, a);
        }
    } else if (word == "begin") {
        const int players = atoi(rest.c_str());
        if (players < 2 || players > MAX_PLAYERS || sConfig.local >= players) return fail("The number of players is not possible.");
        begin(players);
    } else return 2;
    return 0;
}

const char *net_status_json(void) {
    std::lock_guard<std::recursive_mutex> hold(sLock);
    std::string o = "{";
    add(o, "\"build\":\"%08x\",\"open\":%s,\"port\":%d,\"error\":", state_build_id(), sThread ? "true" : "false", sHub.port());
    add_text(o, !sError.empty() ? sError : sOwnRoom ? sRoom.error : "");
    o += ",\"addresses\":[";
    bool first = true;
    for (auto &a : sThread ? sRoom.own() : std::vector<Address>()) {
        if (!first) o += ",";
        first = false;
        add_text(o, a.text());
    }
    o += "],\"code\":";
    add_text(o, sCode);
    if (sOwnRoom) {
        if (sRoom.place() == 0 && sCode.empty())
            for (int p = 1; p < MAX_PLAYERS; p++) add(o, ",\"invitation%d\":", p), add_text(o, sRoom.invitation(p));
        if (sRoom.place() > 0 && sCode.empty()) o += ",\"answer\":", add_text(o, sRoom.answer());
        add(o, ",\"room\":{\"place\":%d,\"started\":%s,\"settings\":", sRoom.place(), sRoom.started() ? "true" : "false");
        add_text(o, sRoom.settings);
        o += ",\"members\":[";
        for (int p = 0; p < MAX_PLAYERS; p++) {
            const RoomMember &m = sRoom.member(p);
            const bool own = p == sRoom.place();
            add(o, "%s{\"place\":%d,\"here\":%s,\"ready\":%s,\"way\":", p ? "," : "", p, own || m.here ? "true" : "false",
                (own ? sRoom.ready : m.ready) ? "true" : "false");
            add_text(o, sHub.relayed(p) ? "relay" : sHub.up(p) ? "direct" : "");
            o += ",\"name\":";
            add_text(o, own ? sRoom.name : m.name);
            o += "}";
        }
        o += "]}";
    }
    if (sSession) {
        const Status s = sSession->status();
        static const char *states[] = {"meeting", "checking", "preparing", "countdown", "playing", "ended"};
        add(o, ",\"game\":{\"state\":\"%s\",\"message\":", states[(int) s.state]);
        add_text(o, s.message);
        AheadStats a;
        ahead_get_stats(&a);
        add(o, ",\"waiting_for\":%d,\"delay\":%d,\"back\":%d,\"step\":%d,\"final\":%d,\"differences\":%d,\"repairs\":%d,\"stalls\":%d,\"corrections\":%u,\"players\":[",
            s.waiting_for, s.delay, s.back, s.step, s.solid, s.differences, s.repairs, s.stalls, a.corrections);
        for (int p = 0; p < sConfig.players; p++) {
            const PeerStatus &q = s.peer[p];
            add(o, "%s{\"place\":%d,\"up\":%s,\"gone\":%s,\"ping\":%.1f,\"loss\":%.3f,\"ahead\":%.2f,\"relay\":%s,\"name\":", p ? "," : "", p,
                q.up ? "true" : "false", q.gone ? "true" : "false", q.ping_ms, q.loss, q.ahead, sHub.relayed(sOwnRoom ? sRoom.place_of(p) : p) ? "true" : "false");
            add_text(o, q.name);
            o += "}";
        }
        o += "]}";
    }
    o += "}";
    sStatus = o;
    return sStatus.c_str();
}

int net_playing(void) { return sPlaying; }

int net_work(void) {
    // Only this thread uses the session's game side; the lock is not held while the game runs, but "leave" waits for it:
    // commands come from the same thread in the core process (core/ext/host/core_host.cpp).
    if (!sPlaying || !sAhead) return 0;
    const int did = sAhead->work(now_us());
    for (auto &l : sSession->take_log()) hw_log("net: %s", l.c_str());
    return did;
}

void net_input(uint32_t pad, int touch_x, int touch_y) {
    std::lock_guard<std::recursive_mutex> hold(sLock);
    if (!sSession) return;
    Input in;
    in.pad = (uint16_t) (pad & 0xfff);
    if (touch_x >= 0) in.touch = 1, in.x = (uint8_t) (touch_x > 255 ? 255 : touch_x), in.y = (uint8_t) (touch_y > 191 ? 191 : touch_y < 0 ? 0 : touch_y);
    sSession->input(in, now_us());
    if (sWake) SetEvent(sWake);
}

void net_wait(int ms) {
    if (sWake) WaitForSingleObject(sWake, (DWORD) ms);
    else Sleep((DWORD) ms);
}

}  // extern "C"
