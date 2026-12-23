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

void end(void *) {
    if (feature) NVSDK_NGX_VULKAN_ReleaseFeature(feature);
    for (auto &o : old) if (o.handle) NVSDK_NGX_VULKAN_ReleaseFeature(o.handle);
    if (parameters) NVSDK_NGX_VULKAN_DestroyParameters(parameters);
    feature = nullptr, parameters = nullptr, registered = false;
    memset(old, 0, sizeof old), memset(&shape, 0, sizeof shape);
    vk_hook_slot(VK_SLOT_DLSS, nullptr, nullptr);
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
    if (feature && !memcmp(&s, &shape, sizeof s)) return true;
    for (auto &o : old)
        if (o.handle && ++o.age > 8) NVSDK_NGX_VULKAN_ReleaseFeature(o.handle), o.handle = nullptr;
    if (feature) {
        int at = 0;
        while (at < OLD && old[at].handle) at++;
        if (at == OLD) return snprintf(state, sizeof state, "The size changes too often."), false;
        old[at] = {feature, 0};
        feature = nullptr;
    }
    if (!parameters) {
        const NVSDK_NGX_Result r = NVSDK_NGX_VULKAN_AllocateParameters(&parameters);
        if (NVSDK_NGX_FAILED(r)) return fail("No parameters", r);
    }
    static const NVSDK_NGX_PerfQuality_Value q[] = {NVSDK_NGX_PerfQuality_Value_UltraPerformance, NVSDK_NGX_PerfQuality_Value_MaxPerf,
        NVSDK_NGX_PerfQuality_Value_Balanced, NVSDK_NGX_PerfQuality_Value_MaxQuality, NVSDK_NGX_PerfQuality_Value_DLAA};
    static const char *const hint[] = {NVSDK_NGX_Parameter_DLSS_Hint_Render_Preset_UltraPerformance, NVSDK_NGX_Parameter_DLSS_Hint_Render_Preset_Performance,
        NVSDK_NGX_Parameter_DLSS_Hint_Render_Preset_Balanced, NVSDK_NGX_Parameter_DLSS_Hint_Render_Preset_Quality, NVSDK_NGX_Parameter_DLSS_Hint_Render_Preset_DLAA};
    const int quality = f.quality < 0 || f.quality > NGX_DLAA ? NGX_DLAA : f.quality;
    parameters->Set(hint[quality], (unsigned) f.preset);
    NVSDK_NGX_DLSS_Create_Params c = {};
    c.Feature.InWidth = s.w, c.Feature.InHeight = s.h, c.Feature.InTargetWidth = s.out_w, c.Feature.InTargetHeight = s.out_h;
    c.Feature.InPerfQualityValue = q[quality];
    c.InFeatureCreateFlags = NVSDK_NGX_DLSS_Feature_Flags_IsHDR | NVSDK_NGX_DLSS_Feature_Flags_MVLowRes | NVSDK_NGX_DLSS_Feature_Flags_DepthInverted |
                             NVSDK_NGX_DLSS_Feature_Flags_AutoExposure;
    const NVSDK_NGX_Result r = NGX_VULKAN_CREATE_DLSS_EXT1((VkDevice) vk_hook_device()->device, cmd, 1, 1, &feature, parameters, &c);
    if (NVSDK_NGX_FAILED(r)) return feature = nullptr, fail("DLSS could not be made", r);
    shape = s;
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

int dlss_values(const DlssFrame *f) {
    if (!registered && !ngx_why_not(NGX_SUPER_RESOLUTION)[0]) {
        vk_hook_slot(VK_SLOT_DLSS, run, nullptr);
        ngx_on_shutdown(end, nullptr);
        registered = true;
    }
    number = (number + 1) & 0xffff;
    frames[number % KEEP] = *f;
    return number;
}
const char *dlss_state(void) { return state; }
int dlss_runs(void) { return runs; }
