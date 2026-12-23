// See neural.h.
#define WIN32_LEAN_AND_MEAN
#define VK_NO_PROTOTYPES
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <vulkan/vulkan.h>
#include <nvsdk_ngx_vk.h>
#include <nvsdk_ngx_helpers_vk.h>
#include "neural.h"
#include "ngx_start.h"
#if __has_include(<nvsdk_ngx_helpers_dlssnr_vk.h>)
#include <nvsdk_ngx_helpers_dlssnr_vk.h>

namespace {
enum { KEEP = 16 };
DlssFrame frames[KEEP];
int number, runs;
char state[200] = "It has not run yet.";
NVSDK_NGX_Parameter *parameters;
NVSDK_NGX_Handle *feature;
uint32_t width, height;
bool registered, broken;

void end(void *) {
    if (feature) NVSDK_NGX_VULKAN_ReleaseFeature(feature);
    if (parameters) NVSDK_NGX_VULKAN_DestroyParameters(parameters);
    feature = nullptr, parameters = nullptr, registered = broken = false, width = height = 0;
    vk_hook_slot(VK_SLOT_NEURAL, nullptr, nullptr);
}

NVSDK_NGX_Resource_VK resource(const VkHookImage &i, bool write) {
    const VkImageSubresourceRange range = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    return NVSDK_NGX_Create_ImageView_Resource_VK((VkImageView) i.view, (VkImage) i.image, range, (VkFormat) i.format, i.width, i.height, write);
}

void fail(const char *what, NVSDK_NGX_Result r) { snprintf(state, sizeof state, "%s (%08x). %s", what, (unsigned) r, ngx_result_text((uint32_t) r)); }

void run(uint64_t command_buffer, int32_t values, void *) {
    const DlssFrame f = frames[(unsigned) values % KEEP];
    const VkCommandBuffer cmd = (VkCommandBuffer) command_buffer;
    if (feature && (width != f.output.width || height != f.output.height)) {
        // Another window size: rare, so the card may finish first
        const VkHookDevice *d = vk_hook_device();
        ((PFN_vkDeviceWaitIdle) d->device_proc(d->device, "vkDeviceWaitIdle"))((VkDevice) d->device);
        NVSDK_NGX_VULKAN_ReleaseFeature(feature);
        feature = nullptr, broken = false;
    }
    if (broken) return;
    if (!feature) {
        NVSDK_NGX_Result r = parameters ? NVSDK_NGX_Result_Success : NVSDK_NGX_VULKAN_GetCapabilityParameters(&parameters);
        NVSDK_NGX_DLSSNR_Create_Params c = {f.output.width, f.output.height};
        if (NVSDK_NGX_SUCCEED(r)) r = NGX_VULKAN_CREATE_DLSSNR_EXT1((VkDevice) vk_hook_device()->device, cmd, 1, 1, &feature, parameters, &c);
        if (NVSDK_NGX_FAILED(r)) return feature = nullptr, broken = true, fail("Neural rendering could not start", r);
        width = f.output.width, height = f.output.height;
    }
    NVSDK_NGX_Resource_VK color = resource(f.color, false), depth = resource(f.depth, false), motion = resource(f.motion, false), output = resource(f.output, true);
    NVSDK_NGX_VK_DLSSNR_Eval_Params e = {};
    e.pInColor = &color, e.pInOutput = &output, e.pInMVec = &motion, e.pInDepth = &depth;
    e.InLocalStructureStrength = 0.7f, e.InLocalToneStrength = 0.3f, e.InSkinStructureStrength = 0.5f;
    e.InStyle = (unsigned) f.preset, e.InUseAutoMask = 1, e.InReset = f.reset, e.InDepthInverted = 1, e.InEnabled = 1, e.InIntensity = 1;
    e.InMVecScaleX = f.motion_scale_x, e.InMVecScaleY = f.motion_scale_y;
    e.InColorSubrectSize = {f.color.width, f.color.height}, e.InOutputSubrectSize = {f.output.width, f.output.height};
    e.InMVecSubrectSize = {f.motion.width, f.motion.height}, e.InDepthSubrectSize = {f.depth.width, f.depth.height};
    const NVSDK_NGX_Result r = NGX_VULKAN_EVALUATE_DLSSNR_EXT(cmd, feature, parameters, &e);
    if (NVSDK_NGX_FAILED(r)) broken = true, fail("Neural rendering did not run", r);
    else state[0] = 0, runs++;
}
}  // namespace

int neural_values(const DlssFrame *f) {
    if (!registered && !ngx_why_not(NGX_NEURAL_RENDERING)[0]) {
        vk_hook_slot(VK_SLOT_NEURAL, run, nullptr);
        ngx_on_shutdown(end, nullptr);
        registered = true;
    }
    number = (number + 1) & 0xffff;
    frames[number % KEEP] = *f;
    return number;
}
const char *neural_state(void) { return state; }
int neural_runs(void) { return runs; }
#else
int neural_values(const DlssFrame *) { return 0; }
const char *neural_state(void) { return "Not in this build."; }
int neural_runs(void) { return 0; }
#endif
