// The Windows side: 64-bit division helpers, crash reports. The stacks of the game's threads are in host_fiber.cpp.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dbghelp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "platform.h"

// Keeps other memory out of 0x04000000 to 0x07ffffff, where hw_ptr takes every number for a hardware address.
extern "C" void host_reserve_hardware_range(void) {
    static bool done;
    if (done) return;
    done = true;
    for (UINT_PTR a = 0x04000000; a < 0x08000000;) {
        MEMORY_BASIC_INFORMATION m;
        if (!VirtualQuery((void *) a, &m, sizeof m)) break;
        UINT_PTR end = (UINT_PTR) m.BaseAddress + m.RegionSize;
        if (end > 0x08000000) end = 0x08000000;
        if (m.State == MEM_FREE) VirtualAlloc((void *) a, end - a, MEM_RESERVE, PAGE_NOACCESS);
        a = (end + 0xffff) & ~(UINT_PTR) 0xffff;
    }
}

// ---------------------------------------------------------------- 64-bit helpers the game's compiler target calls
// A zero divisor gives back the dividend, like the original library.
extern "C" {
long long __divdi3(long long a, long long b) { return b ? a / b : a; }
long long __moddi3(long long a, long long b) { return b ? a % b : 0; }
unsigned long long __udivdi3(unsigned long long a, unsigned long long b) { return b ? a / b : a; }
unsigned long long __umoddi3(unsigned long long a, unsigned long long b) { return b ? a % b : 0; }
}

// ---------------------------------------------------------------- 32-bit division
// The original division routine never faults: x / 0 = x with remainder 0, and the smallest number / -1 = itself.
// The x86 instruction faults in both cases, so the fault handler writes that result and goes on.
static LONG CALLBACK fix_division(EXCEPTION_POINTERS *e) {
    DWORD code = e->ExceptionRecord->ExceptionCode;
    if (code != EXCEPTION_INT_DIVIDE_BY_ZERO && code != EXCEPTION_INT_OVERFLOW) return EXCEPTION_CONTINUE_SEARCH;
    CONTEXT *c = e->ContextRecord;
    const BYTE *p = (const BYTE *) (UINT_PTR) c->Eip;
    if (p[0] != 0xf7 || (p[1] >> 3 & 7) < 6) return EXCEPTION_CONTINUE_SEARCH;  // only the 32-bit div and idiv
    int mod = p[1] >> 6, rm = p[1] & 7, len = 2;
    if (mod != 3) {
        if (rm == 4) {
            if (mod == 0 && (p[2] & 7) == 5) len += 4;
            len++;
        } else if (mod == 0 && rm == 5) {
            len += 4;
        }
        len += mod == 1 ? 1 : mod == 2 ? 4 : 0;
    }
    c->Edx = 0;  // eax keeps the dividend
    c->Eip += len;
    return EXCEPTION_CONTINUE_EXECUTION;
}

extern "C" void host_install_division_fix(void) {
    static bool done;
    if (!done) AddVectoredExceptionHandler(1, fix_division);
    done = true;
}

// ---------------------------------------------------------------- reports
extern "C" void hw_log(const char *fmt, ...) {
    char text[1024];
    va_list a;
    va_start(a, fmt);
    vsnprintf(text, sizeof text, fmt, a);
    va_end(a);
    fprintf(stderr, "[core %u] %s\n", hw_frame, text);
    fflush(stderr);
}

extern "C" void host_name_of(const void *address, char *out, int size) {
    static bool ready;
    if (!ready) {
        SymSetOptions(SYMOPT_UNDNAME | SYMOPT_LOAD_LINES);
        SymInitialize(GetCurrentProcess(), nullptr, TRUE);
        ready = true;
    }
    char buffer[sizeof(SYMBOL_INFO) + 512];
    SYMBOL_INFO *s = (SYMBOL_INFO *) buffer;
    s->SizeOfStruct = sizeof *s;
    s->MaxNameLen = 500;
    DWORD64 off = 0;
    DWORD lineOff = 0;
    IMAGEHLP_LINE64 line = {sizeof line};
    const char *name = SymFromAddr(GetCurrentProcess(), (DWORD) (UINT_PTR) address, &off, s) ? s->Name : "?";
    if (SymGetLineFromAddr64(GetCurrentProcess(), (DWORD) (UINT_PTR) address, &lineOff, &line)) {
        const char *file = strrchr(line.FileName, '\\');
        if (!file) file = strrchr(line.FileName, '/');
        snprintf(out, size, "%s+0x%x (%s:%lu)", name, (unsigned) off, file ? file + 1 : line.FileName, line.LineNumber);
    } else {
        snprintf(out, size, "%s+0x%x", name, (unsigned) off);
    }
}

