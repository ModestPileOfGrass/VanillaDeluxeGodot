// What the extension expects from the core DLL (core/build/nsmb_game.dll, or fake_core.dll for tests).
// The functions are the ones in hw/hw.h. The core is a separate DLL so that a new game starts with fresh memory:
// the DLL is unloaded and loaded again, which resets every global of the original code.
#pragma once
#include <stdint.h>

struct CoreApi {
    // From hw.h, all required. Exported names: see core.def.
    int (*hw_boot)(const uint8_t *rom, uint32_t rom_size);
    void (*hw_step)(uint32_t pad_bits, int touch_x, int touch_y);
    void (*snd_mix)(int16_t *stereo, int frames);
    int (*snd_ready)(void);  // samples made by the steps so far and not taken yet
    uint32_t *hw_frame;
    uint32_t *hw_screen;  // [2][192][256], 0xAABBGGRR
    int *hw_top_is_main;
    int *snd_muted;

    // Optional: used when the DLL exports them.
    const char *(*hw_state_json)(void);                    // the dictionary of docs/CORE_INTERFACE.md as JSON
    const uint8_t *(*hw_save_get)(uint32_t *size);         // the DS save memory
    int (*hw_save_set)(const uint8_t *data, uint32_t size);  // before hw_boot; 0 = ok
    void (*hw_shutdown)(void);                             // before unloading: ends the game's own stack or threads
};
