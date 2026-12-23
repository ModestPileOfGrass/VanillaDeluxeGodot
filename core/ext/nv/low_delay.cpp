// See low_delay.h.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d12.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "amd/ffx_antilag2_dx12.h"
#include "low_delay.h"
#include "low_delay_vk.h"
#include "vk_hook.h"

namespace {

// ---------------------------------------------------------------- NVAPI: only what Reflex needs
// Numbers and structures from nvapi.h and nvapi_interface.h, R620, 2026-11-10, github.com/NVIDIA/nvapi.
// SPDX-FileCopyrightText: Copyright (c) 2024 NVIDIA CORPORATION & AFFILIATES. All rights reserved. SPDX-License-Identifier: MIT
#pragma pack(push, 8)
struct NvSleepMode {
    uint32_t version;
    uint8_t low_latency, boost;
    uint32_t interval_us;
    uint8_t use_markers, use_min_queue_time, reserved[30];
};
struct NvSleepStatus {
    uint32_t version;
    uint8_t low_latency, vrr, forced_vsync;
    uint32_t sleep_us;
    uint8_t game_sleeps, direct_output, fg_multiplier, dynamic_fg;
    uint32_t dynamic_fg_us;
    uint8_t reserved[114];
};
struct NvMarker {
    uint32_t version;
    uint64_t frame;
    int type;
    uint64_t reserved0;
    uint8_t reserved[56];
};
struct NvLatency {
    uint32_t version;
    struct Frame {
        uint64_t frame, input, sim_start, sim_end, submit_start, submit_end, present_start, present_end;
        uint64_t driver_start, driver_end, queue_start, queue_end, gpu_start, gpu_end;
        uint32_t gpu_active_us, gpu_frame_us;
        uint64_t camera;
        uint32_t copy_us, ai_us;
        uint8_t reserved[104];
    } frame[64];
    uint8_t reserved[32];
};
#pragma pack(pop)
static_assert(sizeof(NvSleepMode) == 44 && sizeof(NvLatency::Frame) == 240, "nvapi.h");
template <class T> uint32_t nv_version(int v) { return (uint32_t) (sizeof(T) | v << 16); }

typedef void *(__cdecl *NvQuery)(uint32_t id);
struct {
    int(__cdecl *initialize)();
    int(__cdecl *set_mode)(IUnknown *, NvSleepMode *);
    int(__cdecl *status)(IUnknown *, NvSleepStatus *);
    int(__cdecl *sleep)(IUnknown *);
    int(__cdecl *marker)(IUnknown *, NvMarker *);
    int(__cdecl *latency)(IUnknown *, NvLatency *);
} nv;

bool nv_load() {
    if (nv.initialize) return true;
    HMODULE m = LoadLibraryExW(L"nvapi64.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    NvQuery query = m ? (NvQuery) GetProcAddress(m, "nvapi_QueryInterface") : nullptr;
    if (!query) return false;
    const struct { uint32_t id; void **to; } list[] = {
        {0x0150e828, (void **) &nv.initialize}, {0xac1ca9e0, (void **) &nv.set_mode}, {0xaef96ca1, (void **) &nv.status},
        {0x852cd1d2, (void **) &nv.sleep}, {0xd9984c05, (void **) &nv.marker}, {0x1a587f9c, (void **) &nv.latency},
    };
    bool all = true;
    for (const auto &f : list) all &= (*f.to = query(f.id)) != nullptr;
    if (!all || nv.initialize() != 0) {
        nv = {};
        return false;
    }
    return true;
}

// ---------------------------------------------------------------- XeLL: the few calls, declared from Intel's interface
struct XellMode { uint32_t interval_us; uint32_t flags; };  // bit 0 low latency
struct {
    int (*create)(ID3D12Device *, void **);
    int (*destroy)(void *);
    int (*set_mode)(void *, const XellMode *);
    int (*sleep)(void *, uint32_t);
    int (*mark)(void *, uint32_t, int);
} xe;

bool xe_load() {
    if (xe.create) return true;
    // Only from the program's own folder, never from the search path
    wchar_t path[1024];
    const DWORD n = GetModuleFileNameW(nullptr, path, 1000);
    wchar_t *slash = n ? wcsrchr(path, L'\\') : nullptr;
    if (!slash) return false;
    wcscpy(slash + 1, L"libxell.dll");
    HMODULE m = LoadLibraryExW(path, nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!m) return false;
    xe.create = (int (*)(ID3D12Device *, void **)) GetProcAddress(m, "xellD3D12CreateContext");
    xe.destroy = (int (*)(void *)) GetProcAddress(m, "xellDestroyContext");
    xe.set_mode = (int (*)(void *, const XellMode *)) GetProcAddress(m, "xellSetSleepMode");
    xe.sleep = (int (*)(void *, uint32_t)) GetProcAddress(m, "xellSleep");
    xe.mark = (int (*)(void *, uint32_t, int)) GetProcAddress(m, "xellAddMarkerData");
    if (xe.create && xe.destroy && xe.set_mode && xe.sleep && xe.mark) return true;
    xe = {};
    return false;
}

// ---------------------------------------------------------------- state
struct {
    LowDelayBackend backend;
    LowDelayMode mode;
    uint32_t interval;
    ID3D12Device *device;
    ID3D12CommandQueue *queue;
    ID3D12Fence *fence;
    HANDLE done, timer;
    uint64_t frame, fence_value;
    int64_t next;              // when the next frame may start (own limiter)
    AMD::AntiLag2DX12::Context amd;
    void *xell;
    bool vulkan;
    char why[160];
} s;

// ---------------------------------------------------------------- own measurement
// A thread notes when the card reaches a mark placed behind the picture's work.
enum { RING = 64, KEEP = 4096 };
struct {
    ID3D12Fence *fence;    // Direct3D 12
    bool vulkan;           // or the fences of low_delay_vk.h
    HANDLE event, thread;
    volatile LONG64 written;
    volatile bool stop;
    int64_t input[RING];
    int64_t pending;
    CRITICAL_SECTION lock;
    bool lock_ready;
    float took[KEEP], seen[KEEP];
    double wanted[RING];
    int count;
    double slept;
    int sleeps;
} m;

int64_t now() { LARGE_INTEGER c; QueryPerformanceCounter(&c); return c.QuadPart; }
int64_t rate() { static int64_t r; if (!r) { LARGE_INTEGER f; QueryPerformanceFrequency(&f); r = f.QuadPart; } return r; }

// Sleeps with the exact timer of Windows and looks at the clock for the last 0.3 ms.
void wait_until(int64_t when) {
    for (;;) {
        const int64_t left = when - now();
        if (left <= 0) return;
        const int64_t us = left * 1000000 / rate();
        if (us > 500 && s.timer) {
            LARGE_INTEGER due;
            due.QuadPart = -(us - 300) * 10;
            if (SetWaitableTimer(s.timer, &due, 0, nullptr, nullptr, FALSE)) WaitForSingleObject(s.timer, 100);
        } else YieldProcessor();
    }
}

void limit_own() {
    if (!s.interval) return;
    const int64_t step = (int64_t) s.interval * rate() / 1000000, t = now();
    if (s.next < t - step) s.next = t;  // first frame, or far too late: start counting again
    else wait_until(s.next);
    s.next += step;
}

// Waits until the card has done everything it was given so far.
void wait_for_card() {
    if (s.vulkan) return vk_wait_for_card();
    if (!s.fence || !s.queue) return;
    if (FAILED(s.queue->Signal(s.fence, ++s.fence_value))) return;
    if (s.fence->GetCompletedValue() >= s.fence_value) return;
    if (SUCCEEDED(s.fence->SetEventOnCompletion(s.fence_value, s.done))) WaitForSingleObject(s.done, 100);
}

// ---------------------------------------------------------------- the monitor's refresh
// Windows tells when a monitor starts a new refresh (gdi32, D3DKMTWaitForVerticalBlankEvent, documented in the driver kit).
struct KmtOpen { wchar_t name[32]; UINT adapter; LUID luid; UINT source; };
struct KmtBlank { UINT adapter, device, source; };
struct {
    LONG(WINAPI *open)(KmtOpen *);
    LONG(WINAPI *wait)(const KmtBlank *);
    LONG(WINAPI *close)(const UINT *);
    HANDLE thread;
    volatile bool stop;
    KmtBlank where;
    CRITICAL_SECTION lock;
    bool lock_ready, on;
    double last, period;      // counter ticks. last: a refresh, smoothed
    int seen;
    double lead;              // time a picture needs, with reserve
    double target;            // the refresh the running picture is meant for
    int missed;
    bool skip;
} b;

DWORD WINAPI blanks(void *) {
    while (!b.stop) {
        if (b.wait(&b.where) != 0) { Sleep(5); continue; }
        const double t = (double) now();
        EnterCriticalSection(&b.lock);
        if (!b.seen) b.last = t, b.seen = 1;
        else {
            const double n = floor((t - b.last) / b.period + 0.5);
            const double error = t - (b.last + n * b.period);
            if (n > 1000 || fabs(error) > b.period * 0.4) b.last = t, b.seen = 1;   // the thread or the monitor slept
            else if (n >= 1) {
                b.last += n * b.period + error * (error < 0 ? 0.3 : 0.05);          // waking up late is normal, early is not
                b.period += error / n * 0.002;
                b.seen++;
            }
        }
        LeaveCriticalSection(&b.lock);
    }
    return 0;
}

void blanks_end() {
    if (b.thread) {
        b.stop = true;
        WaitForSingleObject(b.thread, 1000);
        CloseHandle(b.thread);
    }
    if (b.where.adapter && b.close) b.close(&b.where.adapter);
    if (b.lock_ready) DeleteCriticalSection(&b.lock);
    memset((void *) &b, 0, sizeof b);
}

// The first refresh after t, 0 = unknown.
double next_blank(double t) {
    if (!b.thread) return 0;
    EnterCriticalSection(&b.lock);
    const double r = b.seen < 8 ? 0 : b.last + ceil((t - b.last) / b.period) * b.period;
    LeaveCriticalSection(&b.lock);
    return r;
}

bool blanks_begin(HWND window) {
    blanks_end();
    HMODULE gdi = LoadLibraryExW(L"gdi32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!gdi) return false;
    b.open = (LONG(WINAPI *)(KmtOpen *)) GetProcAddress(gdi, "D3DKMTOpenAdapterFromGdiDisplayName");
    b.wait = (LONG(WINAPI *)(const KmtBlank *)) GetProcAddress(gdi, "D3DKMTWaitForVerticalBlankEvent");
    b.close = (LONG(WINAPI *)(const UINT *)) GetProcAddress(gdi, "D3DKMTCloseAdapter");
    MONITORINFOEXW info;
    info.cbSize = sizeof info;
    DEVMODEW mode = {};
    mode.dmSize = sizeof mode;
    if (!b.open || !b.wait || !GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTOPRIMARY), &info)) return false;
    if (!EnumDisplaySettingsW(info.szDevice, ENUM_CURRENT_SETTINGS, &mode) || mode.dmDisplayFrequency < 20) return false;
    KmtOpen o = {};
    wcsncpy(o.name, info.szDevice, 31);
    if (b.open(&o) != 0) return false;
    b.where = {o.adapter, 0, o.source};
    b.period = (double) rate() / mode.dmDisplayFrequency;
    b.lead = 0.004 * (double) rate();
    InitializeCriticalSection(&b.lock), b.lock_ready = true;
    b.thread = CreateThread(nullptr, 0, blanks, nullptr, 0, nullptr);
    if (b.thread) SetThreadPriority(b.thread, THREAD_PRIORITY_TIME_CRITICAL);
    return b.thread != nullptr;
}

void wait_until(int64_t when);

// Starts the next picture so late that it is finished just before a refresh.
bool wait_for_refresh() {
    const double t = (double) now();
    double at = next_blank(t + b.lead * 0.7);
    if (at == 0) return false;
    if (at < b.target + b.period * 0.5) at += b.period;     // one picture per refresh
    if (b.skip) at += b.period, b.skip = false;             // one came late: leave one out, or all later ones wait behind it
    b.target = at;
    wait_until((int64_t) (at - b.lead));
    return true;
}

// Learns how long a picture takes. A long one raises the time by 100 times as much as a short one lowers it, so about 1
// picture in 100 is longer than this, and the reserve on top covers most of those.
void learn(double from, double done, bool late) {
    if (!b.on || b.target == 0) return;
    const double need = (done - from) + 0.0006 * (double) rate(), step = b.period * 0.0004;
    b.lead += late ? b.period * 0.06 : need > b.lead ? step * 100 : -step;
    if (b.lead > b.period * 1.5) b.lead = b.period * 1.5;
}

DWORD WINAPI watch(void *) {
    uint64_t seen = 0;
    while (!m.stop) {
        uint64_t reached;
        if (m.vulkan) {
            if (seen >= (uint64_t) m.written) { WaitForSingleObject(m.event, 200); continue; }
            if (!vk_marks_wait(seen + 1)) continue;
            reached = seen + 1;
        } else {
            m.fence->SetEventOnCompletion(seen + 1, m.event);
            if (WaitForSingleObject(m.event, 200) != WAIT_OBJECT_0) continue;
            reached = m.fence->GetCompletedValue();
            if (reached == UINT64_MAX) return 0;  // the device is gone
        }
        const int64_t t = now();
        EnterCriticalSection(&m.lock);
        for (uint64_t i = seen + 1; i <= reached; i++) {
            const int64_t from = m.input[i % RING];
            if (!from || reached - i >= RING) continue;
            const double blank = next_blank((double) t), wanted = m.wanted[i % RING];
            if (m.count < KEEP) {
                m.seen[m.count] = blank > 0 ? (float) ((blank - (double) from) * 1e6 / (double) rate()) : 0;
                m.took[m.count++] = (float) ((t - from) * 1e6 / (double) rate());
            }
            const bool late = wanted > 0 && (double) t > wanted;
            learn((double) from, (double) t, late);
            if (late) b.missed++, b.skip = true;
        }
        LeaveCriticalSection(&m.lock);
        seen = reached;
    }
    return 0;
}

void watch_end() {
    if (m.thread) {
        m.stop = true;
        SetEvent(m.event);
        WaitForSingleObject(m.thread, 1000);
        CloseHandle(m.thread);
    }
    if (m.fence) m.fence->Release();
    if (m.vulkan) vk_marks_end();
    if (m.event) CloseHandle(m.event);
    if (m.lock_ready) DeleteCriticalSection(&m.lock);
    memset((void *) &m, 0, sizeof m);
}

int by_size(const void *a, const void *b) { const double x = *(const double *) a, y = *(const double *) b; return x < y ? -1 : x > y; }
double median(double *v, int n) {
    if (!n) return 0;
    qsort(v, (size_t) n, sizeof *v, by_size);
    return v[n / 2];
}

}  // namespace

