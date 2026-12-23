// See low_delay_vk.h.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define VK_NO_PROTOTYPES
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include "low_delay.h"
#include "low_delay_vk.h"
#include "vk_hook.h"
#if __has_include(<vulkan/vulkan_core.h>)
#include <vulkan/vulkan_core.h>

namespace {
enum { MARKS = 64 };
struct {
    VkDevice device;
    VkQueue queue;
    PFN_vkQueueSubmit submit;
    PFN_vkCreateFence create_fence;
    PFN_vkDestroyFence destroy_fence;
    PFN_vkWaitForFences wait_fences;
    PFN_vkResetFences reset_fences;
    PFN_vkGetFenceStatus fence_status;
    PFN_vkCreateSemaphore create_semaphore;
    PFN_vkDestroySemaphore destroy_semaphore;
    PFN_vkWaitSemaphores wait_semaphores;
    VkFence idle, mark[MARKS];
    volatile bool used[MARKS];
    // Reflex
    PFN_vkSetLatencySleepModeNV set_mode;
    PFN_vkLatencySleepNV sleep;
    PFN_vkSetLatencyMarkerNV set_marker;
    PFN_vkGetLatencyTimingsNV timings;
    VkSemaphore semaphore;
    uint64_t value;
    VkSwapchainKHR prepared;   // the swapchain that knows the mode
    bool on, boost, reflex;
    uint32_t interval;
    uint64_t frame;
} v;

template <class F> bool load(F &f, PFN_vkGetDeviceProcAddr get, const char *name) { return (f = (F) get(v.device, name)) != nullptr; }

VkFence new_fence() {
    const VkFenceCreateInfo i = {VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, nullptr, 0};
    VkFence f = VK_NULL_HANDLE;
    return v.create_fence(v.device, &i, nullptr, &f) == VK_SUCCESS ? f : VK_NULL_HANDLE;
}

// A new window size makes a new swapchain, which starts without the mode.
bool prepare() {
    const VkSwapchainKHR s = (VkSwapchainKHR) vk_hook_swapchain();
    if (!s) return false;
    if (s == v.prepared) return true;
    const VkLatencySleepModeInfoNV i = {VK_STRUCTURE_TYPE_LATENCY_SLEEP_MODE_INFO_NV, nullptr, v.on, v.boost, v.interval};
    if (v.set_mode(v.device, s, &i) != VK_SUCCESS) return false;
    v.prepared = s;
    return true;
}

// The layer calls this around the engine's vkQueuePresentKHR: the exact place for these two marks.
uint64_t shown(bool before, void *) {
    if (!v.reflex || !v.frame) return 0;
    vk_reflex_mark(v.frame, before ? LD_SUBMIT_END + 100 : LD_PRESENT_END + 100);
    if (before) vk_reflex_mark(v.frame, LD_PRESENT_START + 100);
    return v.frame;
}
}  // namespace

bool vk_open(uint64_t device, uint64_t queue) {
    vk_close();
    HMODULE lib = GetModuleHandleW(L"vulkan-1.dll");
    const auto get = lib ? (PFN_vkGetDeviceProcAddr) GetProcAddress(lib, "vkGetDeviceProcAddr") : nullptr;
    if (!get) return false;
    v.device = (VkDevice) device, v.queue = (VkQueue) queue;
    const bool ok = load(v.submit, get, "vkQueueSubmit") & load(v.create_fence, get, "vkCreateFence") & load(v.destroy_fence, get, "vkDestroyFence") &
                    load(v.wait_fences, get, "vkWaitForFences") & load(v.reset_fences, get, "vkResetFences") &
                    load(v.fence_status, get, "vkGetFenceStatus") & load(v.create_semaphore, get, "vkCreateSemaphore") &
                    load(v.destroy_semaphore, get, "vkDestroySemaphore");
    if (!ok || !(v.idle = new_fence())) return memset((void *) &v, 0, sizeof v), false;
    return true;
}

void vk_close(void) {
    if (!v.device) return;
    if (v.reflex) {
        vk_hook_present(nullptr, nullptr);
        vk_reflex_set(false, false, 0);
    }
    if (v.semaphore) v.destroy_semaphore(v.device, v.semaphore, nullptr);
    if (v.idle) v.destroy_fence(v.device, v.idle, nullptr);
    memset((void *) &v, 0, sizeof v);
}

void vk_wait_for_card(void) {
    if (!v.idle || v.submit(v.queue, 0, nullptr, v.idle) != VK_SUCCESS) return;
    v.wait_fences(v.device, 1, &v.idle, VK_TRUE, 1000000000);
    v.reset_fences(v.device, 1, &v.idle);
}

bool vk_marks_begin(void) {
    for (VkFence &f : v.mark) if (!(f = new_fence())) return false;
    return true;
}
void vk_marks_end(void) {
    for (int i = 0; i < MARKS; i++) {
        if (v.used[i]) v.wait_fences(v.device, 1, &v.mark[i], VK_TRUE, 1000000000);
        if (v.mark[i]) v.destroy_fence(v.device, v.mark[i], nullptr);
        v.mark[i] = VK_NULL_HANDLE, v.used[i] = false;
    }
}
bool vk_marks_put(uint64_t number) {
    const int i = (int) (number % MARKS);
    if (v.used[i] || v.submit(v.queue, 0, nullptr, v.mark[i]) != VK_SUCCESS) return false;
    v.used[i] = true;
    return true;
}
bool vk_marks_wait(uint64_t number) {
    const int i = (int) (number % MARKS);
    if (!v.used[i] || v.wait_fences(v.device, 1, &v.mark[i], VK_TRUE, 200000000) != VK_SUCCESS) return false;
    v.reset_fences(v.device, 1, &v.mark[i]);
    v.used[i] = false;
    return true;
}

