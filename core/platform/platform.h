// Private to core/platform and core/tests. Everything else uses hw.h.
//
// Two kinds of files live here:
//   sys_*.cpp   built like the game (its headers, its compiler settings): the SDK functions that were assembly or
//               talked to hardware or to the second CPU
//   host_*.cpp  built like a normal Windows program: stacks, crash reports, 64-bit division
#pragma once
#include "hw.h"

#ifdef __cplusplus
extern "C" {
#endif

// ---------------------------------------------------------------- host_win.cpp
typedef struct HostFiber HostFiber;
void host_fibers_begin(void);                                    // the calling thread becomes the host
HostFiber *host_fiber_create(void (*entry)(void *), void *arg);  // 1 MB stack, fully committed
void host_fiber_delete(HostFiber *fiber);
void host_fiber_switch(HostFiber *fiber);                        // NULL = the host
HostFiber *host_fiber_current(void);                             // NULL = the host
void host_fibers_end(void);
#ifdef __wasm__
void host_run(void (*fn)(void *), void *arg);                  // Asyncify's root for calls that can switch game fibers
#endif
void host_reserve_hardware_range(void);
void host_install_division_fix(void);                            // and the handler for address 0, see hw_low_memory
void host_low_memory_goes_on(void *context);                     // for another fault handler that lets a fault go on
void host_print_stack(const char *reason);
void host_install_crash_reports(void);  // test programs only
void hw_panic(const char *fmt, ...);                             // reports and ends the program
void sound_connect(void);                                        // sys_sound.cpp
extern void (*hw_panic_hook)(const char *text);                  // called first, may not return
void host_clock(int out[7]);                                     // year month day weekday hour minute second
void host_name_of(const void *address, char *out, int size);     // function name, for reports

// ---------------------------------------------------------------- sys_irq.cpp: interrupts and threads
void irq_raise(uint32_t mask);       // sets the request bits, does not run anything
void irq_poll(void);                 // game side: runs handlers that are due
void game_start(void (*entry)(void *));  // prepares the first game stack
void game_run(void);                 // host side: runs the game until it is idle again
int game_is_running(void);           // 1 on a game stack
void game_shutdown(void);
extern uint32_t hw_idle_yields;      // times the game gave control back

// ---------------------------------------------------------------- sys_memory.cpp
void dma_on_hblank(void);
void dma_on_vblank(void);
void dma_reset(void);
void hw_rom_read(uint32_t offset, void *dst, uint32_t size);
extern uint8_t hw_low_memory[0x8040];  // what the DS shows at address 0: its fast memory with the program part in it
extern const uint8_t *hw_rom;
extern uint32_t hw_rom_size;

// ---------------------------------------------------------------- sys_vram.cpp
void vram_banks_changed(void);       // the game wrote the bank registers: moves the contents of the banks
void vram_reset(void);

// ---------------------------------------------------------------- sys_services.cpp: the second CPU
void services_reset(void);
void services_frame(uint32_t pad_bits, int touch_x, int touch_y);
extern uint8_t hw_mic_level;         // how strong somebody blows in this step, 0 to 255, from bits 12 to 14 of the buttons
extern uint8_t hw_save[0x2000];      // the 8 KB save chip
extern int hw_save_writes;           // counts writes
extern int hw_save_ready;            // 1 = the host has filled the chip, 0 = still the program's zeros
extern int hw_fixed_clock;           // 1 = the clock starts at a fixed date and follows hw_frame (tests)

// ---------------------------------------------------------------- sys_overlay.cpp
typedef struct OverlayGroup {
    int id;                          // overlay number, -1 = the part that is always loaded
    unsigned char *data_begin, *data_end, *bss_begin, *bss_end;
    void (**ctors_begin)(void), (**ctors_end)(void);
} OverlayGroup;
extern const OverlayGroup hw_groups[];  // written by build.py
extern const int hw_group_count;
void overlays_boot(void);            // keeps or restores the initial data of every group
void overlay_restore(int id);        // fresh .data, zero .bss
void overlay_run_constructors(int id);
void overlay_run_destructors(int id);

// ---------------------------------------------------------------- sys_boot.cpp
extern int hw_no_draw;               // 1 = hw_step skips the picture (faster tests)
void gfx2d_frame_end(void);          // see gfx2d.h
void gfx3d_shutdown(void);           // see gfx3d.h
void draw3d_connect(void);           // sys_draw3d.cpp: names for the 3D draw list
extern int hw_line;                  // current scanline, 0..262
uint64_t hw_ticks(void);             // SDK ticks since boot (64 bus cycles each)
void game_restart(void);             // game side: asks for a restart of the console. Does not return
// The original restarts the console on its way to the minigames and back. The game then waits until this is done between
// two steps. hw_step() does it by itself while no saved states exist (state.h); the owner of saved states asks after each
// final step, closes them, calls core_restart() and opens them again.
int core_wants_restart(void);
void core_restart(void);

// ---------------------------------------------------------------- sys_state.cpp
extern int hw_level_override[5];     // group (world), level, area, power, entrance given to every level start; -1 = the game's own
const char *state_check_heaps(void);  // NULL = intact
int state_scene(void);               // the game's number of the running scene (process kind)
int state_turn(void);                // finished turns of the main loop
void state_set_turn(int turn);       // tests: makes up for loading time, which a PC does not need
void state_set_level_random(uint32_t shared, uint32_t particle);
void state_request_scene(int kind, uint32_t param);
extern const int32_t *hw_test_seq;
void state_set_randoms(const uint32_t *five);  // random .. random_particle of state_columns
// One value per column of kStateColumns. player = 0 when the player does not exist (its columns are then not filled).
typedef enum { STATE_DEC, STATE_HEX, STATE_HEX8, STATE_FUNC } StateFormat;
typedef struct StateColumn {
    const char *name;
    StateFormat format;
    int player;
} StateColumn;
extern const StateColumn state_columns[];
extern const int state_column_count;
int state_read(int *values);         // returns 1 when the player exists
// The objects that run each turn, in their order.
typedef struct StateObject {
    int id, kind;
    uint32_t param;
    int category, lifecycle, x, y, z, vx, vy;
    uint32_t behavior;
    const void *address;
} StateObject;
int state_objects(StateObject *out, int max);
const void *state_player_memory(int slot, unsigned *size);  // the whole player object
// Where the camera (id 0xffffffff) and the objects of the level are: id, x, y, z for each. Returns how many (sys_checksum.cpp).
int state_poses(uint32_t *out, int max);
uint32_t state_ds_address(uint32_t pc);  // PC address of game memory or hardware -> DS address, else 0

// ---------------------------------------------------------------- sys_start.cpp: start on the world map
// Goes straight to the world map of a save file (0..2) with Mario (0) or Luigi (1), without title, file menu and opening.
// Call it between two hw_step(), after hw_boot() has been called once in this process; it starts the game again when it
// was already running. The save memory (hw_save_set before, hw_save_get after) keeps its contents.
//   CORE_START_CONTINUE  loads the file; an empty file starts a new game
//   CORE_START_NEW       empties the file first
// Returns 0, 1 = bad argument, 2 = no ROM yet, 0x100 + hw_boot's error.
// Damaged save memory: the game shows its own message, repairs it and then leaves for the title.
enum { CORE_START_CONTINUE = 0, CORE_START_NEW = 1 };
// The two options of the original, Sound Mode and Button Layout. A menu changes them with bits above the 12 buttons in the
// pad of a step (hw_step), so they go through saved states and recordings like everything a player does: bit 16 = given,
// 17 and 18 = sound (0 surround, 1 headphones, 2 stereo), 19 = layout (1 = A and B jump, 0 = A and X jump). The game takes
// them at the end of the step and writes them to its save. hw_state_json tells them as ds_sound and ds_buttons.
void start_options(uint32_t pad_bits);
int core_start(int file, int character, int mode);
int core_start_minigames(void);        // the same for the minigames
// 1 when a game started this way has left for the title (quit on the map or in the minigames, game over, end of the
// credits, or the buttons L + R + START + SELECT). Both screens are black and the game waits: show the menu, stop calling hw_step(). core_start()
// begins the next game. hw_state_json() has it as "left".
int core_left(void);
extern void (*core_title_hook)(void);  // called once when that happens, from the game's stack: only take a note
void start_reset(void);
int start_takes_reset(void);           // game side: a reset that would lead to the title
int game_is_booted(void);              // sys_boot.cpp

// ---------------------------------------------------------------- for the host, optional exports
const char *hw_state_json(void);
const uint8_t *hw_save_get(uint32_t *size);
int hw_save_set(const uint8_t *data, uint32_t size);
void hw_shutdown(void);

#ifdef __cplusplus
}
#endif