const char *low_delay_why(void) { return s.why; }

static void watch_begin(void) {
    InitializeCriticalSection(&m.lock), m.lock_ready = true;
    m.thread = CreateThread(nullptr, 0, watch, nullptr, 0, nullptr);
    if (m.thread) SetThreadPriority(m.thread, THREAD_PRIORITY_HIGHEST);
}

void low_delay_close(void) {
    watch_end();
    blanks_end();
    if (s.vulkan) vk_close();
    if (s.backend == LD_NVIDIA && s.device) {
        NvSleepMode m = {};
        m.version = nv_version<NvSleepMode>(1);
        nv.set_mode(s.device, &m);
    }
    AMD::AntiLag2DX12::DeInitialize(&s.amd);
    if (s.xell) xe.destroy(s.xell);
    if (s.fence) s.fence->Release();
    if (s.done) CloseHandle(s.done);
    if (s.timer) CloseHandle(s.timer);
    if (s.queue) s.queue->Release();
    if (s.device) s.device->Release();
    s = {};
}

LowDelayBackend low_delay_open(ID3D12Device *device, ID3D12CommandQueue *queue, bool generic) {
    low_delay_close();
    if (!device) return snprintf(s.why, sizeof s.why, "Needs the Direct3D 12 renderer."), LD_NONE;
    s.device = device, device->AddRef();
    if (queue) s.queue = queue, queue->AddRef();
    s.done = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    s.timer = CreateWaitableTimerExW(nullptr, nullptr, 2 /* CREATE_WAITABLE_TIMER_HIGH_RESOLUTION */, TIMER_ALL_ACCESS);
    if (!s.timer) s.timer = CreateWaitableTimerExW(nullptr, nullptr, 0, TIMER_ALL_ACCESS);
    if (queue) device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&s.fence));
    m.event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (queue && SUCCEEDED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m.fence)))) {
        watch_begin();
    }
    if (!generic) {
        if (nv_load()) {
            NvSleepStatus t = {};
            t.version = nv_version<NvSleepStatus>(1);
            const int r = nv.status(device, &t);
            if (r == 0) s.backend = LD_NVIDIA;
            else snprintf(s.why, sizeof s.why, "The NVIDIA driver does not offer Reflex here (%d).", r);
        }
        if (!s.backend && AMD::AntiLag2DX12::Initialize(&s.amd, device) == S_OK) s.backend = LD_AMD;
        if (!s.backend && xe_load() && xe.create(device, &s.xell) == 0) s.backend = LD_INTEL;
        if (!s.backend && !s.why[0]) snprintf(s.why, sizeof s.why, "This graphics driver has no low delay mode of its own.");
    }
    if (!s.backend && s.fence) s.backend = LD_GENERIC;
    low_delay_set(LD_OFF, 0);
    return s.backend;
}