// ---------------------------------------------------------------- Reflex
bool vk_reflex_open(void) {
    const VkHookDevice *d = vk_hook_device();
    if (!d || !vk_hook_has("VK_NV_low_latency2")) return false;
#define FIND(field, name) (v.field = (decltype(v.field)) d->device_proc(d->device, name))
    if (!FIND(set_mode, "vkSetLatencySleepModeNV") || !FIND(sleep, "vkLatencySleepNV") || !FIND(set_marker, "vkSetLatencyMarkerNV") ||
        !FIND(timings, "vkGetLatencyTimingsNV") || !(FIND(wait_semaphores, "vkWaitSemaphores") || FIND(wait_semaphores, "vkWaitSemaphoresKHR")))
        return false;
#undef FIND
    const VkSemaphoreTypeCreateInfo t = {VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO, nullptr, VK_SEMAPHORE_TYPE_TIMELINE, 0};
    const VkSemaphoreCreateInfo i = {VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO, &t, 0};
    if (v.create_semaphore(v.device, &i, nullptr, &v.semaphore) != VK_SUCCESS) return false;
    v.reflex = true;
    vk_hook_present(shown, nullptr);
    return true;
}

bool vk_reflex_set(bool on, bool boost, uint32_t interval) {
    v.on = on, v.boost = boost, v.interval = interval, v.prepared = VK_NULL_HANDLE;
    return prepare();
}

void vk_reflex_sleep(void) {
    if (!prepare()) return;
    const VkLatencySleepInfoNV i = {VK_STRUCTURE_TYPE_LATENCY_SLEEP_INFO_NV, nullptr, v.semaphore, ++v.value};
    if (v.sleep(v.device, v.prepared, &i) != VK_SUCCESS) return;
    const VkSemaphoreWaitInfo w = {VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO, nullptr, 0, 1, &v.semaphore, &v.value};
    v.wait_semaphores(v.device, &w, 200000000);  // never hangs: at most a fifth of a second
}

// mark + 100: from the exact place in the layer, which replaces the same marks of the engine's side.
void vk_reflex_mark(uint64_t frame, int mark) {
    if (mark >= 100) mark -= 100;
    else if (mark == LD_SUBMIT_END || mark == LD_PRESENT_START || mark == LD_PRESENT_END) return;
    v.frame = frame;
    if (!prepare()) return;
    const VkSetLatencyMarkerInfoNV i = {VK_STRUCTURE_TYPE_SET_LATENCY_MARKER_INFO_NV, nullptr, frame, (VkLatencyMarkerNV) mark};
    if (mark <= LD_FLASH) v.set_marker(v.device, v.prepared, &i);
}

static int by_size(const void *a, const void *b) { const double x = *(const double *) a, y = *(const double *) b; return x < y ? -1 : x > y; }

void vk_reflex_report(LowDelayReport *out) {
    out->active = v.on && v.prepared;
    if (!prepare()) return;
    static VkLatencyTimingsFrameReportNV r[64];
    memset(r, 0, sizeof r);
    for (auto &x : r) x.sType = VK_STRUCTURE_TYPE_LATENCY_TIMINGS_FRAME_REPORT_NV;
    VkGetLatencyMarkerInfoNV i = {VK_STRUCTURE_TYPE_GET_LATENCY_MARKER_INFO_NV, nullptr, 64, r};
    v.timings(v.device, v.prepared, &i);
    static double t[5][64];
    int n = 0;
    for (uint32_t k = 0; k < i.timingCount && k < 64; k++) {
        const auto &x = r[k];
        if (!x.presentID || !x.simStartTimeUs || x.gpuRenderEndTimeUs < x.simStartTimeUs) continue;
        t[0][n] = (double) (x.gpuRenderEndTimeUs - x.simStartTimeUs), t[1][n] = (double) (x.simEndTimeUs - x.simStartTimeUs);
        t[2][n] = (double) (x.renderSubmitEndTimeUs - x.renderSubmitStartTimeUs);
        t[3][n] = x.gpuRenderStartTimeUs > x.presentStartTimeUs ? (double) (x.gpuRenderStartTimeUs - x.presentStartTimeUs) : 0;
        t[4][n] = (double) (x.gpuRenderEndTimeUs - x.gpuRenderStartTimeUs);
        n++;
    }
    if (!n) return;
    for (auto &x : t) qsort(x, (size_t) n, sizeof *x, by_size);
    out->frames = n, out->total = t[0][n / 2], out->simulation = t[1][n / 2], out->submit = t[2][n / 2], out->queue = t[3][n / 2], out->card = t[4][n / 2];
}

#else  // built without "fetch.py vulkan-headers"
bool vk_open(uint64_t, uint64_t) { return false; }
void vk_close(void) {}
void vk_wait_for_card(void) {}
bool vk_marks_begin(void) { return false; }
void vk_marks_end(void) {}
bool vk_marks_put(uint64_t) { return false; }
bool vk_marks_wait(uint64_t) { return false; }
bool vk_reflex_open(void) { return false; }
bool vk_reflex_set(bool, bool, uint32_t) { return false; }
void vk_reflex_sleep(void) {}
void vk_reflex_mark(uint64_t, int) {}
void vk_reflex_report(LowDelayReport *) {}
#endif
