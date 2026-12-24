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
#include "../platform/ahead.h"
#include "../platform/partner_view.h"

enum : uint32_t {
    LINK_MAGIC = 0x314b4e4c,  // "LNK1"
    LINK_VERSION = 7,         // change it with every change of this file
    LINK_SLOTS = 5,           // finished steps kept: one the display reads, the newest two, one the core writes, one spare
    LINK_BLOB = 8u << 20,     // lists of one step
    LINK_AUDIO = 16384,       // sound frames, half a second
    LINK_SAVE = 0x2000,
    LINK_ROM_MAX = 256u << 20,
    LINK_INPUTS = 256,
};

// ---------------------------------------------------------------- input
typedef struct LinkInput {
    int64_t time;       // when the devices were read (link_now)
    uint32_t pad[4];    // DS buttons of the 4 players, PADB_*, and in bits 12 to 14 how strong the player blows (0 to 7)
    int16_t pen[4][2];  // where each player touches the lower screen: x, y. x < 0: no touch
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
    LINK_RUN,       // the game runs on its own clock, see link_show.h. arg[0]: 0 = off, 1 = run, 2 = hold. arg[1]: AheadConfig.show
    LINK_NET,       // online play: the text in net_line, see core/net/net_api.h
    LINK_MINIGAMES, // arg: number of players 1..4, a number for the luck, 1 = Mario vs. Luigi instead of the minigames. With 2 or more players
                    // everybody has a console of his own on this PC
    LINK_START,     // arg: save file 0..2, character 0..1 or 2 = both players together, 0 = continue 1 = new: starts on the world map (core_start)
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
    LINK_CLASSIC = 16,       // the Classic picture in parts, host/classic_feed.h (list "classic")
    LINK_MASKS = 8,          // for tests: which pixels of the DS picture show 3D models and which show sprites
};
typedef struct LinkCommand {
    uint32_t type;
    uint32_t want;
    int32_t wide_width;      // DS pixels to prepare, 0 = the original 256
    uint32_t muted;          // bit 0: no sound. Bits 8..15 and 16..23: how much music and effects are turned down, 0..10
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
    uint32_t final_step;            // LINK_RUN: steps after this one are previews and may still change
    uint32_t own_player;            // online: 1 + the player whose buttons come from this PC. 0 = a game for one
    uint32_t own_id;                // online: Process id of that player's character, 0 = not there
    uint32_t past_number;           // online: entries of `past` up to this number belong to this picture. Newer ones may be one
                                    // half of a correction that is still running
    uint32_t confirmed[4];          // online: newest step for which this player's real buttons are known (final_step = all)
    alignas(8) AheadPicture ahead;  // LINK_RUN: which step it is, when it belongs on the screen, what moved
    LinkArray array[LINK_ARRAYS];
    uint32_t picture[2][192][256];  // 0 = top, 1 = bottom screen, 0xffBBGGRR
    uint8_t blob[LINK_BLOB];
} LinkFrame;

// ---------------------------------------------------------------- online: every run of the last steps (host/host_partner.cpp)
enum : uint32_t { LINK_PAST = 48, LINK_PAST_ARRAYS = 8, LINK_PAST_BLOB = 48u << 10 };
typedef struct LinkPast {
    volatile uint32_t number;       // of this run, goes up over all steps. 0 while it is being written
    uint32_t partner;               // object number of the partner's character, 0 = not there
    ActorStep actors;
    uint32_t arrays, used;
    LinkArray array[LINK_PAST_ARRAYS];  // d3_model, d3_model_f, d3_anim, d3_anim_f, d3_bone_f, d3_names: the partner's models only.
                                        // They show the state after step - 1, as every picture does
    alignas(16) uint8_t blob[LINK_PAST_BLOB];
} LinkPast;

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
    volatile uint32_t lists_seen;              // number of the newest lists the display has read ("core" array, second value)
    volatile uint32_t reading;                 // slot the display is reading, LINK_SLOTS = none
    uint32_t writing;                          // LINK_RUN: the core's own note
    int64_t time_seen, time_answered;          // of the last command, by the core's clock

    // LINK_RUN: every change of the buttons with its time, newest at input_written - 1. Whoever writes one sets the request
    // event when core_sleeps is not 0 (link_input in link_show.cpp).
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

    // Online play. net_line: written by the display before LINK_NET. net_status: written by the core about 10 times per
    // second, slot net_number % 2, ends with 0; whoever reads it looks at net_number again afterwards.
    alignas(64) char net_line[4096];
    alignas(64) volatile uint32_t net_number;
    char net_status[2][16384];

    alignas(64) volatile uint32_t past_written;
    alignas(64) LinkPast past[LINK_PAST];      // step % LINK_PAST

    alignas(4096) LinkFrame frame[LINK_SLOTS];
} LinkMemory;

// Both sides must agree about every byte.
static_assert(sizeof(LinkInput) == 48 && sizeof(LinkCommand) == 96 && sizeof(LinkArray) == 40, "link.h");
static_assert(sizeof(AheadSteer) == 16 && sizeof(AheadPicture) == 32 + 2 * (8 + 96 * 16), "ahead.h");
