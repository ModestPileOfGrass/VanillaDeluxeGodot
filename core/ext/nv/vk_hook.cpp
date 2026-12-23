// See vk_hook.h.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "vk_hook.h"
#if __has_include(<vulkan/vulkan_core.h>)
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan_core.h>
#define HAS_VULKAN 1
#endif

static const wchar_t LAYER_FILE[] = L"nsmb_vk_layer.dll";
static const char LAYER_NAME[] = "VK_LAYER_NSMB_hook";

static const VkHookTable *table() {
    HMODULE m = GetModuleHandleW(LAYER_FILE);
    if (!m) return nullptr;
    const auto get = (const VkHookTable *(*) (void)) GetProcAddress(m, "nsmb_vk_hook_table");
    const VkHookTable *t = get ? get() : nullptr;
    return t && t->version == VK_HOOK_VERSION ? t : nullptr;
}

static void add_to_list(const wchar_t *variable, const wchar_t *value, wchar_t separator) {
    static wchar_t text[8192];
    const DWORD n = GetEnvironmentVariableW(variable, text, 4096);
    if (n == 0 || n >= 4096) {
        SetEnvironmentVariableW(variable, value);
        return;
    }
    if (wcsstr(text, value)) return;
    text[n] = separator;
    wcscpy(text + n + 1, value);
    SetEnvironmentVariableW(variable, text);
}

bool vk_hook_install(const wchar_t *folder) {
    if (table()) return true;                        // already in place
    if (GetEnvironmentVariableW(L"VD_NO_LAYER", nullptr, 0)) return false;
    wchar_t dll[1024], json[1024], temp[1024];
    if (swprintf(dll, 1024, L"%ls\\%ls", folder, LAYER_FILE) < 0 || GetFileAttributesW(dll) == INVALID_FILE_ATTRIBUTES) return false;
    // The loader wants a small text file that names the DLL. It goes to the temporary folder, not beside the program.
    const DWORD n = GetTempPathW(700, temp);
    if (!n || n > 700) return false;
    wcscat(temp, L"nsmb_vk_layer");
    CreateDirectoryW(temp, nullptr);
    swprintf(json, 1024, L"%ls\\VkLayer_nsmb_hook.json", temp);
    char path[3072], text[4096];
    size_t at = 0;
    char utf8[3072];
    if (!WideCharToMultiByte(CP_UTF8, 0, dll, -1, utf8, sizeof utf8, nullptr, nullptr)) return false;
    for (const char *c = utf8; *c && at + 2 < sizeof path; c++) {  // JSON: \ is written twice
        if (*c == '\\') path[at++] = '\\';
        path[at++] = *c;
    }
    path[at] = 0;
    const int size = snprintf(text, sizeof text, "{\"file_format_version\": \"1.2.0\", \"layer\": {\"name\": \"%s\", \"type\": \"GLOBAL\", "
        "\"library_path\": \"%s\", \"api_version\": \"1.4.300\", \"implementation_version\": \"1\", "
        "\"description\": \"Native work inside the engine's frame\"}}\n", LAYER_NAME, path);
    HANDLE f = CreateFileW(json, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, 0, nullptr);
    DWORD wrote = 0;
    if (f == INVALID_HANDLE_VALUE) return false;
    const bool ok = WriteFile(f, text, (DWORD) size, &wrote, nullptr) && wrote == (DWORD) size;
    CloseHandle(f);
    if (!ok) return false;
    add_to_list(L"VK_ADD_LAYER_PATH", temp, L';');
    add_to_list(L"VK_INSTANCE_LAYERS", L"VK_LAYER_NSMB_hook", L';');
    return true;
}

// The loader gives a program other handles for graphics cards than it gives a layer. NVIDIA's libraries call the loader,
// so they need the program's one: the card with the same unique number.
static uint64_t own_card(const VkHookDevice *d) {
#ifdef HAS_VULKAN
    HMODULE lib = GetModuleHandleW(L"vulkan-1.dll");
    const auto get = lib ? (PFN_vkGetInstanceProcAddr) GetProcAddress(lib, "vkGetInstanceProcAddr") : nullptr;
    if (!get) return 0;
    const VkInstance instance = (VkInstance) d->instance;
    const auto list = (PFN_vkEnumeratePhysicalDevices) get(instance, "vkEnumeratePhysicalDevices");
    const auto ours = (PFN_vkGetPhysicalDeviceProperties2) get(instance, "vkGetPhysicalDeviceProperties2");
    const auto theirs = (PFN_vkGetPhysicalDeviceProperties2) d->instance_proc(d->instance, "vkGetPhysicalDeviceProperties2");
    VkPhysicalDevice cards[16];
    uint32_t n = 16;
    if (!list || !ours || !theirs || list(instance, &n, cards) < 0) return 0;
    VkPhysicalDeviceIDProperties id = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES};
    VkPhysicalDeviceProperties2 p = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &id};
    theirs((VkPhysicalDevice) d->physical_device, &p);
    for (uint32_t i = 0; i < n; i++) {
        VkPhysicalDeviceIDProperties other = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES};
        VkPhysicalDeviceProperties2 q = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &other};
        ours(cards[i], &q);
        if (!memcmp(id.deviceUUID, other.deviceUUID, sizeof id.deviceUUID)) return (uint64_t) cards[i];
    }
#endif
    return 0;
}

const VkHookDevice *vk_hook_device(void) {
    static VkHookDevice mine;
    const VkHookTable *t = table();
    const VkHookDevice *d = t ? t->device() : nullptr;
    if (!d) return nullptr;
    if (mine.device != d->device) {
        mine = *d;
        mine.physical_device = own_card(d);
        if (!mine.physical_device) mine.device = 0;
    }
    return mine.device ? &mine : nullptr;
}
bool vk_hook_ready(void) { return vk_hook_device() != nullptr; }
const char *vk_hook_why(void) {
    if (vk_hook_ready()) return "";
    return table() ? "The graphics card's Vulkan driver did not start." : "Needs the Vulkan renderer and a restart of the game.";
}
void vk_hook_slot(uint32_t slot, VkHookCall call, void *user) { if (const VkHookTable *t = table()) t->slot(slot, call, user); }
bool vk_hook_has(const char *name) { const VkHookTable *t = table(); return t && t->has(name); }
uint64_t vk_hook_swapchain(void) { const VkHookTable *t = table(); return t ? t->swapchain() : 0; }
void vk_hook_present(VkHookPresent call, void *user) { if (const VkHookTable *t = table()) t->present(call, user); }
