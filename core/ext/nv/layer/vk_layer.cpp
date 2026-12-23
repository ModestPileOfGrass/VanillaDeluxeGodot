// The Vulkan layer of vk_hook.h. An ordinary explicit layer as described in the Vulkan loader's documentation: the loader
// finds it through VK_ADD_LAYER_PATH and VK_INSTANCE_LAYERS, which vk_hook_install() sets for this process alone.
//
// It passes everything on. It only
//   - adds device extensions from the list below, if the driver has them,
//   - replaces the one dispatch of a slot's placeholder shader with a call to the slot's function,
//   - tells about the window's swapchain and gives every shown picture a number (for Reflex).
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include <vulkan/vulkan.h>
#include <vulkan/vk_layer.h>
#include <stdlib.h>
#include <string.h>
#include "../vk_hook.h"

namespace {

// Asked for by NGX (DLSS and its relatives) and by Reflex.
const char *const WANTED[] = {
    "VK_NVX_binary_import", "VK_NVX_image_view_handle", "VK_KHR_push_descriptor", "VK_KHR_buffer_device_address",
    "VK_KHR_present_id", "VK_NV_low_latency2",
};
enum { WANTED_COUNT = sizeof WANTED / sizeof *WANTED, MAX_NAMES = 128 };

struct {
    PFN_vkGetInstanceProcAddr gipa;
    PFN_vkGetDeviceProcAddr gdpa;
    PFN_vkDestroyInstance destroy_instance;
    PFN_vkDestroyDevice destroy_device;
    PFN_vkGetDeviceQueue get_queue;
    PFN_vkCmdPushConstants push;
    PFN_vkCmdDispatch dispatch;
    PFN_vkCreateSwapchainKHR create_swapchain;
    PFN_vkDestroySwapchainKHR destroy_swapchain;
    PFN_vkQueuePresentKHR present;
} next;

VkHookDevice device;
bool ready, latency, present_id;
char enabled[WANTED_COUNT];
struct { VkHookCall call; void *user; } slots[VK_SLOTS];
VkSwapchainKHR swapchain;
VkHookPresent present_call;
void *present_user;

// Set by the push constants of a placeholder, used by the dispatch that follows on the same thread.
thread_local struct { VkCommandBuffer cmd; uint32_t slot; int32_t values; } waiting;

template <class T> const T *find(const void *chain, VkStructureType type) {
    for (const VkBaseInStructure *p = (const VkBaseInStructure *) chain; p; p = p->pNext)
        if (p->sType == type) return (const T *) p;
    return nullptr;
}

// ---------------------------------------------------------------- device functions
VKAPI_ATTR void VKAPI_CALL push_constants(VkCommandBuffer cmd, VkPipelineLayout layout, VkShaderStageFlags stages, uint32_t offset,
                                          uint32_t size, const void *data) {
    const uint32_t *v = (const uint32_t *) data;
    if (offset == 0 && size == 16 && v[0] == VK_HOOK_MAGIC && v[1] < VK_SLOTS) waiting = {cmd, v[1], (int32_t) v[2]};
    next.push(cmd, layout, stages, offset, size, data);
}

VKAPI_ATTR void VKAPI_CALL dispatch(VkCommandBuffer cmd, uint32_t x, uint32_t y, uint32_t z) {
    if (waiting.cmd == cmd) {
        const auto w = waiting;
        waiting = {};
        if (slots[w.slot].call) return slots[w.slot].call((uint64_t) cmd, w.values, slots[w.slot].user);
    }
    next.dispatch(cmd, x, y, z);
}

VKAPI_ATTR void VKAPI_CALL get_queue(VkDevice d, uint32_t family, uint32_t index, VkQueue *out) {
    next.get_queue(d, family, index, out);
    // The engine's main queue is of the first family that can draw
    if (!device.queue && index == 0 && family == device.queue_family) device.queue = (uint64_t) *out;
}

VKAPI_ATTR VkResult VKAPI_CALL create_swapchain(VkDevice d, const VkSwapchainCreateInfoKHR *info, const VkAllocationCallbacks *a,
                                                VkSwapchainKHR *out) {
    VkSwapchainCreateInfoKHR mine = *info;
    VkSwapchainLatencyCreateInfoNV low = {VK_STRUCTURE_TYPE_SWAPCHAIN_LATENCY_CREATE_INFO_NV, info->pNext, VK_TRUE};
    if (latency && !find<VkSwapchainLatencyCreateInfoNV>(info->pNext, VK_STRUCTURE_TYPE_SWAPCHAIN_LATENCY_CREATE_INFO_NV)) mine.pNext = &low;
    const VkResult r = next.create_swapchain(d, &mine, a, out);
    if (r == VK_SUCCESS) swapchain = *out;
    return r;
}

VKAPI_ATTR void VKAPI_CALL destroy_swapchain(VkDevice d, VkSwapchainKHR s, const VkAllocationCallbacks *a) {
    if (s == swapchain) swapchain = VK_NULL_HANDLE;
    next.destroy_swapchain(d, s, a);
}

VKAPI_ATTR VkResult VKAPI_CALL queue_present(VkQueue q, const VkPresentInfoKHR *info) {
    if (!present_call || info->swapchainCount != 1 || info->pSwapchains[0] != swapchain) return next.present(q, info);
    const uint64_t number = present_call(true, present_user);
    VkPresentInfoKHR mine = *info;
    VkPresentIdKHR id = {VK_STRUCTURE_TYPE_PRESENT_ID_KHR, info->pNext, 1, &number};
    if (present_id && number && !find<VkPresentIdKHR>(info->pNext, VK_STRUCTURE_TYPE_PRESENT_ID_KHR)) mine.pNext = &id;
    const VkResult r = next.present(q, &mine);
    present_call(false, present_user);
    return r;
}

VKAPI_ATTR void VKAPI_CALL destroy_device(VkDevice d, const VkAllocationCallbacks *a) {
    if ((uint64_t) d == device.device) {
        ready = latency = present_id = false;
        swapchain = VK_NULL_HANDLE;
        present_call = nullptr;
        memset(slots, 0, sizeof slots);
        device.device = device.queue = 0;
    }
    next.destroy_device(d, a);
}

// ---------------------------------------------------------------- creating the device
VKAPI_ATTR VkResult VKAPI_CALL create_device(VkPhysicalDevice physical, const VkDeviceCreateInfo *info, const VkAllocationCallbacks *a,
                                             VkDevice *out) {
    VkLayerDeviceCreateInfo *link = (VkLayerDeviceCreateInfo *) info->pNext;
    while (link && !(link->sType == VK_STRUCTURE_TYPE_LOADER_DEVICE_CREATE_INFO && link->function == VK_LAYER_LINK_INFO))
        link = (VkLayerDeviceCreateInfo *) link->pNext;
    if (!link) return VK_ERROR_INITIALIZATION_FAILED;
    const PFN_vkGetInstanceProcAddr gipa = link->u.pLayerInfo->pfnNextGetInstanceProcAddr;
    const PFN_vkGetDeviceProcAddr gdpa = link->u.pLayerInfo->pfnNextGetDeviceProcAddr;
    link->u.pLayerInfo = link->u.pLayerInfo->pNext;
    const VkInstance instance = (VkInstance) device.instance;
    const PFN_vkCreateDevice create = (PFN_vkCreateDevice) gipa(instance, "vkCreateDevice");
    if (!create) return VK_ERROR_INITIALIZATION_FAILED;

    // What the driver has
    static VkExtensionProperties have[1024];
    uint32_t count = 1024;
    const auto list = (PFN_vkEnumerateDeviceExtensionProperties) gipa(instance, "vkEnumerateDeviceExtensionProperties");
    if (!list || list(physical, nullptr, &count, have) < 0) count = 0;
    VkPhysicalDevicePresentIdFeaturesKHR can_number = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_FEATURES_KHR, nullptr, VK_FALSE};
    VkPhysicalDeviceFeatures2 features = {};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, features.pNext = &can_number;
    if (const auto ask = (PFN_vkGetPhysicalDeviceFeatures2) gipa(instance, "vkGetPhysicalDeviceFeatures2")) ask(physical, &features);

