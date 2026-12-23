// PC stand-in for the DS hardware. Every part of core/ builds against this file.
//
// The game reads and writes hardware through named registers (core/game/include/registers.h) and a few raw
// addresses. Both are redirected to the memory blocks below. Nothing here emulates a CPU.
//
// Layout rule: the core is 32-bit only, so a pointer always fits in a u32.
#pragma once
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// ---------------------------------------------------------------- memory
// A DS address maps to a block by its top byte. Offsets inside a block are the DS offsets.
extern uint8_t hw_io[0x2000];      // 0x04000000 main engine and system, 0x04001000 sub engine
extern uint8_t hw_pal[0x800];      // 0x05000000 main BG, +200 main OBJ, +400 sub BG, +600 sub OBJ
extern uint8_t hw_vram[0x8a4000];  // 0x06000000 main BG, +200000 sub BG, +400000 main OBJ, +600000 sub OBJ,
                                   // +800000 LCDC view: banks A..I at their DS offsets (texture data lives here)
extern uint8_t hw_oam[0x800];      // 0x07000000 main, +400 sub
extern uint8_t hw_shared[0x1000];  // 0x027ff000 area shared with the second CPU (buttons X/Y, touch, clock)

// DS address -> PC pointer. Addresses outside the blocks are returned unchanged.
static inline void *hw_ptr(uint32_t a) {
    switch (a >> 24) {
        case 4: return hw_io + (a & 0x1fff);
        case 5: return hw_pal + (a & 0x7ff);
        case 6: return hw_vram + (a & 0xffffff);
        case 7: return hw_oam + (a & 0x7ff);
        case 2: if ((a & 0xfff000) == 0x7ff000) return hw_shared + (a & 0xfff); break;
    }
    return (void *) (uintptr_t) a;
}
#define HW_IO(a) ((uintptr_t) hw_io + ((a) & 0x1fff))

// ---------------------------------------------------------------- 3D (core/hw/gfx3d)
// Every write to 0x04000400..0x040005ff goes through this instead of plain memory.
// offset is the register offset from 0x04000000: 0x400..0x43f = packed command FIFO, 0x440 and up = one command port.
void hw_g3_write(uint32_t offset, uint32_t value);
void hw_g3_write_block(uint32_t offset, const void *words, uint32_t count);  // DMA and FIFO block sends
// Register reads the game depends on (GXSTAT, matrix results, test results, RAM counts) are kept current in hw_io.
void gfx3d_reset(void);
void gfx3d_vblank(void);  // applies a pending SWAP_BUFFERS
// Renders the current polygon list. out: 0xAABBGGRR, (256*scale) x (192*scale), A = 0..31 coverage scaled to 0..255.
void gfx3d_render(uint32_t *out, int scale);

// ---------------------------------------------------------------- 2D (core/hw/gfx2d)
// Draws one line of one screen from hw_io, hw_pal, hw_vram and hw_oam. engine: 0 main, 1 sub. y: 0..191.
// line3d: the 3D picture's line for BG0 (256 pixels, 0xAABBGGRR) or NULL. out: 256 pixels, 0xAABBGGRR.
// Called line by line so that changes the game makes between lines (window and scroll effects) show up.
void gfx2d_frame_begin(void);
void gfx2d_line(int engine, int y, const uint32_t *line3d, uint32_t *out);

// ---------------------------------------------------------------- sound (core/hw/snd)
// Replaces the sound driver of the second CPU. Commands are the SDK's own command list.
void snd_reset(void);
void snd_command_list(const void *list);  // called where the SDK sends a command list to the second CPU; NULL (it
                                          // sends 0 while it waits for an answer) serves the waiting lists at once
void snd_tick(void);                      // one driver step (about 192 per second), also updates the shared work area
void snd_mix(int16_t *stereo, int frames);  // 32768 Hz stereo
extern int snd_muted;                     // tests set this to 1
int snd_ticks_this_frame(void);           // how many times to call snd_tick for the next picture (3 or 4)
int snd_ready(void);                      // frames waiting for snd_mix (exact rate: 32728.5 Hz, 547.06 per picture)
// Set by the platform. An alarm rang: pass data to the game's handler for message channel 7 (PxiFifoCallback) and let
// the thread it wakes run before the next snd_tick. Called from inside snd_tick.
extern void (*snd_alarm_callback)(uint32_t data);
// Loudness of what is played, 0..256 each: [1] effects (sequence archives), [2] music (sequences). [0] stays 256: the
// channels that the game plays by hand. 256 = nothing is changed, not even by rounding.
extern int snd_gain[3];
extern int snd_direct;                    // 1 (normal): the game's surround effect without its detour of 31 ms. 0: as on the console
extern const int *snd_effect_type;        // where the game keeps its choice: 0 stereo, 1 surround, 2 headphones, 3 mono
// For online play: called for every command the driver takes, and with id -1 after each driver step. owner: see sound_owner.
typedef struct SndCommand { int32_t id; uint32_t arg[4]; const void *record; } SndCommand;
extern void (*snd_command_hook)(const SndCommand *command);

// ---------------------------------------------------------------- platform (core/platform)
// Host side. The game's own main() runs on its own stack and gives control back at every vertical blank.
int hw_boot(const uint8_t *rom, uint32_t rom_size);  // 0 = ok
void hw_step(uint32_t pad_bits, int touch_x, int touch_y);  // one DS frame; touch_x < 0 = no touch
void hw_wait_vblank(void);                           // game side: ends this frame
void hw_irq(uint32_t mask);                          // runs the game's handler for the interrupt, if enabled
extern uint32_t hw_frame;                            // frames since boot
extern uint32_t hw_screen[2][192][256];              // finished picture, 0 = main engine, 1 = sub engine
extern int hw_top_is_main;                           // 1 when the main engine drives the top screen
void hw_log(const char *fmt, ...);

// DS button bits for hw_step
enum { PADB_A = 1, PADB_B = 2, PADB_SELECT = 4, PADB_START = 8, PADB_RIGHT = 0x10, PADB_LEFT = 0x20, PADB_UP = 0x40,
       PADB_DOWN = 0x80, PADB_R = 0x100, PADB_L = 0x200, PADB_X = 0x400, PADB_Y = 0x800 };

#ifdef __cplusplus
}
#endif
