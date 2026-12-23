// Low delay modes of the graphics drivers, for Direct3D 12 and Vulkan. One frame loop for all of them:
//
//     low_delay_wait()             at the end of a drawn frame, directly before the devices are read
//     low_delay_mark(LD_...)       at the places named below, always, also when the mode is off
//
//   nvidia   Reflex Low Latency through the driver's own public interfaces: NVAPI (Direct3D 12) or VK_NV_low_latency2
//            (Vulkan, needs the layer of vk_hook.h). The same functions that Streamline's sl.reflex calls, so nothing of
//            NVIDIA has to be shipped. GeForce 900 and newer.
//   amd      Anti-Lag 2 (amd/ffx_antilag2_dx12.h, MIT). Direct3D 12, Radeon RX 5000 and newer.
//   intel    Xe Low Latency (libxell.dll beside the program). Direct3D 12, Intel Arc.
//   generic  every other card: waits until the card has finished the last picture, so none is ever queued.
//
// Only one thing may pace the frames. While a mode other than LD_OFF is set, the engine's own frame limit must be off
// and the limit goes into low_delay_set().
#pragma once
#include <stdint.h>

struct ID3D12Device;
struct ID3D12CommandQueue;

enum LowDelayMode { LD_OFF, LD_ON, LD_BOOST };
enum LowDelayBackend { LD_NONE, LD_NVIDIA, LD_AMD, LD_INTEL, LD_GENERIC };
enum LowDelayMark {      // the numbers are NVIDIA's and Intel's
    LD_SIMULATION_START, LD_SIMULATION_END, LD_SUBMIT_START, LD_SUBMIT_END, LD_PRESENT_START, LD_PRESENT_END,
    LD_INPUT, LD_FLASH, LD_PING,
};

// Opens the best backend for this card. generic: 1 = do not ask the driver (for comparing). Returns the backend.
LowDelayBackend low_delay_open(ID3D12Device *device, ID3D12CommandQueue *queue, bool generic);
// The same for Vulkan: VkDevice and the engine's main VkQueue.
LowDelayBackend low_delay_open_vulkan(uint64_t device, uint64_t queue, bool generic);
void low_delay_close(void);
const char *low_delay_why(void);        // plain English: why the driver's own mode is not there, "" = it is

// interval: shortest time between two pictures in microseconds, 0 = no limit.
bool low_delay_set(LowDelayMode mode, uint32_t interval);
// V-Sync without a queue: with on, low_delay_wait() starts every picture just in time for the monitor's next refresh. One
// picture per refresh, no tearing, no repeated pictures, and no picture waits behind another one. window: HWND, says
// which monitor. Replaces the driver's own pacing while it is on. Returns false when the refresh cannot be observed.
// off with a window: only observes the refresh, for low_delay_times. off without one: stops that, too.
bool low_delay_sync(bool on, void *window);
int64_t low_delay_wait(void);           // starts the next frame. Returns the microseconds it slept
void low_delay_mark(LowDelayMark mark);

// Our own measurement, for every card: from low_delay_input() (the devices are read now) to the moment the card has
// finished the picture that is handed over next. Medians and the slowest of 100, microseconds.
void low_delay_input(void);
void low_delay_shown(void);             // directly after the picture was handed over
struct LowDelayTimes {
    int count;
    double median, p99;                 // input read -> picture finished
    double refresh;                     // time between two refreshes of the monitor, 0 = not observed (low_delay_sync)
    double seen;                        // input read -> the monitor begins to show it, at the earliest. 0 = not observed
    int missed;                         // pictures that came too late for their refresh
    double sleep;
};
void low_delay_times(LowDelayTimes *out, bool restart);

struct LowDelayReport {                 // medians over the last pictures, microseconds
    int frames;                         // 0 = the driver has no report
    double total;                       // devices read -> the card has finished the picture
    double simulation, submit, driver, queue, card;  // its parts
    double interval;                    // between two pictures
    int active;                         // the driver says the mode is on
    int vrr, full_screen;               // the driver sees a variable refresh rate, direct output to the screen
    double sleep;                       // last sleep asked for by the driver
};
void low_delay_report(LowDelayReport *out);
