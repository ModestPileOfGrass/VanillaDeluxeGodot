// Starts NVIDIA's NGX once for all of its users, see vk_hook.h.
#define WIN32_LEAN_AND_MEAN
#define VK_NO_PROTOTYPES
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <vulkan/vulkan.h>
#include <nvsdk_ngx_vk.h>
#include <nvsdk_ngx_defs_vk.h>
#include <nvsdk_ngx_helpers.h>
#include <nvsdk_ngx_params.h>
#include "ngx_start.h"

namespace {
// NGX wants an own number for every program that is not registered with NVIDIA.
const char PROJECT[] = "5c1f3a52-7d0e-4b7a-9a86-2f6d4e0b91c7";

wchar_t libraries[1024], data_folder[1024];
bool tried, running;
char why_start[256];
NVSDK_NGX_Parameter *capabilities;
struct { void (*call)(void *); void *user; } at_end[8];
int ends;

const char *text(NVSDK_NGX_Result r) {
    switch (r) {
        case NVSDK_NGX_Result_FAIL_FeatureNotSupported: return "This graphics card does not support it.";
        case NVSDK_NGX_Result_FAIL_PlatformError: return "The system does not allow it.";
        case NVSDK_NGX_Result_FAIL_OutOfDate: return "The NVIDIA graphics driver is too old.";
        case NVSDK_NGX_Result_FAIL_OutOfGPUMemory: return "Not enough video memory is free.";
        case NVSDK_NGX_Result_FAIL_UnableToInitializeFeature: return "NVIDIA's library file for it is missing.";
        case NVSDK_NGX_Result_FAIL_Denied: return "NVIDIA does not allow it for this program.";
        default: return nullptr;
    }
}

CRITICAL_SECTION lock;   // the first one who asks waits until a start that is under way has ended
const bool lock_there = (InitializeCriticalSection(&lock), true);
HANDLE thread;
bool start_now();
bool start() {
    EnterCriticalSection(&lock);
    const bool r = start_now();
    LeaveCriticalSection(&lock);
    return r;
}
bool start_now() {
    if (tried) return running;
    tried = true;
    const VkHookDevice *d = vk_hook_device();
    if (!d) return snprintf(why_start, sizeof why_start, "%s", vk_hook_why()), false;
    if (!vk_hook_has("VK_NVX_binary_import") || !vk_hook_has("VK_NVX_image_view_handle"))
        return snprintf(why_start, sizeof why_start, "Needs a GeForce RTX card."), false;
    const wchar_t *paths[] = {libraries, data_folder};
    NVSDK_NGX_FeatureCommonInfo info = {};
    info.PathListInfo.Path = paths, info.PathListInfo.Length = libraries[0] ? 2 : 0;
    info.LoggingInfo.MinimumLoggingLevel = NVSDK_NGX_LOGGING_LEVEL_OFF;
    const NVSDK_NGX_Result r = NVSDK_NGX_VULKAN_Init_with_ProjectID(PROJECT, NVSDK_NGX_ENGINE_TYPE_CUSTOM, "4.8", data_folder,
        (VkInstance) d->instance, (VkPhysicalDevice) d->physical_device, (VkDevice) d->device,
        (PFN_vkGetInstanceProcAddr) GetProcAddress(GetModuleHandleW(L"vulkan-1.dll"), "vkGetInstanceProcAddr"),
        (PFN_vkGetDeviceProcAddr) GetProcAddress(GetModuleHandleW(L"vulkan-1.dll"), "vkGetDeviceProcAddr"), &info);
    if (NVSDK_NGX_FAILED(r)) {
        const char *t = text(r);
        t ? snprintf(why_start, sizeof why_start, "%s", t) : snprintf(why_start, sizeof why_start, "NVIDIA's software did not start (%08x).", (unsigned) r);
        return false;
    }
    if (NVSDK_NGX_FAILED(NVSDK_NGX_VULKAN_GetCapabilityParameters(&capabilities)) || !capabilities)
        return snprintf(why_start, sizeof why_start, "NVIDIA's software did not say what this card can do."), false;
    return running = true;
}

const struct { const char *available, *result, *driver, *major, *minor; } NAMES[NGX_FEATURES] = {
    {NVSDK_NGX_Parameter_SuperSampling_Available, NVSDK_NGX_Parameter_SuperSampling_FeatureInitResult,
     NVSDK_NGX_Parameter_SuperSampling_NeedsUpdatedDriver, NVSDK_NGX_Parameter_SuperSampling_MinDriverVersionMajor, NVSDK_NGX_Parameter_SuperSampling_MinDriverVersionMinor},
    {"SuperSamplingDenoising.Available", "SuperSamplingDenoising.FeatureInitResult", "SuperSamplingDenoising.NeedsUpdatedDriver",
     "SuperSamplingDenoising.MinDriverVersionMajor", "SuperSamplingDenoising.MinDriverVersionMinor"},
    {"DLSSNR.Available", "DLSSNR.FeatureInitResult", "DLSSNR.NeedsUpdatedDriver", "DLSSNR.MinDriverVersionMajor", "DLSSNR.MinDriverVersionMinor"},
};
char why_feature[NGX_FEATURES][256];
}  // namespace

