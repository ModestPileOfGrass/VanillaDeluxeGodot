// See dlss.h.
#define WIN32_LEAN_AND_MEAN
#define VK_NO_PROTOTYPES
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <vulkan/vulkan.h>
#include <nvsdk_ngx_vk.h>
#include <nvsdk_ngx_helpers_vk.h>
#include "dlss.h"
#include "ngx_start.h"

namespace {
enum { KEEP = 16, OLD = 4 };
DlssFrame frames[KEEP];
int number, runs;
char state[200] = "It has not run yet.";
NVSDK_NGX_Parameter *parameters;
NVSDK_NGX_Handle *feature;
struct { NVSDK_NGX_Handle *handle; int age; } old[OLD];  // still in use by the card for a few pictures
struct Shape { uint32_t w, h, out_w, out_h; int quality, preset; } shape;
bool registered;

void early_end();
void early_forget();
void end(void *) {
    early_end();
    early_forget();
    if (feature) NVSDK_NGX_VULKAN_ReleaseFeature(feature);
    for (auto &o : old) if (o.handle) NVSDK_NGX_VULKAN_ReleaseFeature(o.handle);
    if (parameters) NVSDK_NGX_VULKAN_DestroyParameters(parameters);
    feature = nullptr, parameters = nullptr, registered = false;
    memset(old, 0, sizeof old), memset(&shape, 0, sizeof shape);
    vk_hook_slot(VK_SLOT_DLSS, nullptr, nullptr);
}

// The first time NVIDIA's library builds its network, which can take many seconds. That happens on a thread with a command
// buffer of its own, while the normal picture goes on. Only then is anything switched over to DLSS.
struct Early {
    HANDLE thread;
    Shape shape;
    VkCommandPool pool;
    VkCommandBuffer cmd;
    NVSDK_NGX_Handle *made;
    int step;   // 0 not asked, 1 the thread works, 2 done or failed: the usual way goes on
} early;
bool make(VkCommandBuffer cmd, const Shape &s, NVSDK_NGX_Handle **out);
void early_forget() { early.step = 0; }

template <class F> F device_call(const char *name) {
    HMODULE lib = GetModuleHandleW(L"vulkan-1.dll");
    const auto get = lib ? (PFN_vkGetDeviceProcAddr) GetProcAddress(lib, "vkGetDeviceProcAddr") : nullptr;
    return get ? (F) get((VkDevice) vk_hook_device()->device, name) : nullptr;
}
DWORD WINAPI early_work(void *) {
    const VkDevice device = (VkDevice) vk_hook_device()->device;
    const auto pool = device_call<PFN_vkCreateCommandPool>("vkCreateCommandPool");
    const auto take = device_call<PFN_vkAllocateCommandBuffers>("vkAllocateCommandBuffers");
    const auto begin = device_call<PFN_vkBeginCommandBuffer>("vkBeginCommandBuffer");
    const auto finish = device_call<PFN_vkEndCommandBuffer>("vkEndCommandBuffer");
    if (!pool || !take || !begin || !finish) return 0;
    const VkCommandPoolCreateInfo p = {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, nullptr, 0, vk_hook_device()->queue_family};
    if (pool(device, &p, nullptr, &early.pool) != VK_SUCCESS) return 0;
    const VkCommandBufferAllocateInfo a = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, nullptr, early.pool, VK_COMMAND_BUFFER_LEVEL_PRIMARY, 1};
    const VkCommandBufferBeginInfo b = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, nullptr, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT, nullptr};
    if (take(device, &a, &early.cmd) != VK_SUCCESS || begin(early.cmd, &b) != VK_SUCCESS) return early.cmd = nullptr, 0;
    make(early.cmd, early.shape, &early.made);
    if (finish(early.cmd) != VK_SUCCESS) early.cmd = nullptr;
    return 0;
}
void early_end() {
    if (early.thread) WaitForSingleObject(early.thread, INFINITE), CloseHandle(early.thread);
    early.thread = nullptr;
    if (early.pool) device_call<PFN_vkDestroyCommandPool>("vkDestroyCommandPool")((VkDevice) vk_hook_device()->device, early.pool, nullptr);
    early.pool = nullptr, early.cmd = nullptr;
}

