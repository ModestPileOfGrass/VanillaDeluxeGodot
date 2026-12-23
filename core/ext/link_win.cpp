#include "link_os.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <intrin.h>

int64_t link_now(void) {
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t.QuadPart;
}

int64_t link_clock_rate(void) {
    LARGE_INTEGER t;
    QueryPerformanceFrequency(&t);
    return t.QuadPart;
}

// ---------------------------------------------------------------- memory
static SECURITY_ATTRIBUTES inheritable = {sizeof inheritable, nullptr, TRUE};

bool link_map_create(LinkMap *m, size_t size) {
    const uint64_t size64 = size;
    m->handle = CreateFileMappingW(INVALID_HANDLE_VALUE, &inheritable, PAGE_READWRITE, (DWORD) (size64 >> 32), (DWORD) size64, nullptr);
    if (!m->handle) return false;
    m->data = MapViewOfFile(m->handle, FILE_MAP_WRITE, 0, 0, size);
    m->size = size;
    if (!m->data) link_map_close(m);
    return m->data != nullptr;
}

bool link_map_open(LinkMap *m, uint32_t handle, size_t size, bool writable) {
    m->handle = (HANDLE) (uintptr_t) handle;
    m->data = MapViewOfFile(m->handle, writable ? FILE_MAP_WRITE : FILE_MAP_READ, 0, 0, size);
    m->size = size;
    return m->data != nullptr;
}

void link_map_close(LinkMap *m) {
    if (m->data) UnmapViewOfFile(m->data);
    if (m->handle) CloseHandle(m->handle);
    *m = LinkMap();
}

// ---------------------------------------------------------------- hand-over
bool link_event_create(void **event) {
    *event = CreateEventW(&inheritable, FALSE, FALSE, nullptr);
    return *event != nullptr;
}
void link_event_open(void **event, uint32_t handle) { *event = (HANDLE) (uintptr_t) handle; }
void link_event_close(void **event) {
    if (*event) CloseHandle(*event);
    *event = nullptr;
}

// The sleeper writes `sleeps` and then looks at the counter once more; the other side writes the counter and then looks
// at `sleeps`. Both use full barriers, so at least one of them sees the other.
void link_signal(volatile uint32_t *counter, uint32_t value, volatile uint32_t *sleeps, void *event) {
    InterlockedExchange((volatile LONG *) counter, (LONG) value);
    if (InterlockedCompareExchange((volatile LONG *) sleeps, 0, 0)) SetEvent(event);
}

LinkWait link_wait(volatile uint32_t *counter, uint32_t value, volatile uint32_t *sleeps, void *event, void *other,
                   uint32_t spin_us, uint32_t timeout_ms) {
    if (*counter == value) return LINK_WAIT_OK;
    const int64_t rate = link_clock_rate(), start = link_now(), spin = start + rate * spin_us / 1000000;
    while (link_now() < spin) {
        for (int i = 0; i < 32; i++) {
            _mm_pause();
            if (*counter == value) return LINK_WAIT_OK;
        }
    }
    LinkWait result = LINK_WAIT_OK;
    InterlockedExchange((volatile LONG *) sleeps, 1);
    while (*counter != value) {
        HANDLE list[2] = {event, other};
        DWORD left = INFINITE;
        if (timeout_ms) {
            const int64_t gone = (link_now() - start) * 1000 / rate;
            if (gone >= timeout_ms) {
                result = LINK_WAIT_TIMEOUT;
                break;
            }
            left = (DWORD) (timeout_ms - gone);
        }
        const DWORD w = WaitForMultipleObjects(other ? 2 : 1, list, FALSE, left);
        if (w == WAIT_OBJECT_0 + 1 || w == WAIT_FAILED) {
            if (*counter != value) result = LINK_WAIT_ENDED;
            break;
        }
    }
    InterlockedExchange((volatile LONG *) sleeps, 0);
    return result;
}