void ngx_folders(const wchar_t *library_folder, const wchar_t *data) {
    wcsncpy(libraries, library_folder, 1023);
    wcsncpy(data_folder, data, 1023);
}

const char *ngx_result_text(uint32_t result) {
    const char *t = text((NVSDK_NGX_Result) result);
    return t ? t : "";
}

const char *ngx_why_not(NgxFeature f) {
    if (f < 0 || f >= NGX_FEATURES) return "Unknown feature.";
    if (!start()) return why_start;
    if (!NAMES[f].available) return "Not built in yet.";
    char *out = why_feature[f];
    int yes = 0, old = 0, result = 0;
    capabilities->Get(NAMES[f].available, &yes);
    if (yes) return "";
    capabilities->Get(NAMES[f].driver, &old);
    if (old) {
        unsigned major = 0, minor = 0;
        capabilities->Get(NAMES[f].major, &major), capabilities->Get(NAMES[f].minor, &minor);
        snprintf(out, 256, "Needs NVIDIA driver %u.%02u or newer.", major, minor);
        return out;
    }
    capabilities->Get(NAMES[f].result, &result);
    const char *t = text((NVSDK_NGX_Result) result);
    if (t) snprintf(out, 256, "%s", t);
    else snprintf(out, 256, "This graphics card does not support it (%08x).", (unsigned) result);
    return out;
}

void ngx_begin(void) {
    if (thread || tried) return;
    thread = CreateThread(nullptr, 8 << 20, [](void *) -> DWORD { return start(), 0; }, nullptr, 0, nullptr);
}

bool ngx_starting(void) { return thread && WaitForSingleObject(thread, 0) == WAIT_TIMEOUT; }

void *ngx_parameters(void) { return start() ? capabilities : nullptr; }

bool ngx_render_size(NgxFeature f, NgxQuality quality, uint32_t w, uint32_t h, uint32_t *rw, uint32_t *rh) {
    *rw = w, *rh = h;
    if (quality == NGX_DLAA) return true;
    static const NVSDK_NGX_PerfQuality_Value q[] = {NVSDK_NGX_PerfQuality_Value_UltraPerformance, NVSDK_NGX_PerfQuality_Value_MaxPerf,
                                                     NVSDK_NGX_PerfQuality_Value_Balanced, NVSDK_NGX_PerfQuality_Value_MaxQuality};
    if (!start() || quality < 0 || quality > NGX_QUALITY) return false;
    void *ask = nullptr;
    capabilities->Get(f == NGX_RAY_RECONSTRUCTION ? "DLSSDOptimalSettingsCallback" : NVSDK_NGX_Parameter_DLSSOptimalSettingsCallback, &ask);
    if (!ask) return false;
    capabilities->Set(NVSDK_NGX_Parameter_Width, w), capabilities->Set(NVSDK_NGX_Parameter_Height, h);
    capabilities->Set(NVSDK_NGX_Parameter_PerfQualityValue, (int) q[quality]), capabilities->Set(NVSDK_NGX_Parameter_RTXValue, 0);
    if (NVSDK_NGX_FAILED(((PFN_NVSDK_NGX_DLSS_GetOptimalSettingsCallback) ask)(capabilities))) return false;
    capabilities->Get(NVSDK_NGX_Parameter_OutWidth, rw), capabilities->Get(NVSDK_NGX_Parameter_OutHeight, rh);
    return *rw > 0 && *rh > 0;
}

void ngx_on_shutdown(void (*call)(void *), void *user) { if (ends < 8) at_end[ends++] = {call, user}; }

void ngx_shutdown(void) {
    if (thread) WaitForSingleObject(thread, INFINITE), CloseHandle(thread), thread = nullptr;
    if (running) {
        const VkHookDevice *d = vk_hook_device();
        if (d) {
            if (const auto idle = (PFN_vkDeviceWaitIdle) d->device_proc(d->device, "vkDeviceWaitIdle")) idle((VkDevice) d->device);
            for (int i = 0; i < ends; i++) at_end[i].call(at_end[i].user);
            NVSDK_NGX_VULKAN_DestroyParameters(capabilities);
            NVSDK_NGX_VULKAN_Shutdown1((VkDevice) d->device);
        }
    }
    running = tried = false, capabilities = nullptr, ends = 0;
}