    const char *names[MAX_NAMES];
    uint32_t n = 0;
    for (uint32_t i = 0; i < info->enabledExtensionCount && n < MAX_NAMES; i++) names[n++] = info->ppEnabledExtensionNames[i];
    memset(enabled, 0, sizeof enabled);
    for (int w = 0; w < WANTED_COUNT; w++) {
        bool there = false, there_already = false;
        for (uint32_t i = 0; i < count; i++) there |= !strcmp(have[i].extensionName, WANTED[w]);
        for (uint32_t i = 0; i < n; i++) there_already |= !strcmp(names[i], WANTED[w]);
        if (!strcmp(WANTED[w], "VK_KHR_present_id")) there &= can_number.presentId == VK_TRUE;
        if (!strcmp(WANTED[w], "VK_NV_low_latency2")) there &= can_number.presentId == VK_TRUE;  // needs the numbers
        if (there && !there_already && n < MAX_NAMES) names[n++] = WANTED[w];
        enabled[w] = there || there_already;
    }
    VkDeviceCreateInfo mine = *info;
    mine.enabledExtensionCount = n, mine.ppEnabledExtensionNames = names;
    VkPhysicalDevicePresentIdFeaturesKHR number = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_FEATURES_KHR, (void *) info->pNext, VK_TRUE};
    const bool want_number = can_number.presentId && !find<VkBaseInStructure>(info->pNext, VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_FEATURES_KHR);
    if (want_number) mine.pNext = &number;
    VkResult r = create(physical, &mine, a, out);
    if (r != VK_SUCCESS) {  // never make the game fail: the way the engine wanted it
        memset(enabled, 0, sizeof enabled);
        r = create(physical, info, a, out);
        if (r != VK_SUCCESS) return r;
    }

    next.gdpa = gdpa;