NVSDK_NGX_Resource_VK resource(const VkHookImage &i, VkImageAspectFlags aspect, bool write) {
    const VkImageSubresourceRange range = {aspect, 0, 1, 0, 1};
    return NVSDK_NGX_Create_ImageView_Resource_VK((VkImageView) i.view, (VkImage) i.image, range, (VkFormat) i.format, i.width, i.height, write);
}

bool fail(const char *what, NVSDK_NGX_Result r) {
    snprintf(state, sizeof state, "%s (%08x). %s", what, (unsigned) r, ngx_result_text((uint32_t) r));
    return false;
}

bool prepare(VkCommandBuffer cmd, const DlssFrame &f) {
    const Shape s = {f.color.width, f.color.height, f.output.width, f.output.height, f.quality, f.preset};
    for (auto &o : old)   // every picture, so their video memory is free again after 8 of them
        if (o.handle && ++o.age > 8) NVSDK_NGX_VULKAN_ReleaseFeature(o.handle), o.handle = nullptr;
    if (feature && !memcmp(&s, &shape, sizeof s)) return true;
    if (feature) {
        int at = 0;
        while (at < OLD && old[at].handle) at++;
        if (at == OLD) {   // a window that is being pulled larger: the card may finish first
            const VkHookDevice *d = vk_hook_device();
            ((PFN_vkDeviceWaitIdle) d->device_proc(d->device, "vkDeviceWaitIdle"))((VkDevice) d->device);
            for (auto &o : old) NVSDK_NGX_VULKAN_ReleaseFeature(o.handle), o.handle = nullptr;
            at = 0;
        }
        old[at] = {feature, 0};
        feature = nullptr;
    }
    return make(cmd, s, &feature) && (shape = s, true);
}

bool make(VkCommandBuffer cmd, const Shape &s, NVSDK_NGX_Handle **out) {
    if (!parameters) {
        const NVSDK_NGX_Result r = NVSDK_NGX_VULKAN_AllocateParameters(&parameters);
        if (NVSDK_NGX_FAILED(r)) return fail("No parameters", r);
    }
    static const NVSDK_NGX_PerfQuality_Value q[] = {NVSDK_NGX_PerfQuality_Value_UltraPerformance, NVSDK_NGX_PerfQuality_Value_MaxPerf,
        NVSDK_NGX_PerfQuality_Value_Balanced, NVSDK_NGX_PerfQuality_Value_MaxQuality, NVSDK_NGX_PerfQuality_Value_DLAA};
    static const char *const hint[] = {NVSDK_NGX_Parameter_DLSS_Hint_Render_Preset_UltraPerformance, NVSDK_NGX_Parameter_DLSS_Hint_Render_Preset_Performance,
        NVSDK_NGX_Parameter_DLSS_Hint_Render_Preset_Balanced, NVSDK_NGX_Parameter_DLSS_Hint_Render_Preset_Quality, NVSDK_NGX_Parameter_DLSS_Hint_Render_Preset_DLAA};
    const int quality = s.quality < 0 || s.quality > NGX_DLAA ? NGX_DLAA : s.quality;
    parameters->Set(hint[quality], (unsigned) s.preset);
    NVSDK_NGX_DLSS_Create_Params c = {};
    c.Feature.InWidth = s.w, c.Feature.InHeight = s.h, c.Feature.InTargetWidth = s.out_w, c.Feature.InTargetHeight = s.out_h;
    c.Feature.InPerfQualityValue = q[quality];
    c.InFeatureCreateFlags = NVSDK_NGX_DLSS_Feature_Flags_IsHDR | NVSDK_NGX_DLSS_Feature_Flags_MVLowRes | NVSDK_NGX_DLSS_Feature_Flags_DepthInverted |
                             NVSDK_NGX_DLSS_Feature_Flags_AutoExposure;
    const NVSDK_NGX_Result r = NGX_VULKAN_CREATE_DLSS_EXT1((VkDevice) vk_hook_device()->device, cmd, 1, 1, out, parameters, &c);
    if (NVSDK_NGX_FAILED(r)) return *out = nullptr, fail("DLSS could not be made", r);
    return true;
}

