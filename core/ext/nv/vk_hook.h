// Native work inside the engine's own frame, for features that RenderingDevice does not offer: NVIDIA NGX (DLSS Super
// Resolution, DLAA, Ray Reconstruction, neural rendering) and Reflex on Vulkan.
//
// The layer is layer/vk_layer.cpp (nsmb_vk_layer.dll). vk_hook.cpp is the other end: every extension that uses this header
// compiles it in, and all of them talk to the same layer.
//
// How it works
//   A small Vulkan layer of our own (vk_layer.cpp, its own DLL) sits between the engine and the driver. It is switched on
//   for this program only, with the Vulkan loader's documented variables (VK_ADD_LAYER_PATH, VK_INSTANCE_LAYERS), before
//   the engine creates its instance. Nothing of the engine is patched. Without the layer every call here answers "not
//   available" and the game runs as always.
//   The layer adds device extensions, but only those the driver offers.
//
// A slot: native work at an exact place of the frame
//   1. In C++ once:           vk_hook_slot(SLOT, function, user);
//   2. In GDScript per frame: values for this call through the extension (they do not fit into a push constant), then an
//      ordinary compute list with the placeholder shader res://scripts/core/gfx/shaders/slot.glsl:
//          set 0, binding 0..7   sampler2D  inputs (unused ones: any texture)
//          set 0, binding 8      image2D    output, rgba16f
//          push constant         4 ints: VK_HOOK_MAGIC, slot, number of the values, 0
//      dispatched as 1 x 1 x 1.
//   3. The layer recognises that dispatch and calls the function with the engine's VkCommandBuffer instead. All inputs are
//      in SHADER_READ_ONLY_OPTIMAL and the output is in GENERAL then, because RenderingDevice made it so for the shader.
//      The function may bind what it likes: the engine binds everything again for its next compute list.
//      It must leave the images in the layouts it found them in.
//   The images' native handles: RenderingDevice.get_driver_resource(DRIVER_RESOURCE_TEXTURE / _VIEW, rid, 0) in GDScript.
#pragma once
#include <stdint.h>

enum : uint32_t { VK_HOOK_MAGIC = 0x4d42534e };  // "NSBM"
enum : uint32_t {                                 // who owns which slot
    VK_SLOT_DLSS = 1,        // nv: Super Resolution and DLAA
    VK_SLOT_NEURAL = 2,      // nv: neural rendering
    VK_SLOT_RECONSTRUCT = 3, // rtx: Ray Reconstruction
    VK_SLOTS = 8,
};

// Handles as plain numbers, so users of this header need no Vulkan headers.
struct VkHookDevice {
    uint64_t instance, physical_device, device;   // VkInstance, VkPhysicalDevice, VkDevice, as the program sees them
    uint64_t queue;                               // the engine's main queue
    uint32_t queue_family;
    void *(*instance_proc)(uint64_t instance, const char *name);
    void *(*device_proc)(uint64_t device, const char *name);
};
struct VkHookImage {
    uint64_t image, view;    // VkImage, VkImageView
    uint32_t format;         // VkFormat
    uint32_t width, height;
};

typedef void (*VkHookCall)(uint64_t command_buffer, int32_t values, void *user);

// Before the engine creates its Vulkan instance: switches the layer on for this process. folder: where the layer's DLL is.
// False when it is too late or the file is missing.
bool vk_hook_install(const wchar_t *folder);
bool vk_hook_ready(void);                 // the layer is in place and the device exists
const char *vk_hook_why(void);            // plain English when it is not
const VkHookDevice *vk_hook_device(void);  // NULL when not ready
void vk_hook_slot(uint32_t slot, VkHookCall call, void *user);
bool vk_hook_has(const char *device_extension);

// ---------------------------------------------------------------- the window's pictures (low_delay.cpp)
uint64_t vk_hook_swapchain(void);         // VkSwapchainKHR of the engine's window, 0 = none
// Called directly before and after the engine shows a picture, on the engine's thread. Returns the number that the picture
// gets for the driver (VK_KHR_present_id), 0 = none.
typedef uint64_t (*VkHookPresent)(bool before, void *user);
void vk_hook_present(VkHookPresent call, void *user);

// ---------------------------------------------------------------- between the layer and vk_hook.cpp
struct VkHookTable {
    uint32_t version;                     // VK_HOOK_VERSION
    const VkHookDevice *(*device)(void);
    void (*slot)(uint32_t slot, VkHookCall call, void *user);
    bool (*has)(const char *extension);
    uint64_t (*swapchain)(void);
    void (*present)(VkHookPresent call, void *user);
};
enum : uint32_t { VK_HOOK_VERSION = 1 };

// ---------------------------------------------------------------- NGX, started once for all users (ngx_start.cpp)
// The library files come from core/ext/nv/fetch.py and lie beside the program. They are never in the repository.
enum NgxFeature { NGX_SUPER_RESOLUTION, NGX_RAY_RECONSTRUCTION, NGX_NEURAL_RENDERING, NGX_FEATURES };
enum NgxQuality { NGX_ULTRA_PERFORMANCE, NGX_PERFORMANCE, NGX_BALANCED, NGX_QUALITY, NGX_DLAA };

// Starts NGX when it is asked for the first time. "" = can be used, else why not, in plain English for the options screen.
const char *ngx_why_not(NgxFeature feature);
// NVSDK_NGX_Parameter * of the driver's capabilities, NULL when NGX is not running. Do not destroy it.
void *ngx_parameters(void);
// Best render size for a target size. Returns false when the feature does not say.
bool ngx_render_size(NgxFeature feature, NgxQuality quality, uint32_t target_w, uint32_t target_h, uint32_t *render_w, uint32_t *render_h);
// Destroy your features here: called before the device goes away.
void ngx_on_shutdown(void (*call)(void *), void *user);