LowDelayBackend low_delay_open_vulkan(uint64_t device, uint64_t queue, bool generic) {
    low_delay_close();
    if (!device || !queue || !vk_open(device, queue)) return snprintf(s.why, sizeof s.why, "Needs the Vulkan or Direct3D 12 renderer."), LD_NONE;
    s.vulkan = true;
    s.timer = CreateWaitableTimerExW(nullptr, nullptr, 2 /* CREATE_WAITABLE_TIMER_HIGH_RESOLUTION */, TIMER_ALL_ACCESS);
    if (!s.timer) s.timer = CreateWaitableTimerExW(nullptr, nullptr, 0, TIMER_ALL_ACCESS);
    m.event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (vk_marks_begin()) m.vulkan = true, watch_begin();
    s.backend = LD_GENERIC;
    if (!generic) {
        if (vk_reflex_open()) s.backend = LD_NVIDIA;
        else snprintf(s.why, sizeof s.why, "%s", vk_hook_ready() ? "This graphics driver has no low delay mode for Vulkan." : vk_hook_why());
    }
    low_delay_set(LD_OFF, 0);
    return s.backend;
}

bool low_delay_set(LowDelayMode mode, uint32_t interval) {
    s.mode = mode, s.interval = interval, s.next = 0;
    if (s.backend == LD_NVIDIA && s.vulkan) return vk_reflex_set(mode != LD_OFF, mode == LD_BOOST, interval);
    if (s.backend == LD_NVIDIA) {
        NvSleepMode m = {};
        m.version = nv_version<NvSleepMode>(1);
        m.low_latency = mode != LD_OFF, m.boost = mode == LD_BOOST, m.interval_us = interval;
        return nv.set_mode(s.device, &m) == 0;
    }
    if (s.backend == LD_AMD) return true;  // given with every wait
    if (s.backend == LD_INTEL) {
        const XellMode m = {interval, mode != LD_OFF ? 1u : 0u};
        return xe.set_mode(s.xell, &m) == 0;
    }
    return s.backend == LD_GENERIC;
}