void run(uint64_t command_buffer, int32_t values, void *) {
    const DlssFrame f = frames[(unsigned) values % KEEP];
    const VkCommandBuffer cmd = (VkCommandBuffer) command_buffer;
    if (!prepare(cmd, f)) return;
    NVSDK_NGX_Resource_VK color = resource(f.color, VK_IMAGE_ASPECT_COLOR_BIT, false), depth = resource(f.depth, VK_IMAGE_ASPECT_COLOR_BIT, false);
    NVSDK_NGX_Resource_VK motion = resource(f.motion, VK_IMAGE_ASPECT_COLOR_BIT, false), output = resource(f.output, VK_IMAGE_ASPECT_COLOR_BIT, true);
    NVSDK_NGX_VK_DLSS_Eval_Params e = {};
    e.Feature.pInColor = &color, e.Feature.pInOutput = &output, e.pInDepth = &depth, e.pInMotionVectors = &motion;
    e.InJitterOffsetX = f.jitter_x, e.InJitterOffsetY = f.jitter_y;
    e.InRenderSubrectDimensions = {f.color.width, f.color.height};
    e.InReset = f.reset, e.InMVScaleX = f.motion_scale_x, e.InMVScaleY = f.motion_scale_y;
    e.InPreExposure = 1, e.InExposureScale = 1, e.InFrameTimeDeltaInMsec = f.frame_ms;
    const NVSDK_NGX_Result r = NGX_VULKAN_EVALUATE_DLSS_EXT(cmd, feature, parameters, &e);
    if (NVSDK_NGX_FAILED(r)) fail("DLSS did not run", r);
    else state[0] = 0, runs++;
}
}  // namespace

static void start_using() {
    if (!registered && !ngx_why_not(NGX_SUPER_RESOLUTION)[0]) {
        vk_hook_slot(VK_SLOT_DLSS, run, nullptr);
        ngx_on_shutdown(end, nullptr);
        registered = true;
    }
}
bool dlss_prepare(uint32_t w, uint32_t h, uint32_t out_w, uint32_t out_h, int quality, int preset) {
    if (feature || early.step == 2) return true;
    if (early.step == 0) {
        if (ngx_why_not(NGX_SUPER_RESOLUTION)[0]) return true;
        start_using();   // from now on end() waits for the thread
        early.shape = {w, h, out_w, out_h, quality, preset};
        early.step = (early.thread = CreateThread(nullptr, 8 << 20, early_work, nullptr, 0, nullptr)) ? 1 : 2;
        return early.step == 2;
    }
    if (WaitForSingleObject(early.thread, 0) != WAIT_OBJECT_0) return false;
    early.step = 2;
    if (early.made && early.cmd) {   // the card gets what the library wrote down. Once, and short
        const VkHookDevice *d = vk_hook_device();
        const VkSubmitInfo i = {VK_STRUCTURE_TYPE_SUBMIT_INFO, nullptr, 0, nullptr, nullptr, 1, &early.cmd, 0, nullptr};
        const auto submit = device_call<PFN_vkQueueSubmit>("vkQueueSubmit");
        const auto idle = device_call<PFN_vkQueueWaitIdle>("vkQueueWaitIdle");
        if (submit && idle && submit((VkQueue) d->queue, 1, &i, VK_NULL_HANDLE) == VK_SUCCESS && idle((VkQueue) d->queue) == VK_SUCCESS)
            feature = early.made, shape = early.shape, state[0] = 0;
        else NVSDK_NGX_VULKAN_ReleaseFeature(early.made);
    } else if (early.made) NVSDK_NGX_VULKAN_ReleaseFeature(early.made);
    early.made = nullptr;
    early_end();
    return true;
}
int dlss_values(const DlssFrame *f) {
    start_using();
    number = (number + 1) & 0xffff;
    frames[number % KEEP] = *f;
    return number;
}
const char *dlss_state(void) { return state; }
int dlss_runs(void) { return runs; }
