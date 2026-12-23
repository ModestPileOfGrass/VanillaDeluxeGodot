// The shared memory between the game (nsmb_core.exe, 32-bit, one process per started game) and the display (the engine
// extension, 64-bit). Both sides build this file. Only numbers of fixed size, no pointers: offsets count from the start
// of the memory.
//
//   display: link_client.cpp            core: host/core_host.cpp (process), host/host_step.cpp (one step)
//
// Hand-over: the display writes a command and adds 1 to `request`. The core does it and sets `answer` to that number.
// Both sides look at the number for a short time before they sleep on an event, see link_os.h.
#pragma once
#include <stdint.h>

enum : uint32_t {
    LINK_MAGIC = 0x314b4e4c,  // "LNK1"
    LINK_VERSION = 1,         // change it with every change of this file
    LINK_SLOTS = 3,           // finished steps kept: the display may read one while the core writes the next
    LINK_BLOB = 8u << 20,     // lists of one step
    LINK_AUDIO = 16384,       // sound frames, half a second
    LINK_SAVE = 0x2000,
    LINK_ROM_MAX = 256u << 20,
    LINK_INPUTS = 256,
};

// ---------------------------------------------------------------- input
typedef struct LinkInput {
    int64_t time;       // when the devices were read (link_now)
    uint32_t pad[4];    // DS buttons of the 4 players, PADB_*
    int32_t touch_x, touch_y;  // touch_x < 0: no touch
    uint32_t number;    // counts up
    uint32_t reserved;
} LinkInput;

// ---------------------------------------------------------------- commands
enum : uint32_t {
    LINK_NONE,
    LINK_BOOT,      // starts the game with the ROM and the save data
    LINK_STEP,      // arg[0] steps with `input`
    LINK_QUERY,     // arg[0] = LINK_ASK_*, the answer is in `reply`
    LINK_QUIT,
};
enum : uint32_t {
    LINK_ASK_TILES,          // arg 1..4: first column, first row, columns, rows (wide_tiles)
    LINK_ASK_LAYER_PIXELS,   // arg 1..5: layer, x, y, w, h (wide_layer_pixels)
    LINK_ASK_SPRITE_PIXELS,  // arg 1: sprite of the last step
};
enum : uint32_t {            // want
    LINK_PICTURES = 1,       // the two Classic pictures
    LINK_LIST_3D = 2,        // core/hw/gfx3d.h
    LINK_LIST_WIDE = 4,      // core/hw/wide.h
};
typedef struct LinkCommand {
    uint32_t type;
    uint32_t want;
    int32_t wide_width;      // DS pixels to prepare, 0 = the original 256
    uint32_t muted;
    int32_t arg[8];
    LinkInput input;
} LinkCommand;

// ---------------------------------------------------------------- one finished step
// Lists travel as named arrays of plain numbers. Only the core side knows the structs behind them (host/host_lists.cpp),
// so a change in gfx3d.h or wide.h never breaks the display.
enum : uint32_t { LINK_I32, LINK_F32, LINK_F64, LINK_U8, LINK_I64, LINK_TEXT, LINK_TYPES };
typedef struct LinkArray {
    char name[24];
    uint32_t type;           // LINK_I32 ..
    uint32_t count;          // elements
    uint32_t offset;         // in the blob
    uint32_t reserved;
} LinkArray;
enum : uint32_t { LINK_ARRAYS = 64 };

typedef struct LinkFrame {
    volatile uint32_t number;       // of the step, 0 while it is being written
    uint32_t input_number;          // which LinkInput it used
    uint32_t have;                  // LINK_PICTURES ..: what is filled
    uint32_t top_is_main;
    int64_t time_input;             // LinkInput.time
    int64_t time_begin, time_end;   // the core's work
    char state[4096];               // JSON text of hw_state_json
    uint8_t save[LINK_SAVE];
    uint32_t save_writes;           // changes when the game saved
    uint32_t array_count;
    uint32_t blob_used;
    uint32_t blob_full;             // 1: something did not fit and is missing
    LinkArray array[LINK_ARRAYS];
    uint32_t picture[2][192][256];  // 0 = top, 1 = bottom screen, 0xffBBGGRR
    uint8_t blob[LINK_BLOB];
} LinkFrame;

// ---------------------------------------------------------------- everything
enum : uint32_t { LINK_STARTING, LINK_READY, LINK_RUNNING, LINK_FAILED };
typedef struct LinkMemory {
    uint32_t magic, version, size, status;     // status: LINK_STARTING .., written by the core
    int64_t clock_rate;                        // link_now counts per second
    char message[1024];                        // why it failed, plain English

    alignas(64) volatile uint32_t request;     // written by the display
    volatile uint32_t display_sleeps;
    LinkCommand command;

    alignas(64) volatile uint32_t answer;      // written by the core
    volatile uint32_t core_sleeps;
    int32_t result;
    volatile uint32_t newest;                  // slot of the newest finished step
    volatile uint32_t reading;                 // slot the display is reading, LINK_SLOTS = none
    int64_t time_seen, time_answered;          // of the last command, by the core's clock

    // Input samples with their times, newest at input_written - 1. The step uses command.input. Whoever wants to guess
    // ahead or use a sample from the middle of a step can read them here.
    alignas(64) volatile uint32_t input_written;
    LinkInput input[LINK_INPUTS];

    // Sound: the core writes, the display takes. Both numbers only go up.
    alignas(64) volatile uint32_t audio_written;
    alignas(64) volatile uint32_t audio_taken;
    int16_t audio[LINK_AUDIO][2];

    uint8_t save[LINK_SAVE];                   // save data for LINK_BOOT
    uint32_t save_size;                        // 0 = none
    uint32_t rom_size;

    alignas(64) LinkArray reply;               // answer of LINK_QUERY, offset counts in reply_blob
    int32_t reply_w, reply_h;
    alignas(16) uint8_t reply_blob[1u << 20];

    alignas(4096) LinkFrame frame[LINK_SLOTS];
} LinkMemory;

// Both sides must agree about every byte.
static_assert(sizeof(LinkInput) == 40 && sizeof(LinkCommand) == 88 && sizeof(LinkArray) == 40, "link.h");