bool low_delay_sync(bool on, void *window) {
    if (!window) return blanks_end(), !on;
    if (!b.thread && !blanks_begin((HWND) window)) return blanks_end(), false;
    b.on = on, b.target = 0;
    if (!on) return low_delay_set(s.mode, s.interval);
    if (s.backend == LD_NVIDIA && s.vulkan) return vk_reflex_set(s.mode == LD_BOOST, s.mode == LD_BOOST, 0);
    if (s.backend == LD_NVIDIA) {  // boost stays possible, the driver's sleep and limit do not
        NvSleepMode q = {};
        q.version = nv_version<NvSleepMode>(1), q.boost = s.mode == LD_BOOST, q.low_latency = s.mode == LD_BOOST;
        nv.set_mode(s.device, &q);
    }
    return true;
}

int64_t low_delay_wait(void) {
    const int64_t from = now();
    if (b.on && wait_for_refresh()) {
        if (s.backend == LD_NVIDIA) s.vulkan ? vk_reflex_sleep() : (void) nv.sleep(s.device);  // returns at once, the driver wants to see the call
    } else switch (s.backend) {
        case LD_NVIDIA: s.vulkan ? vk_reflex_sleep() : (void) nv.sleep(s.device); break;  // also when off, as NVIDIA asks. The limit is in the driver
        case LD_AMD: AMD::AntiLag2DX12::Update(&s.amd, s.mode != LD_OFF, s.interval ? (1000000 + s.interval / 2) / s.interval : 0); break;
        case LD_INTEL: xe.sleep(s.xell, (uint32_t) s.frame + 1); break;
        case LD_GENERIC:
            if (s.mode != LD_OFF) wait_for_card();
            limit_own();
            break;
        default: break;
    }
    s.frame++;
    const int64_t us = (now() - from) * 1000000 / rate();
    m.slept += (double) us, m.sleeps++;
    return us;
}