#define LOAD(field, name) next.field = (decltype(next.field)) gdpa(*out, name)
    LOAD(destroy_device, "vkDestroyDevice");
    LOAD(get_queue, "vkGetDeviceQueue");
    LOAD(push, "vkCmdPushConstants");
    LOAD(dispatch, "vkCmdDispatch");
    LOAD(create_swapchain, "vkCreateSwapchainKHR");
    LOAD(destroy_swapchain, "vkDestroySwapchainKHR");
    LOAD(present, "vkQueuePresentKHR");
#undef LOAD
    device.physical_device = (uint64_t) physical, device.device = (uint64_t) *out, device.queue = 0;
    device.queue_family = 0;
    if (const auto families = (PFN_vkGetPhysicalDeviceQueueFamilyProperties) gipa(instance, "vkGetPhysicalDeviceQueueFamilyProperties")) {
        VkQueueFamilyProperties p[32];
        uint32_t m = 32;
        families(physical, &m, p);
        for (uint32_t i = 0; i < m; i++)
            if (p[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) { device.queue_family = i; break; }
    }
    for (int w = 0; w < WANTED_COUNT; w++) {
        if (!strcmp(WANTED[w], "VK_NV_low_latency2")) latency = enabled[w];
        if (!strcmp(WANTED[w], "VK_KHR_present_id")) present_id = enabled[w];
    }
    ready = true;
    return VK_SUCCESS;
}

VKAPI_ATTR VkResult VKAPI_CALL create_instance(const VkInstanceCreateInfo *info, const VkAllocationCallbacks *a, VkInstance *out) {
    VkLayerInstanceCreateInfo *link = (VkLayerInstanceCreateInfo *) info->pNext;
    while (link && !(link->sType == VK_STRUCTURE_TYPE_LOADER_INSTANCE_CREATE_INFO && link->function == VK_LAYER_LINK_INFO))
        link = (VkLayerInstanceCreateInfo *) link->pNext;
    if (!link) return VK_ERROR_INITIALIZATION_FAILED;
    const PFN_vkGetInstanceProcAddr gipa = link->u.pLayerInfo->pfnNextGetInstanceProcAddr;
    link->u.pLayerInfo = link->u.pLayerInfo->pNext;
    const PFN_vkCreateInstance create = (PFN_vkCreateInstance) gipa(VK_NULL_HANDLE, "vkCreateInstance");
    if (!create) return VK_ERROR_INITIALIZATION_FAILED;
    const VkResult r = create(info, a, out);
    if (r != VK_SUCCESS) return r;
    next.gipa = gipa;
    next.destroy_instance = (PFN_vkDestroyInstance) gipa(*out, "vkDestroyInstance");
    device.instance = (uint64_t) *out;
    return r;
}

