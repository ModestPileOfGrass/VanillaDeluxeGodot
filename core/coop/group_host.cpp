// See group.h. Built like a normal program: nothing here belongs to the saved state of the game.
#ifdef _WIN32  // other targets: see group_host_wasm.cpp
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <intrin.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "group.h"
#include "platform.h"
#include "state.h"

namespace {

enum { SEATS = COOP_MAX_PLAYERS, OPS = 256, EXCHANGES = 8, MAGIC = 0x31505247, PATIENCE = 30000 };
enum Kind : uint32_t { START = 100, RUN, QUIT };       // below 100: StateTold of state.h

struct Op { uint32_t kind, value; int32_t draw; CoopPad pad[SEATS]; };
struct Record { volatile uint32_t ticket; uint8_t bytes[64]; };
struct Seat {
    volatile uint32_t done;              // orders finished
    volatile uint32_t sleeps, failed;
    char message[200];
    uint64_t hash[OPS];
    Record record[4][EXCHANGES];         // [order % 4][how many exchanges before in this step]
    uint32_t picture[2][192][256];
};
struct Memory {
    uint32_t magic, size, rom_size;
    int32_t draws;                       // bit p = console p draws
    CoopSession session;
    volatile uint32_t posted;
    Op op[OPS];
    Seat seat[SEATS];
};

Memory *sMemory;
HANDLE sMap, sRomMap, sGivenRom;
uint32_t sGivenRomSize;
HANDLE sWake[SEATS], sProcess[SEATS], sParent;
int sOwn, sPlayers;
bool sLeads, sFollows;
uint32_t sOrder;                         // the one this console works on, or did last
uint32_t sExchange;
uint32_t sLastRun;
char sError[200];

[[noreturn]] void give_up(const char *why) {
    if (sFollows) {
        snprintf(sMemory->seat[sOwn].message, sizeof sMemory->seat[sOwn].message, "%s", why);
        sMemory->seat[sOwn].failed = 1;
        ExitProcess(4);
    }
    hw_panic("minigames: %s", why);
    ExitProcess(4);
}

// Another console stopped: nobody can go on without it.
void look_at_others() {
    for (int i = 0; i < sPlayers; i++) {
        if (i == sOwn) continue;
        if (sMemory->seat[i].failed) {
            char text[260];
            snprintf(text, sizeof text, "console %d stopped: %s", i + 1, sMemory->seat[i].message);
            give_up(text);
        }
        if (sLeads && sProcess[i] && WaitForSingleObject(sProcess[i], 0) == WAIT_OBJECT_0) give_up("another console ended");
    }
    if (sFollows && WaitForSingleObject(sParent, 0) == WAIT_OBJECT_0) ExitProcess(0);
}

// Waits a short time by looking, then gives the processor to others between the looks.
template <class F> void wait_until(F ready) {
    for (int i = 0; i < 2000; i++) {
        if (ready()) return;
        _mm_pause();
    }
    const DWORD start = GetTickCount();
    for (uint32_t n = 1; !ready(); n++) {
        if (n < 200) SwitchToThread();
        else Sleep(n < 2000 ? 0 : 1);
        if (n % 256 == 0) {
            look_at_others();
            if (GetTickCount() - start > PATIENCE) give_up("another console does not answer");
        }
    }
}

bool reached(volatile uint32_t &number, uint32_t value) { return (int32_t) (number - value) >= 0; }

uint32_t post(uint32_t kind, uint32_t value, const CoopPad *pads) {
    const uint32_t n = sMemory->posted + 1;
    for (int i = 0; i < sPlayers; i++)   // there is room: nobody is a whole ring behind
        if (i != sOwn) wait_until([&] { return reached(sMemory->seat[i].done, n - OPS + 8); });
    Op &o = sMemory->op[n % OPS];
    o.kind = kind;
    o.value = value;
    o.draw = hw_no_draw ? 0 : sMemory->draws;
    if (pads) memcpy(o.pad, pads, sizeof o.pad);
    MemoryBarrier();
    InterlockedExchange((volatile LONG *) &sMemory->posted, (LONG) n);
    for (int i = 0; i < sPlayers; i++)
        if (i != sOwn && InterlockedCompareExchange((volatile LONG *) &sMemory->seat[i].sleeps, 0, 0)) SetEvent(sWake[i]);
    return n;
}

void told(int what, uint32_t value) { post((uint32_t) what, value, nullptr); }

void wait_for_all(uint32_t order) {
    for (int i = 0; i < sPlayers; i++)
        if (i != sOwn) wait_until([&] { return reached(sMemory->seat[i].done, order); });
}

// The same start on every console: only the seat differs.
int start_own(const uint8_t *rom, uint32_t rom_size) {
    static uint8_t blank[0x2000];
    memset(blank, 0xff, sizeof blank);
    if (state_is_open()) state_close();
    hw_shutdown();
    hw_fixed_clock = 1;
    if (hw_save_set(blank, sizeof blank)) return 1;
    if (hw_boot(rom, rom_size)) return 2;
    CoopSession s = sMemory->session;
    if (s.mode == COOP_MINIGAMES && core_start_minigames()) return 3;
    s.view = sOwn;
    return coop_start(&s) ? 4 : 0;
}

bool make_map(HANDLE *map, void **data, uint32_t size, DWORD access) {
    static SECURITY_ATTRIBUTES shared = {sizeof shared, nullptr, TRUE};
    *map = CreateFileMappingW(INVALID_HANDLE_VALUE, &shared, PAGE_READWRITE, 0, size, nullptr);
    if (!*map) return false;
    *data = MapViewOfFile(*map, access, 0, 0, size);
    return *data != nullptr;
}

bool start_follower(int seat) {
    static SECURITY_ATTRIBUTES shared = {sizeof shared, nullptr, TRUE};
    sWake[seat] = CreateEventW(&shared, FALSE, FALSE, nullptr);
    HANDLE self = nullptr;
    DuplicateHandle(GetCurrentProcess(), GetCurrentProcess(), GetCurrentProcess(), &self, SYNCHRONIZE, TRUE, 0);
    HANDLE log = GetStdHandle(STD_ERROR_HANDLE);
    HANDLE rom = sGivenRom ? sGivenRom : sRomMap;
    HANDLE pass[5] = {sMap, rom, sWake[seat], self, log};
    DWORD flags;
    const bool logs = log && log != INVALID_HANDLE_VALUE && GetHandleInformation(log, &flags) && GetFileType(log) != FILE_TYPE_CHAR;
    if (logs) SetHandleInformation(log, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
    wchar_t program[MAX_PATH * 2], line[MAX_PATH * 2 + 120];
    GetModuleFileNameW(nullptr, program, MAX_PATH * 2);
    swprintf(line, sizeof line / sizeof *line, L"\"%ls\" --console %x %x %x %x %x", program, (unsigned) (uintptr_t) sMap, (unsigned) (uintptr_t) rom,
             (unsigned) (uintptr_t) sWake[seat], (unsigned) (uintptr_t) self, (unsigned) seat);
    SIZE_T size = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
    STARTUPINFOEXW si = {};
    si.StartupInfo.cb = sizeof si;
    if (logs) {
        si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
        si.StartupInfo.hStdOutput = si.StartupInfo.hStdError = log;
    }
    si.lpAttributeList = (LPPROC_THREAD_ATTRIBUTE_LIST) malloc(size);
    PROCESS_INFORMATION pi = {};
    bool ok = si.lpAttributeList && InitializeProcThreadAttributeList(si.lpAttributeList, 1, 0, &size);
    if (ok) {
        // Only these handles go to it. It is in the same job as this process, so it ends with the display.
        ok = UpdateProcThreadAttribute(si.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, pass, sizeof(HANDLE) * (logs ? 5 : 4), nullptr, nullptr) &&
             CreateProcessW(program, line, nullptr, nullptr, TRUE, CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT, nullptr, nullptr, &si.StartupInfo, &pi);
        DeleteProcThreadAttributeList(si.lpAttributeList);
    }
    free(si.lpAttributeList);
    if (self) CloseHandle(self);
    if (!ok) {
        snprintf(sError, sizeof sError, "The game program for player %d could not be started (Windows error %lu).", seat + 1, GetLastError());
        return false;
    }
    CloseHandle(pi.hThread);
    sProcess[seat] = pi.hProcess;
    return true;
}

LPTOP_LEVEL_EXCEPTION_FILTER sReport;
LONG CALLBACK on_crash(EXCEPTION_POINTERS *e) {
    char text[160];
    snprintf(text, sizeof text, "crash %08lx at %p, picture %u", e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress, hw_frame);
    snprintf(sMemory->seat[sOwn].message, sizeof sMemory->seat[sOwn].message, "%s", text);
    sMemory->seat[sOwn].failed = 1;
    return sReport ? sReport(e) : EXCEPTION_EXECUTE_HANDLER;
}
void on_panic(const char *text) {
    snprintf(sMemory->seat[sOwn].message, sizeof sMemory->seat[sOwn].message, "%s", text);
    sMemory->seat[sOwn].failed = 1;
}

}  // namespace

extern "C" {

const char *group_error(void) { return sError; }
int group_leads(void) { return sLeads; }
int group_running(void) { return sMemory != nullptr; }
void group_rom(void *handle, uint32_t size) { sGivenRom = handle, sGivenRomSize = size; }

int group_start(const CoopSession *session, int pictures) {
    if ((session->mode != COOP_MINIGAMES && session->mode != COOP_VERSUS) || session->players < 2 || session->players > SEATS || session->view < 0 || session->view >= session->players) return 1;
    if (!hw_rom) return 2;
    if (sLeads && (sPlayers != session->players || sOwn != session->view)) group_end();
    if (!sLeads) {
        sError[0] = 0;
        void *data;
        if (!make_map(&sMap, &data, sizeof(Memory), FILE_MAP_WRITE)) return 3;
        sMemory = (Memory *) data;
        sMemory->magic = MAGIC;
        sMemory->size = sizeof(Memory);
        sMemory->rom_size = hw_rom_size;
        if (!sGivenRom || sGivenRomSize < hw_rom_size) {
            sGivenRom = nullptr;
            void *copy;
            if (!make_map(&sRomMap, &copy, hw_rom_size, FILE_MAP_WRITE)) return 3;
            memcpy(copy, hw_rom, hw_rom_size);
            UnmapViewOfFile(copy);
        }
        sPlayers = session->players;
        sOwn = session->view;
        sLeads = true;
        sOrder = sLastRun = 0;
        for (int i = 0; i < sPlayers; i++)
            if (i != sOwn && !start_follower(i)) {
                group_end();
                return 4;
            }
    }
    state_told = nullptr;
    wait_for_all(sMemory->posted);
    sMemory->session = *session;
    sMemory->draws = pictures;
    sLastRun = 0;
    const uint32_t n = post(START, 0, nullptr);
    const int error = start_own(hw_rom, hw_rom_size);
    sMemory->seat[sOwn].done = n;
    if (error) {
        snprintf(sError, sizeof sError, "The minigames could not be started (%d).", error);
        group_end();
        return 5;
    }
    state_told = told;
    return 0;
}

void group_end(void) {
    if (!sLeads) return;
    state_told = nullptr;
    HANDLE list[SEATS];
    DWORD n = 0;
    for (int i = 0; i < sPlayers; i++)
        if (sProcess[i]) list[n++] = sProcess[i];
    // Written directly: a follower that hangs must not keep us here
    const uint32_t next = sMemory->posted + 1;
    sMemory->op[next % OPS].kind = QUIT;
    MemoryBarrier();
    sMemory->posted = next;
    for (int i = 0; i < sPlayers; i++)
        if (sWake[i]) SetEvent(sWake[i]);
    if (n && WaitForMultipleObjects(n, list, TRUE, 1500) == WAIT_TIMEOUT)
        for (DWORD i = 0; i < n; i++) TerminateProcess(list[i], 1);
    for (int i = 0; i < SEATS; i++) {
        if (sProcess[i]) CloseHandle(sProcess[i]);
        if (sWake[i]) CloseHandle(sWake[i]);
        sProcess[i] = sWake[i] = nullptr;
    }
    sLeads = false;
    UnmapViewOfFile(sMemory);
    CloseHandle(sMap);
    if (sRomMap) CloseHandle(sRomMap);
    sMap = sRomMap = nullptr;
    sMemory = nullptr;
}

const uint32_t *group_picture(int player) {
    if (!sLeads || player < 0 || player >= sPlayers || player == sOwn || !sLastRun) return nullptr;
    wait_until([&] { return reached(sMemory->seat[player].done, sLastRun); });
    return sMemory->seat[player].picture[0][0];
}

void group_before_step(const CoopPad *pads) {
    sExchange = 0;
    if (sLeads) sLastRun = sOrder = post(RUN, 0, pads);
}

void group_after_step(void) {
    if (!sMemory) return;
    Seat &own = sMemory->seat[sOwn];
    own.hash[sOrder % OPS] = coop_console_hash();
    if (sLeads) {
        MemoryBarrier();
        own.done = sOrder;               // a follower says so when its picture is there, too
    }
}

int group_exchange(const void *own, uint32_t size, uint8_t (*all)[64]) {
    if (!sMemory || sExchange >= EXCHANGES || size > 64) return 0;
    const uint32_t ticket = sOrder * EXCHANGES + sExchange, place = sOrder % 4, at = sExchange++;
    Record &mine = sMemory->seat[sOwn].record[place][at];
    memcpy(mine.bytes, own, size);
    MemoryBarrier();
    mine.ticket = ticket;
    int there = 1;
    for (int i = 0; i < sPlayers; i++) {
        Seat &s = sMemory->seat[i];
        Record &r = s.record[place][at];
        if (i != sOwn) wait_until([&] { return r.ticket == ticket || reached(s.done, sOrder); });
        MemoryBarrier();
        if (r.ticket != ticket) there = 0;
        else memcpy(all[i], r.bytes, 64);
    }
    return there;
}

uint64_t group_seat_hash(int player) {
    if (!sMemory || !sLastRun || player < 0 || player >= sPlayers) return 0;
    wait_for_all(sLastRun);
    return sMemory->seat[player].hash[sLastRun % OPS];
}

uint64_t group_hash(void) {
    if (!sMemory || !sLastRun) return 0;
    wait_for_all(sLastRun);
    uint64_t h = 0x6a09e667f3bcc909ull;
    for (int i = 0; i < sPlayers; i++) {
        h = (h ^ sMemory->seat[i].hash[sLastRun % OPS]) * 0x9e3779b97f4a7c15ull;
        h ^= h >> 29;
    }
    return h;
}

int group_main(int argc, char **argv) {
    if (argc != 7 || strcmp(argv[1], "--console")) return -1;
    uintptr_t a[5];
    for (int i = 0; i < 5; i++) a[i] = strtoul(argv[i + 2], nullptr, 16);
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    host_reserve_hardware_range();
    sMemory = (Memory *) MapViewOfFile((HANDLE) a[0], FILE_MAP_WRITE, 0, 0, sizeof(Memory));
    if (!sMemory || sMemory->magic != MAGIC || sMemory->size != sizeof(Memory)) return 5;
    const uint8_t *rom = (const uint8_t *) MapViewOfFile((HANDLE) a[1], FILE_MAP_READ, 0, 0, sMemory->rom_size);
    if (!rom) return 5;
    HANDLE wake = (HANDLE) a[2];
    sParent = (HANDLE) a[3];
    sOwn = (int) a[4];
    sFollows = true;
    hw_panic_hook = on_panic;
    host_install_crash_reports();
    sReport = SetUnhandledExceptionFilter(on_crash);
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
    snd_muted = 1;
    Seat &own = sMemory->seat[sOwn];
    for (uint32_t n = own.done + 1;; n++) {
        // The next order usually comes within a step's time: a short look, then sleep.
        for (int i = 0; i < 4000 && !reached(sMemory->posted, n); i++) _mm_pause();
        if (!reached(sMemory->posted, n)) {
            InterlockedExchange((volatile LONG *) &own.sleeps, 1);
            while (!reached(sMemory->posted, n)) {
                HANDLE list[2] = {wake, sParent};
                if (WaitForMultipleObjects(2, list, FALSE, 1000) == WAIT_OBJECT_0 + 1) return 0;
            }
            InterlockedExchange((volatile LONG *) &own.sleeps, 0);
        }
        MemoryBarrier();
        const Op &o = sMemory->op[n % OPS];
        sOrder = n;
        switch (o.kind) {
            case START: {
                sPlayers = sMemory->session.players;
                const int error = start_own(rom, sMemory->rom_size);
                snd_muted = 1;
                if (error) give_up("could not be started");
                break;
            }
            case RUN:
                hw_no_draw = !(o.draw >> sOwn & 1);
                snd_muted = 1;
                coop_step(o.pad);
                if (snd_ready() > 0) {
                    static int16_t rest[1024 * 2];
                    for (int left = snd_ready(); left > 0; left -= 1024) snd_mix(rest, left > 1024 ? 1024 : left);
                }
                if (o.draw >> sOwn & 1)
                    for (int s = 0; s < 2; s++) memcpy(own.picture[s], hw_screen[s == 0 ? !hw_top_is_main : hw_top_is_main != 0], sizeof own.picture[s]);
                break;
            case QUIT: return 0;
            case STATE_OPENED: state_open((int) o.value); break;
            case STATE_CLOSED: state_close(); break;
            case STATE_SAVED: state_save(); break;
            case STATE_LOADED: state_load(o.value); break;
            case STATE_DROPPED_BEFORE: state_drop_before(o.value); break;
            case STATE_DROPPED_AFTER: state_drop_after(o.value); break;
            case STATE_RESTARTED: state_restart(); break;
        }
        MemoryBarrier();
        own.done = n;
    }
}
}
#endif