void low_delay_mark(LowDelayMark mark) {
    if (!s.frame) return;
    if (s.backend == LD_NVIDIA && s.vulkan) return vk_reflex_mark(s.frame, mark);
    if (s.backend == LD_NVIDIA) {
        NvMarker m = {};
        m.version = nv_version<NvMarker>(1), m.frame = s.frame, m.type = mark;
        nv.marker(s.device, &m);
    } else if (s.backend == LD_INTEL && mark <= LD_INPUT) xe.mark(s.xell, (uint32_t) s.frame, mark);
}

void low_delay_input(void) { m.pending = now(); }

void low_delay_shown(void) {
    if (!m.thread) return;
    m.input[(m.written + 1) % RING] = m.pending;  // 0: no input was read for this picture
    m.wanted[(m.written + 1) % RING] = b.on ? b.target : 0;
    m.pending = 0;
    if (m.vulkan) {
        if (vk_marks_put((uint64_t) m.written + 1)) InterlockedIncrement64(&m.written), SetEvent(m.event);
    } else s.queue->Signal(m.fence, (uint64_t) InterlockedIncrement64(&m.written));
}

void low_delay_times(LowDelayTimes *out, bool restart) {
    memset(out, 0, sizeof *out);
    if (!m.lock_ready) return;
    static double v[KEEP];
    EnterCriticalSection(&m.lock);
    const int n = m.count;
    static double w[KEEP];
    for (int i = 0; i < n; i++) v[i] = m.took[i], w[i] = m.seen[i];
    if (restart) m.count = 0;
    LeaveCriticalSection(&m.lock);
    out->count = n, out->median = median(v, n), out->p99 = n ? v[n * 99 / 100] : 0;
    if (b.thread) out->refresh = b.period * 1e6 / (double) rate(), out->seen = median(w, n), out->missed = b.missed;
    if (restart) b.missed = 0;
    out->sleep = m.sleeps ? m.slept / m.sleeps : 0;
    if (restart) m.slept = 0, m.sleeps = 0;
}