// ---------------------------------------------------------------- process
bool link_process_start(LinkProcess *p, const wchar_t *program, const wchar_t *log_file, void *const *handles, int count,
                        uint32_t number, char *error, size_t error_size) {
    *p = LinkProcess();
    // The job ends the core with the last handle to it, even when this program crashes or is ended by force.
    p->job = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limit = {};
    limit.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE | JOB_OBJECT_LIMIT_DIE_ON_UNHANDLED_EXCEPTION;
    if (p->job) SetInformationJobObject(p->job, JobObjectExtendedLimitInformation, &limit, sizeof limit);

    p->log = CreateFileW(log_file, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &inheritable, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (p->log == INVALID_HANDLE_VALUE)
        p->log = CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &inheritable, OPEN_EXISTING, 0, nullptr);

    HANDLE self = nullptr;  // lets the core notice our end by itself, too
    DuplicateHandle(GetCurrentProcess(), GetCurrentProcess(), GetCurrentProcess(), &self, SYNCHRONIZE, TRUE, 0);

    HANDLE pass[16];
    int n = 0;
    for (int i = 0; i < count && n < 13; i++) pass[n++] = handles[i];
    wchar_t line[1400];
    int at = swprintf(line, 1400, L"\"%ls\"", program);
    for (int i = 0; i < n && at > 0; i++) at += swprintf(line + at, 1400 - (size_t) at, L" %x", (unsigned) (uintptr_t) pass[i]);
    if (at > 0) swprintf(line + at, 1400 - (size_t) at, L" %x %x", number, (unsigned) (uintptr_t) self);
    pass[n++] = self;
    pass[n++] = p->log;

    // Only these handles are inherited, not everything the engine has open.
    SIZE_T size = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
    STARTUPINFOEXW si = {};
    si.StartupInfo.cb = sizeof si;
    si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    si.StartupInfo.hStdOutput = si.StartupInfo.hStdError = p->log;
    si.lpAttributeList = (LPPROC_THREAD_ATTRIBUTE_LIST) malloc(size);
    PROCESS_INFORMATION pi = {};
    bool ok = si.lpAttributeList && InitializeProcThreadAttributeList(si.lpAttributeList, 1, 0, &size);
    if (ok) {
        ok = UpdateProcThreadAttribute(si.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, pass, sizeof(HANDLE) * (size_t) n, nullptr, nullptr) &&
             CreateProcessW(program, line, nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED | EXTENDED_STARTUPINFO_PRESENT,
                            nullptr, nullptr, &si.StartupInfo, &pi);
        if (!ok) snprintf(error, error_size, "The game program could not be started (Windows error %lu).", GetLastError());
        DeleteProcThreadAttributeList(si.lpAttributeList);
    }
    free(si.lpAttributeList);
    if (self) CloseHandle(self);
    if (!ok) {
        link_process_end(p, 0);
        return false;
    }
    if (p->job) AssignProcessToJobObject(p->job, pi.hProcess);
    ResumeThread(pi.hThread);
    CloseHandle(pi.hThread);
    p->handle = pi.hProcess;
    p->id = pi.dwProcessId;
    return true;
}

bool link_process_running(LinkProcess *p, uint32_t *exit_code) {
    if (!p->handle) return false;
    if (WaitForSingleObject(p->handle, 0) == WAIT_TIMEOUT) return true;
    DWORD code = 0;
    GetExitCodeProcess(p->handle, &code);
    if (exit_code) *exit_code = code;
    return false;
}

uint32_t link_process_work(LinkProcess *p) {
    FILETIME a, b, kernel, user;
    if (!p->handle || !GetProcessTimes(p->handle, &a, &b, &kernel, &user)) return 0;
    return (uint32_t) ((((uint64_t) kernel.dwHighDateTime << 32 | kernel.dwLowDateTime) + ((uint64_t) user.dwHighDateTime << 32 | user.dwLowDateTime)) / 10000);
}

void link_process_end(LinkProcess *p, uint32_t wait_ms) {
    if (p->handle) {
        if (WaitForSingleObject(p->handle, wait_ms) == WAIT_TIMEOUT) {
            TerminateProcess(p->handle, 1);
            WaitForSingleObject(p->handle, 2000);
        }
        CloseHandle(p->handle);
    }
    if (p->job) CloseHandle(p->job);
    if (p->log && p->log != INVALID_HANDLE_VALUE) CloseHandle(p->log);
    *p = LinkProcess();
}

// ---------------------------------------------------------------- core side
void *link_open_parent(uint32_t handle) { return (HANDLE) (uintptr_t) handle; }

void link_quiet_process(void) {
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    // Windows 11 slows processes without a window down. This one must keep its timing.
    PROCESS_POWER_THROTTLING_STATE state = {};
    state.Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
    state.ControlMask = PROCESS_POWER_THROTTLING_EXECUTION_SPEED;
    SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &state, sizeof state);
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
}

void link_reserve(uint32_t from, uint32_t to) {
    for (uintptr_t at = from; at < to;) {
        MEMORY_BASIC_INFORMATION m;
        if (!VirtualQuery((void *) at, &m, sizeof m)) return;
        uintptr_t end = (uintptr_t) m.BaseAddress + m.RegionSize;
        if (end > to) end = to;
        if (m.State == MEM_FREE) VirtualAlloc((void *) at, end - at, MEM_RESERVE, PAGE_NOACCESS);
        at = (end + 0xffff) & ~(uintptr_t) 0xffff;  // reservations start at multiples of 64 KB
    }
}
