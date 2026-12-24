// Tests of the link with the fake core: hand-over, results, speed, crash, hang, and that no core process is left over.
//   test_link.exe fake_core.exe            all tests
//   test_link.exe nsmb_core.exe ROM STEPS  speed with the real game
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <algorithm>
#include "../link_client.h"
#include "../link_os.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>

static int failures;
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s   [%s]\n", __LINE__, #x, link_error()); failures++; } } while (0)

static std::wstring program, log_file;
static std::vector<uint8_t> rom(0x8000);
static const LinkWish pictures = {LINK_PICTURES, 0, false};

static bool step(uint32_t pad = 0, int count = 1) {
    static uint32_t number;
    LinkInput in = {};
    in.time = link_now();
    in.number = ++number;
    in.pad[0] = pad;
    memset(in.pen, 0xff, sizeof in.pen);
    return link_step(&in, &pictures, count);
}

// Core processes that this process, or the given one, has started
static int cores_of(DWORD parent) {
    const size_t cut = program.find_last_of(L"\\/");
    const std::wstring name = program.substr(cut == std::wstring::npos ? 0 : cut + 1);
    int n = 0;
    HANDLE h = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32W e = {};
    e.dwSize = sizeof e;
    for (BOOL ok = Process32FirstW(h, &e); ok; ok = Process32NextW(h, &e))
        n += e.th32ParentProcessID == parent && _wcsicmp(e.szExeFile, name.c_str()) == 0;
    CloseHandle(h);
    return n;
}

static bool start(uint8_t special = 0, const uint8_t *save = nullptr) {
    rom[0x100] = special;
    return link_start(program.c_str(), log_file.c_str(), rom.data(), rom.size(), save, save ? LINK_SAVE : 0, false);
}

static void speed(int steps, bool print_step) {
    std::vector<double> extra, work;
    const double us = 1e6 / (double) link_clock_rate();
    for (int pause = 0; pause < 2; pause++) {
        extra.clear(), work.clear();
        for (int i = 0; i < (pause ? steps / 8 : steps); i++) {
            // As in the game: 16 ms later the core sleeps and has to be woken up.
            if (pause) Sleep(15);
            const int64_t t = link_now();
            const bool ok = step();
            CHECK(ok);
            if (!ok) return;
            const LinkMemory *m = link_memory();
            const double all = (double) (link_now() - t) * us, w = (double) (m->time_answered - m->time_seen) * us;
            extra.push_back(all - w), work.push_back(w);
        }
        std::sort(extra.begin(), extra.end()), std::sort(work.begin(), work.end());
        const size_t n = extra.size();
        printf("%s: hand-over median %.1f us, 95%% %.1f, 99%% %.1f, worst %.1f (%zu steps)", pause ? "one step every 16 ms" : "steps without a pause",
               extra[n / 2], extra[n * 95 / 100], extra[n * 99 / 100], extra[n - 1], n);
        if (print_step) printf("; game step median %.2f ms, 99%% %.2f", work[n / 2] / 1000, work[n * 99 / 100] / 1000);
        printf("\n");
        if (!print_step && !pause) CHECK(extra[n / 2] < 100);  // with pauses it depends on how busy the PC is
    }
}

int wmain(int argc, wchar_t **argv) {
    if (argc < 2) return 1;
    link_quiet_process();
    program = argv[1];
    wchar_t temp[300];
    GetTempPathW(300, temp);
    log_file = std::wstring(temp) + L"nsmb_link_test_" + std::to_wstring(GetCurrentProcessId()) + L".log";

    if (argc > 3) {  // the real game
        FILE *f = _wfopen(argv[2], L"rb");
        if (!f) return 1;
        fseek(f, 0, SEEK_END);
        rom.resize((size_t) ftell(f));
        fseek(f, 0, SEEK_SET);
        if (fread(rom.data(), 1, rom.size(), f) != rom.size()) return 1;
        fclose(f);
        const int64_t t = link_now();
        CHECK(link_start(program.c_str(), log_file.c_str(), rom.data(), rom.size(), nullptr, 0, false));
        printf("start of the process and the game: %.0f ms\n", (double) (link_now() - t) * 1000 / (double) link_clock_rate());
        speed(_wtoi(argv[3]), true);
        if (link_frame()) printf("%s\n", link_frame()->state);
        link_stop();
        DeleteFileW(log_file.c_str());
        return failures != 0;
    }

    if (argc == 3) {  // child of the test below: starts a core and dies without cleaning up
        CHECK(start() && step());
        TerminateProcess(GetCurrentProcess(), 9);
    }

    CHECK(start());
    CHECK(step(0x10));
    const LinkFrame *f = link_frame();
    CHECK(f && f->number == 1 && f->have == LINK_PICTURES && strstr(f->state, "\"x\":121"));
    CHECK(f && f->picture[0][100][125] == 0xffffffff);
    CHECK(f && f->time_input <= f->time_begin && f->time_begin <= f->time_end && f->time_end <= link_now());
    CHECK(step(0x10, 5) && link_frame()->number == 6 && strstr(link_frame()->state, "\"x\":126"));
    static int16_t sound[LINK_AUDIO][2];
    CHECK(link_take_audio(sound, -1) == 6 * 547 && link_take_audio(sound, -1) == 0);
    speed(4000, false);

    // Save data goes in at the start and comes back
    uint8_t save[LINK_SAVE] = {};
    save[77] = 5;
    CHECK(start(0, save) && step() && link_frame()->number == 1 && link_frame()->save[77] == 5);
    CHECK(cores_of(GetCurrentProcessId()) == 1);  // the first one is gone

    // Crash, error report, hang: a message, no freeze, and a new start works
    CHECK(start(1) && step(0, 29) && !step() && !link_running() && strstr(link_error(), "crash c0000005"));
    CHECK(link_frame() && link_frame()->number == 29);  // the last good step can still be read
    CHECK(start(2) && !step(0, 40) && strstr(link_error(), "test message"));
    CHECK(start(3) && !step(0, 40) && strstr(link_error(), "does not answer"));
    CHECK(start() && step());
    link_stop();
    CHECK(cores_of(GetCurrentProcessId()) == 0);
    CHECK(!link_start(L"C:\\does_not_exist.exe", log_file.c_str(), rom.data(), rom.size(), nullptr, 0, false) && link_error()[0]);

    // This program is ended by force: its core must end, too
    wchar_t self[1000], line[2400];
    GetModuleFileNameW(nullptr, self, 1000);
    swprintf(line, 2400, L"\"%ls\" \"%ls\" child", self, program.c_str());
    STARTUPINFOW si = {};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi = {};
    CHECK(CreateProcessW(self, line, nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi));
    WaitForSingleObject(pi.hProcess, 20000);
    DWORD code = 0;
    GetExitCodeProcess(pi.hProcess, &code);
    CHECK(code == 9);
    for (int i = 0; i < 40 && cores_of(pi.dwProcessId); i++) Sleep(50);
    CHECK(cores_of(pi.dwProcessId) == 0);
    CloseHandle(pi.hProcess), CloseHandle(pi.hThread);

    DeleteFileW(log_file.c_str());
    printf("link tests: %s\n", failures ? "FAILED" : "all passed");
    return failures != 0;
}