void low_delay_report(LowDelayReport *out) {
    memset(out, 0, sizeof *out);
    out->active = s.mode != LD_OFF && s.backend != LD_NONE;
    if (s.backend != LD_NVIDIA) return;
    if (s.vulkan) return vk_reflex_report(out);
    NvSleepStatus t = {};
    t.version = nv_version<NvSleepStatus>(1);
    if (nv.status(s.device, &t) == 0) {
        out->active = t.low_latency, out->vrr = t.vrr, out->full_screen = t.direct_output, out->sleep = t.sleep_us;
    }
    static NvLatency l;
    memset(&l, 0, sizeof l);
    l.version = nv_version<NvLatency>(1);
    if (nv.latency(s.device, &l) != 0) return;
    static double v[7][64];
    int n = 0;
    for (const auto &f : l.frame) {
        if (!f.frame || !f.sim_start || f.gpu_end < f.sim_start) continue;
        v[0][n] = (double) (f.gpu_end - f.sim_start);
        v[1][n] = (double) (f.sim_end - f.sim_start);
        v[2][n] = (double) (f.submit_end - f.submit_start);
        v[3][n] = (double) (f.driver_end - f.driver_start);
        v[4][n] = f.gpu_start > f.present_start ? (double) (f.gpu_start - f.present_start) : 0;
        v[5][n] = f.gpu_active_us, v[6][n] = f.gpu_frame_us;
        n++;
    }
    out->frames = n;
    out->total = median(v[0], n), out->simulation = median(v[1], n), out->submit = median(v[2], n);
    out->driver = median(v[3], n), out->queue = median(v[4], n), out->card = median(v[5], n), out->interval = median(v[6], n);
}
