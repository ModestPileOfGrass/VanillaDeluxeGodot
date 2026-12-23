// DLSS Super Resolution and DLAA in slot VK_SLOT_DLSS.
#pragma once
#include <stdint.h>
#include "../vk_hook.h"

struct DlssFrame {
    VkHookImage color, depth, motion, output;   // inputs in the order of the slot's bindings
    float jitter_x, jitter_y;                   // render pixels
    float motion_scale_x, motion_scale_y;       // times the motion picture = render pixels, from now to before
    float frame_ms;
    int32_t reset;                              // 1: another place, forget the last pictures
    int32_t quality;                            // NgxQuality
    int32_t preset;                             // 0 = NVIDIA's choice, 10 J, 11 K, 12 L, 13 M
};
// Stores the values for one run and returns their number for the slot.
int dlss_values(const DlssFrame *f);
const char *dlss_state(void);                   // "" = the last run worked, else what went wrong
int dlss_runs(void);                            // successful runs so far