VKAPI_ATTR void VKAPI_CALL destroy_instance(VkInstance i, const VkAllocationCallbacks *a) {
    if ((uint64_t) i == device.instance) device.instance = 0;
    next.destroy_instance(i, a);
}

// ---------------------------------------------------------------- finding functions
VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL device_proc(VkDevice d, const char *name);
VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL instance_proc(VkInstance i, const char *name);

PFN_vkVoidFunction own_device(const char *name) {
    const struct { const char *name; PFN_vkVoidFunction f; } list[] = {
        {"vkGetDeviceProcAddr", (PFN_vkVoidFunction) device_proc}, {"vkDestroyDevice", (PFN_vkVoidFunction) destroy_device},
        {"vkGetDeviceQueue", (PFN_vkVoidFunction) get_queue}, {"vkCmdPushConstants", (PFN_vkVoidFunction) push_constants},
        {"vkCmdDispatch", (PFN_vkVoidFunction) dispatch}, {"vkCreateSwapchainKHR", (PFN_vkVoidFunction) create_swapchain},
        {"vkDestroySwapchainKHR", (PFN_vkVoidFunction) destroy_swapchain}, {"vkQueuePresentKHR", (PFN_vkVoidFunction) queue_present},
    };
    for (const auto &x : list) if (!strcmp(name, x.name)) return x.f;
    return nullptr;
}

VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL device_proc(VkDevice d, const char *name) {
    const PFN_vkVoidFunction theirs = next.gdpa ? next.gdpa(d, name) : nullptr;
    if ((uint64_t) d != device.device || !theirs) return theirs;  // an extension the engine did not switch on stays unknown
    const PFN_vkVoidFunction mine = own_device(name);
    return mine ? mine : theirs;
}

VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL instance_proc(VkInstance i, const char *name) {
    if (!strcmp(name, "vkGetInstanceProcAddr")) return (PFN_vkVoidFunction) instance_proc;
    if (!strcmp(name, "vkCreateInstance")) return (PFN_vkVoidFunction) create_instance;
    if (!strcmp(name, "vkDestroyInstance")) return (PFN_vkVoidFunction) destroy_instance;
    if (!strcmp(name, "vkCreateDevice")) return (PFN_vkVoidFunction) create_device;
    if (const PFN_vkVoidFunction mine = own_device(name)) return mine;
    return next.gipa ? next.gipa(i, name) : nullptr;
}

// ---------------------------------------------------------------- for vk_hook.cpp
void *proc_instance(uint64_t i, const char *name) { return next.gipa ? (void *) next.gipa((VkInstance) i, name) : nullptr; }
void *proc_device(uint64_t d, const char *name) { return next.gdpa ? (void *) next.gdpa((VkDevice) d, name) : nullptr; }
const VkHookDevice *table_device(void) {
    if (!ready || !device.queue) return nullptr;
    device.instance_proc = proc_instance, device.device_proc = proc_device;
    return &device;
}
void table_slot(uint32_t slot, VkHookCall call, void *user) { if (slot < VK_SLOTS) slots[slot] = {call, user}; }
bool table_has(const char *name) {
    for (int w = 0; w < WANTED_COUNT; w++) if (!strcmp(name, WANTED[w])) return ready && enabled[w];
    return false;
}
uint64_t table_swapchain(void) { return (uint64_t) swapchain; }
void table_present(VkHookPresent call, void *user) { present_call = call, present_user = user; }

}  // namespace

extern "C" {
__declspec(dllexport) VKAPI_ATTR VkResult VKAPI_CALL vkNegotiateLoaderLayerInterfaceVersion(VkNegotiateLayerInterface *v) {
    if (!v || v->sType != LAYER_NEGOTIATE_INTERFACE_STRUCT || v->loaderLayerInterfaceVersion < 2) return VK_ERROR_INITIALIZATION_FAILED;
    v->loaderLayerInterfaceVersion = 2;
    v->pfnGetInstanceProcAddr = instance_proc;
    v->pfnGetDeviceProcAddr = device_proc;
    v->pfnGetPhysicalDeviceProcAddr = nullptr;
    return VK_SUCCESS;
}
__declspec(dllexport) const VkHookTable *nsmb_vk_hook_table(void) {
    static const VkHookTable t = {VK_HOOK_VERSION, table_device, table_slot, table_has, table_swapchain, table_present};
    return &t;
}
}