static void print_stack(CONTEXT c) {
    STACKFRAME64 f = {};
    f.AddrPC.Offset = c.Eip;
    f.AddrStack.Offset = c.Esp;
    f.AddrFrame.Offset = c.Ebp;
    f.AddrPC.Mode = f.AddrStack.Mode = f.AddrFrame.Mode = AddrModeFlat;
    char name[600];
    host_name_of((void *) (UINT_PTR) c.Eip, name, sizeof name);
    fprintf(stderr, "  %08lx %s\n", c.Eip, name);
    // The game is built without frame pointers everywhere, so print every return address found on the stack.
    MEMORY_BASIC_INFORMATION m;
    if (!VirtualQuery((void *) (UINT_PTR) c.Esp, &m, sizeof m)) return;
    DWORD end = (DWORD) (UINT_PTR) m.BaseAddress + (DWORD) m.RegionSize;
    HMODULE self = GetModuleHandleW(nullptr);
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       (LPCWSTR) &print_stack, &self);
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *) ((BYTE *) self + ((IMAGE_DOS_HEADER *) self)->e_lfanew);
    DWORD lo = (DWORD) (UINT_PTR) self + nt->OptionalHeader.BaseOfCode, hi = lo + nt->OptionalHeader.SizeOfCode;
    int shown = 0;
    for (DWORD *p = (DWORD *) (UINT_PTR) (c.Esp & ~3u); (DWORD) (UINT_PTR) p + 4 <= end && shown < 60; p++) {
        if (*p < lo + 8 || *p >= hi) continue;
        const BYTE *r = (const BYTE *) (UINT_PTR) *p;
        if (r[-5] != 0xe8 && r[-2] != 0xff && r[-3] != 0xff && r[-6] != 0xff && r[-4] != 0xff && r[-7] != 0xff) continue;
        host_name_of((void *) (UINT_PTR) (*p - 1), name, sizeof name);
        fprintf(stderr, "  %08lx %s\n", *p, name);
        shown++;
    }
    fflush(stderr);
}

extern "C" void host_print_stack(const char *reason) {
    CONTEXT c;
    RtlCaptureContext(&c);
    fprintf(stderr, "[core %u] %s\n", hw_frame, reason);
    print_stack(c);
}

static LONG CALLBACK crash_filter(EXCEPTION_POINTERS *e) {
    const EXCEPTION_RECORD *r = e->ExceptionRecord;
    fprintf(stderr, "[core %u] line %d: CRASH code %08lx", hw_frame, hw_line, r->ExceptionCode);
    if (r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && r->NumberParameters >= 2)
        fprintf(stderr, " %s address %08lx", r->ExceptionInformation[0] ? "writing" : "reading",
                (DWORD) r->ExceptionInformation[1]);
    const CONTEXT *c = e->ContextRecord;
    fprintf(stderr, "\n  eax %08lx ebx %08lx ecx %08lx edx %08lx esi %08lx edi %08lx ebp %08lx esp %08lx\n", c->Eax,
            c->Ebx, c->Ecx, c->Edx, c->Esi, c->Edi, c->Ebp, c->Esp);
    print_stack(*c);
    TerminateProcess(GetCurrentProcess(), 3);
    return EXCEPTION_EXECUTE_HANDLER;
}

// Test programs only. The engine has its own crash handling.
// The stacks of the game's threads have no Windows frame at their end, so Windows would end the program without calling
// the filter. The game itself never handles exceptions: every one that is left on such a stack is a crash.
static LONG CALLBACK game_crash(EXCEPTION_POINTERS *e) {
    static bool busy;
    if (!host_fiber_current() || busy || (e->ExceptionRecord->ExceptionCode & 0xc0000000) != 0xc0000000) return EXCEPTION_CONTINUE_SEARCH;
    busy = true;
    return crash_filter(e);
}
extern "C" void host_install_crash_reports(void) {
    SetUnhandledExceptionFilter(crash_filter);
    AddVectoredExceptionHandler(0, game_crash);
}

void (*hw_panic_hook)(const char *text);

extern "C" void hw_panic(const char *fmt, ...) {
    char text[1024];
    va_list a;
    va_start(a, fmt);
    vsnprintf(text, sizeof text, fmt, a);
    va_end(a);
    if (hw_panic_hook) hw_panic_hook(text);
    host_print_stack(text);
    TerminateProcess(GetCurrentProcess(), 2);
}

extern "C" void host_clock(int out[7]) {
    SYSTEMTIME t;
    GetLocalTime(&t);
    out[0] = t.wYear;
    out[1] = t.wMonth;
    out[2] = t.wDay;
    out[3] = t.wDayOfWeek;
    out[4] = t.wHour;
    out[5] = t.wMinute;
    out[6] = t.wSecond;
}
