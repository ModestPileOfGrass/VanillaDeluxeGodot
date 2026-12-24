#include "coop.h"  // PORT: coop
#include "autoload_3/course_tables_rect_entries.h"
#include "ov000/tile_map_view_ov000.h"
#include "types.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/course_table.h"
#include "main/common.h"
#include "ov000/tile_contact_find.h"
#include "ov010/common.h"
#include "ov010/rotated_strip.h"
#include "itcm/tile_contact_itcm.h"
#include "fixed12.h"
#include "main/smoothed_value.h"
#include "parent_start_and_heap_forwarding.h"
#include "cpu_copy_clear_16.h"
#include "main/sound_requests.h"
#include "main/input_repeat.h"
#include "main/file_loading.h"
#include "main/archive_slots.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "main/kind_overlays.h"
#include "main/display_and_geometry_init.h"
#include "main/byte_exchange.h"
#include "main/rect_records.h"
#include "ov000/course_scene.h"
#include "ov000/tile_contact.h"
#include "main/save_blocks.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "dma_copy_fill_wait.h"
#include "cache_range_operations.h"
#include "heap_block_free_and_resize.h"
#include "vram_bank_display_setup.h"
#include "vram_load_2d_graphics.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "dma_busy_and_transfer_wait.h"
#include "fixed_vector_math_3.h"
#include "fixed_arctangent.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "autoload_3/bg_scroll_affine_state.h"
#include "ov000/world_object.h"
#include "main/sound_ids.h"

enum {
    HANDLER_REPLACE_FOUR_TILE_VALUES_AT_RANDOM2,
    HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM2,
};

enum {
    HANDLER_TILE_MAP_VIEW_REFRESH_BG3_FROM_TOP,
    HANDLER_REFRESH_BG1_FROM_TOP,
};

enum {
    HANDLER_ADVANCE_BG3_IMAGE_SEQUENCE,
    HANDLER_CYCLE_BG3_FIVE_TILE_IMAGE_SET,
    HANDLER_ADVANCE_BG3_IMAGE_SEQUENCE2,
    HANDLER_CYCLE_BG3_FOUR_TILE_IMAGES,
};

enum {
    HANDLER_REFRESH_BG1_FROM_BOTTOM,
    HANDLER_REFRESH_BG1_FROM_BOTTOM_AND_BG1_CONTROL,
};

enum {
    HANDLER_CYCLE_INDEX_EVERY_EIGHT_CALLS4,
    HANDLER_CYCLE_INDEX_EVERY_EIGHT_CALLS,
    HANDLER_CYCLE_BG1_FOUR_TILE_IMAGES,
    HANDLER_CYCLE_BG1_THREE_TILE_IMAGE_SET_HIGH2,
    HANDLER_CYCLE_BG1_THREE_TILE_IMAGE_SET_HIGH,
    HANDLER_CYCLE_INDEX_EVERY_EIGHT_CALLS2,
    HANDLER_CYCLE_BG1_THREE_TILE_IMAGE_SET_LOW2,
    HANDLER_CYCLE_INDEX_EVERY_EIGHT_CALLS3,
    HANDLER_ADVANCE_BG2_IMAGE_PHASES,
    HANDLER_CYCLE_BG1_FOUR_TILE_IMAGE_SET,
};

enum {
    HANDLER_REPLACE_THREE_TILE_VALUES_AT_RANDOM4,
    HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM25,
};

enum {
    HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM12,
    HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM4,
    HANDLER_REPLACE_TILE_FROM_VIEW_TABLE_AT_RANDOM3,
    HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM14,
    HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM10,
    HANDLER_REPLACE_THREE_TILE_VALUES_AT_RANDOM,
    HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM3,
    HANDLER_REPLACE_SIX_AND_HIGH_TILE_VALUES_AT_RANDOM3,
    HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM26,
    HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM24,
    HANDLER_REPLACE_TILE_FROM_VIEW_TABLE_AT_RANDOM4,
    HANDLER_REPLACE_TILE_FROM_VIEW_TABLE_AT_RANDOM5,
    HANDLER_REPLACE_SIX_AND_HIGH_TILE_VALUES_AT_RANDOM,
    HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM23,
    HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM,
};

enum {
    HANDLER_APPROACH_ZERO_OFFSETS,
    HANDLER_TOGGLE_MIRROR_AND_BUILD_SCREEN,
    HANDLER_ADVANCE_ROTATION_AND_START_SOUND,
};

enum {
    HANDLER_REFRESH_BG3_FROM_TOP_COPY_HALVES,
    HANDLER_REFRESH_BG3_FROM_TOP,
    HANDLER_REFRESH_BG3_FROM_BOTTOM,
    HANDLER_TILE_MAP_VIEW_REFRESH_BG3_FROM_BOTTOM,
    HANDLER_REFRESH_BG1_FROM_TOP_AND_BG1_CONTROL,
    HANDLER_TILE_MAP_VIEW_REFRESH_BG1_FROM_TOP,
};

enum {
    HANDLER_CYCLE_BG1_THREE_TILE_IMAGE_SET_LOW,
    HANDLER_CYCLE_BG2_SIX_TILE_IMAGES,
};

enum {
    HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM6,
    HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM11,
    HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM13,
    HANDLER_REPLACE_THREE_TILE_VALUES_AT_RANDOM2,
    HANDLER_REPLACE_TILE_FROM_VIEW_TABLE_AT_RANDOM,
    HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM17,
    HANDLER_REPLACE_SIX_AND_HIGH_TILE_VALUES_AT_RANDOM4,
    HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM18,
    HANDLER_REPLACE_TILE_FROM_VIEW_TABLE_AT_RANDOM2,
    HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM15,
    HANDLER_REPLACE_FOUR_HIGH_TILE_VALUES_AT_RANDOM,
    HANDLER_REPLACE_FOUR_HIGH_TILE_VALUES_AT_RANDOM2,
    HANDLER_REPLACE_THREE_TILE_VALUES_AT_RANDOM3,
    HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM16,
    HANDLER_REPLACE_SIX_AND_HIGH_TILE_VALUES_AT_RANDOM2,
    HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM7,
    HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM5,
    HANDLER_REPLACE_TILE_FROM_VIEW_TABLE_AT_RANDOM6,
    HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM9,
    HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM22,
    HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM8,
    HANDLER_REPLACE_FOUR_TILE_VALUES_AT_RANDOM,
};

enum {
    HANDLER_CYCLE_BG1_SIX_TILE_IMAGE_SET,
    HANDLER_CYCLE_BG3_THREE_TILE_IMAGE_SET,
    HANDLER_CYCLE_TWO_BG_PALETTES,
};

// Amount added to or taken off the key scroll ramp in a call that moves it.
#define KEY_SCROLL_RAMP_PER_CALL 0x199
// The key scroll ramp saturates at plus or minus this value, then the offset moves.
#define KEY_SCROLL_RAMP_LIMIT 0x1000
// Amount added to or taken off the key scroll offset in a call where the ramp reaches its limit.
#define KEY_SCROLL_OFFSET_PER_CALL 0x1000
// The key scroll offset is held within plus or minus this value.
#define KEY_SCROLL_OFFSET_LIMIT 0x30000
// Step ApproachZero uses to ease the key scroll offset toward zero.
#define KEY_SCROLL_OFFSET_TO_ZERO_PER_CALL 0x2000
static inline s32 ComputeFixed12ProductForZoom(s64 multiplicand, s64 multiplier) {
    return (multiplicand * multiplier + 0x800) >> 12;
}

static inline void CopyBlockCpu16(const void *source, void *destination, s32 size) {
    MIi_CpuCopy16(source, destination, size);
}

static inline s32 GetBg2CharBlockIndexFirst(s32 k) {
    return (u16) ((u16) k + 8) + 16;
}

static inline s32 GetBg2CharBlockIndexSecond(s32 k) {
    return (u16) ((u16) k + 8) + 16;
}

static inline u16 *GetTilePageCell(TileMapView *tileMapView, u16 x, u16 y) {
    return gTilePages[tileMapView->GetTilePageIndex(x, y)] + ((x & 0xf0) >> 4) + (y & 0xf0);
}

static inline Vector *GetSlotViewVelocity(u32 slot) {
    return &gSlotViewVelocity[slot];
}

static inline s32 MulFixed12Rounded(s32 multiplicand, s32 multiplier) {
    return MUL_FIXED12_ROUNDED(multiplicand, multiplier);
}

static inline BOOL IsLinkSessionActive(void) {
    return gLinkSessionKind != 0;
}

static inline void SetBgAffineCenter(s32 i, s16 centerX, s16 centerY) {
    gBgAffineCenterX[i] = centerX;
    gBgAffineCenterY[i] = centerY;
}

static inline Bg1ControlWord ReadBg1Control() {
    Bg1ControlWord control;  // PORT: no copy constructor from volatile
    control.mRaw = reg_G2_BG1CNT;
    return control;
}

s32 gSlotLeftBounds[2];
Vector gSlotViewCenterPos[2];
u32 gTileFlagFileIds[76] = {
    0x4d, 0xc3040064, 0x53,       0x34,       0x49, 0x5d,       0x53, 0x66, 0x4d, 0x3c,       0x3c,       0x39, 0x4d,
    0x44, 0x44,       0x3f,       0x3e,       0x5b, 0xc404005a, 0x39, 0x3b, 0x4b, 0x3e,       0x50,       0x3d, 0x3d,
    0x5b, 0x4d,       0x5b,       0xc6000037, 0x36, 0x67,       0x64, 0x44, 0x4d, 0xc1000032, 0x31,       0x46, 0x47,
    0x60, 0x4f,       0xc3040064, 0x40,       0x41, 0x42,       0x64, 0x43, 0x5f, 0x3c,       0x62,       0x44, 0x39,
    0x53, 0x53,       0x39,       0x45,       0x3f, 0x5d,       0x65, 0x48, 0x3a, 0x63,       0x62,       0x52, 0x3b,
    0x53, 0x3b,       0x4b,       0x4b,       0x4b, 0x4b,       0x4b, 0x4b, 0x33, 0x4a,       0xc204004d,
};
u16 gFlagFadeStepFrames[4] = {0x10, 0x4, 0x4, 0x10};
u16 gFlaggedTileValues[16] = {
    0x24, 0x26, 0x22, 0x20, 0x43, 0x53, 0xb2, 0x40, 0x51, 0x68, 0x69, 0x6a, 0x45, 0x4d, 0x30, 0xffff,
};
u16 gBg3SequenceFrameTable1[2] = {0xa, 0xa};
s32 gSlotRightBounds[2];
u8 gSurfaceInitValueBySlot[2];
BgScrolls gHorizontalScrolls[2];
u16 gQuadGridTileList[4] = {0x93, 0x94, 0x29, 0xffff};
u32 gTileImageFileIds[76] = {
    0x7a5, 0xc30e00d9, 0x7a5, 0x7a5, 0x7a5, 0x7a5, 0x7a5, 0x7a5, 0xd4,  0x7a5, 0x7a5, 0x7a5, 0x7a5, 0x7a5, 0x7a5, 0xdd,
    0xdf,  0x7a5,      0x7a5, 0x7a5, 0x7a5, 0x7a5, 0x7a5, 0xdb,  0x7a5, 0x7a5, 0x7a5, 0x7a5, 0x7a5, 0x7a5, 0x7a5, 0x7a5,
    0xd7,  0x7a5,      0x7a5, 0x7a5, 0x7a5, 0x7a5, 0x7a5, 0xd7,  0x7a5, 0xd1,  0x7a5, 0x7a5, 0x7a5, 0xd1,  0x7a5, 0xd6,
    0x7a5, 0xd8,       0x7a5, 0x7a5, 0x7a5, 0x7a5, 0x7a5, 0xd0,  0xdd,  0x7a5, 0xda,  0x7a5, 0x7a5, 0x7a5, 0x7a5, 0xd5,
    0x7a5, 0x7a5,      0x7a5, 0x7a5, 0x7a5, 0x7a5, 0x7a5, 0x7a5, 0x7a5, 0x7a5, 0x7a5, 0x7a5,
};
LineScrollRow gBg1LineScrollRowsKind4[2] = {
    {0x180, {}, 0x200, 0x2, {}},
    {0x7fff, {}, 0x1000, 0x0, {}},
};
u16 gBg3SequenceImageTable1[2] = {0x2, 0x3};
s32 gInverseZoomSquared[2];
u8 gIsKeyScrollDisabled[2];
s32 gLeftBoundOverrides[2];
LineScrollRow gBg3LineScrollRowsKind17[2] = {
    {0x147, {}, 0x400, 0x2, {}},
    {0x7fff, {}, 0x1000, 0x0, {}},
};
u16 gSixAndHighRandomTileValues[8] = {
    0x100, 0x101, 0x102, 0x103, 0x104, 0x105, 0x100, 0x101,
};
u32 gTileFlagsBelow100[256] = {
    0x0,        0x2a,       0x0,        0x0,        0x0,       0x0,        0x0,        0x23,       0x10000,
    0x0,        0x0,        0x0,        0x0,        0x0,       0x0,        0x0,        0x0,        0x0,
    0x28,       0x29,       0x0,        0x0,        0x4000000, 0x4000000,  0x80000,    0x80002,    0x80000000,
    0x80001,    0x80000200, 0x0,        0x0,        0x0,       0x28,       0x29,       0x20000,    0x20002,
    0x0,        0x0,        0x0,        0x0,        0x10000,   0x20001,    0x10000,    0x80003,    0x8000003,
    0x20004,    0x0,        0x0,        0x50010,    0x50011,   0x0,        0x0,        0x0,        0x0,
    0x0,        0x0,        0x0,        0x10000,    0x0,       0x0,        0x0,        0x0,        0x1000000,
    0x1000001,  0x50000,    0x50001,    0x50002,    0x50003,   0x50004,    0x50005,    0x50006,    0x50007,
    0x50008,    0x50009,    0x5000a,    0x5000b,    0x5000c,   0x5000d,    0x5000e,    0x5000f,    0x100000,
    0x100001,   0x100002,   0x100003,   0x100004,   0x100005,  0x100006,   0x100007,   0x100008,   0x100009,
    0x10000a,   0x10000b,   0x10000c,   0x10000d,   0x10000e,  0x10000f,   0x0,        0x0,        0x0,
    0x0,        0x0,        0x0,        0x10000,    0x0,       0x20000,    0x20000,    0x20000,    0x0,
    0x0,        0x0,        0x0,        0x0,        0x1010020, 0x1010021,  0x1010028,  0x101002a,  0x1010024,
    0x101002c,  0x101002e,  0x101002e,  0x1010026,  0x1010027, 0x1010035,  0x1010037,  0x101003f,  0x101003f,
    0x101001c,  0x101001d,  0x1010022,  0x1010023,  0x1010029, 0x101002b,  0x1010025,  0x101002d,  0x101002f,
    0x101002f,  0x1010026,  0x1010027,  0x1010031,  0x1010033, 0x101003f,  0x101003f,  0x1010010,  0x1010012,
    0x0,        0x1010039,  0x101003b,  0x2000000,  0x2000000, 0x101003f,  0x1010030,  0x1010032,  0x1010038,
    0x101003a,  0x1010036,  0x101003e,  0x101003c,  0x101003d, 0x1010004,  0x1010005,  0x1010018,  0x101001a,
    0x0,        0x0,        0x0,        0x0,        0x0,       0x0,        0x0,        0x0,        0x0,
    0x1010008,  0x101000c,  0x101000a,  0x1010000,  0x1010001, 0x20040030, 0x20040031, 0x20040032, 0x20040033,
    0x20040034, 0x20040035, 0x20040036, 0x20040037, 0x0,       0x0,        0x0,        0x1010009,  0x101000d,
    0x101000b,  0x1010002,  0x1010003,  0x1010088,  0x101008c, 0x101008a,  0x1010048,  0x101004c,  0x101004a,
    0x1010075,  0x1010077,  0x1010040,  0x1010041,  0x10100b5, 0x10100b7,  0x1010080,  0x1010081,  0x1010084,
    0x1010085,  0x1010089,  0x101008d,  0x101008b,  0x1010049, 0x101004d,  0x101004b,  0x1010071,  0x1010073,
    0x1010042,  0x1010043,  0x10100b1,  0x10100b3,  0x1010082, 0x1010083,  0x1010044,  0x1010045,  0x0,
    0x0,        0x0,        0x0,        0x1010060,  0x1010061, 0x1010064,  0x1010068,  0x101006c,  0x101006a,
    0x10100a0,  0x10100a1,  0x10100a5,  0x10100a8,  0x10100ac, 0x10100aa,  0x0,        0x0,        0x0,
    0x0,        0x1010062,  0x1010063,  0x1010065,  0x1010069, 0x101006d,  0x101006b,  0x10100a2,  0x10100a3,
    0x10100a4,  0x10100a9,  0x10100ad,  0x10100ab,
};
u8 gQuadGridFlags[2];
s32 gHorizontalScrollOffset;
u8 gLineScrollBufferIndex;
u8 gAttributePageIndicesByTileValue[8] = {0x0, 0xf0, 0xf1, 0xf2, 0xf3, 0xf4, 0x0, 0x0};
u8 gQuadGridTileListValues[4] = {0x78, 0x79, 0x79, 0x0};
u16 gBg2TenImageIndices[10] = {
    0x0, 0x2, 0x4, 0x6, 0x8, 0xa, 0x8, 0x6, 0x4, 0x2,
};
LineScrollRow gBg3LineScrollRowsKind7[1] = {
    {0x7fff, {}, 0x400, 0x2, {}},
};
u16 gImageSetOffsets[8] = {
    0x28, 0x2c, 0x30, 0x34, 0xa0, 0xa4, 0xa8, 0xac,
};
s32 gDisplayLayerMask;
u8 *gSavedBg3ScreenBySlot[2];
u16 gQuadGridCreateCount;
u8 gTileMapViewEnabled;
u16 gBg3SequenceLengths[4] = {0x16, 0x10, 0x2, 0x0};
u16 gBg3SequenceImageTable2[2] = {0x4, 0x5};
u16 gFlagFadeCharOffsets[4] = {0x9680, 0x8680, 0x7680, 0x0};
u16 gBg3FourTileImageOffsets[4] = {0x0, 0x6, 0x20, 0x26};
inline RandomTileValueFn TileMapView::HandlerForGroup2(s32 use) {
    return use == HANDLER_REPLACE_FOUR_TILE_VALUES_AT_RANDOM2 ? &TileMapView::ReplaceFourTileValuesAtRandom
                                                              : &TileMapView::ReplaceSixTileValuesAtRandom2;
}
u16 gPaletteCycleStepOffsets[6] = {
    0x0, 0x1, 0x2, 0x3, 0x2, 0x1,
};
LineScrollRow gBg3LineScrollRowsKind8[3] = {
    {0x138, {}, 0x400, 0x2, {}},
    {0x158, {}, 0x200, 0x3, {}},
    {0x7fff, {}, 0x1000, 0x0, {}},
};
u16 gTileShapeRowMasks[1088] = {
    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,
    0x0,    0x0,    0xffff, 0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,
    0x0,    0x0,    0x0,    0x0,    0xffff, 0xffff, 0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,
    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0xffff, 0xffff, 0xffff, 0x0,    0x0,    0x0,    0x0,    0x0,
    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0xffff, 0xffff, 0xffff, 0xffff, 0x0,    0x0,
    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0xffff, 0xffff, 0xffff, 0xffff,
    0xffff, 0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0xffff, 0xffff,
    0xffff, 0xffff, 0xffff, 0xffff, 0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,
    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,
    0x0,    0x0,    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0x0,    0x0,    0x0,    0x0,
    0x0,    0x0,    0x0,    0x0,    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0x0,
    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
    0xffff, 0xffff, 0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0x0,    0x0,    0x0,    0x0,    0x0,    0xffff, 0xffff, 0xffff, 0xffff,
    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0x0,    0x0,    0x0,    0x0,    0xffff, 0xffff,
    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0x0,    0x0,    0x0,
    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
    0x0,    0x0,    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
    0xffff, 0xffff, 0xffff, 0x0,    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0x0,    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0x0,    0x0,    0xffff, 0xffff, 0xffff, 0xffff,
    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0x0,    0x0,    0x0,    0xffff,
    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0x0,    0x0,
    0x0,    0x0,    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
    0x0,    0x0,    0x0,    0x0,    0x0,    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
    0xffff, 0xffff, 0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
    0xffff, 0xffff, 0xffff, 0xffff, 0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0xffff, 0xffff, 0xffff,
    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,
    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0x0,    0x0,    0x0,    0x0,    0x0,    0x0,
    0x0,    0x0,    0x0,    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0x0,    0x0,    0x0,    0x0,
    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0x0,    0x0,
    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0xffff, 0xffff,
    0xffff, 0xffff, 0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,
    0x0,    0xffff, 0xffff, 0xffff, 0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,
    0x0,    0x0,    0x0,    0x0,    0xffff, 0xffff, 0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,
    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0x0,    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0x7fff, 0x7fff, 0x7fff, 0x7fff,
    0x7fff, 0x7fff, 0x7fff, 0x7fff, 0x7fff, 0x7fff, 0x7fff, 0x7fff, 0x7fff, 0x7fff, 0x7fff, 0x7fff, 0x3fff, 0x3fff,
    0x3fff, 0x3fff, 0x3fff, 0x3fff, 0x3fff, 0x3fff, 0x3fff, 0x3fff, 0x3fff, 0x3fff, 0x3fff, 0x3fff, 0x3fff, 0x3fff,
    0x1fff, 0x1fff, 0x1fff, 0x1fff, 0x1fff, 0x1fff, 0x1fff, 0x1fff, 0x1fff, 0x1fff, 0x1fff, 0x1fff, 0x1fff, 0x1fff,
    0x1fff, 0x1fff, 0xfff,  0xfff,  0xfff,  0xfff,  0xfff,  0xfff,  0xfff,  0xfff,  0xfff,  0xfff,  0xfff,  0xfff,
    0xfff,  0xfff,  0xfff,  0xfff,  0x7ff,  0x7ff,  0x7ff,  0x7ff,  0x7ff,  0x7ff,  0x7ff,  0x7ff,  0x7ff,  0x7ff,
    0x7ff,  0x7ff,  0x7ff,  0x7ff,  0x7ff,  0x7ff,  0x3ff,  0x3ff,  0x3ff,  0x3ff,  0x3ff,  0x3ff,  0x3ff,  0x3ff,
    0x3ff,  0x3ff,  0x3ff,  0x3ff,  0x3ff,  0x3ff,  0x3ff,  0x3ff,  0x1ff,  0x1ff,  0x1ff,  0x1ff,  0x1ff,  0x1ff,
    0x1ff,  0x1ff,  0x1ff,  0x1ff,  0x1ff,  0x1ff,  0x1ff,  0x1ff,  0x1ff,  0x1ff,  0xff,   0xff,   0xff,   0xff,
    0xff,   0xff,   0xff,   0xff,   0xff,   0xff,   0xff,   0xff,   0xff,   0xff,   0xff,   0xff,   0x7f,   0x7f,
    0x7f,   0x7f,   0x7f,   0x7f,   0x7f,   0x7f,   0x7f,   0x7f,   0x7f,   0x7f,   0x7f,   0x7f,   0x7f,   0x7f,
    0x3f,   0x3f,   0x3f,   0x3f,   0x3f,   0x3f,   0x3f,   0x3f,   0x3f,   0x3f,   0x3f,   0x3f,   0x3f,   0x3f,
    0x3f,   0x3f,   0x1f,   0x1f,   0x1f,   0x1f,   0x1f,   0x1f,   0x1f,   0x1f,   0x1f,   0x1f,   0x1f,   0x1f,
    0x1f,   0x1f,   0x1f,   0x1f,   0xf,    0xf,    0xf,    0xf,    0xf,    0xf,    0xf,    0xf,    0xf,    0xf,
    0xf,    0xf,    0xf,    0xf,    0xf,    0xf,    0x7,    0x7,    0x7,    0x7,    0x7,    0x7,    0x7,    0x7,
    0x7,    0x7,    0x7,    0x7,    0x7,    0x7,    0x7,    0x7,    0x3,    0x3,    0x3,    0x3,    0x3,    0x3,
    0x3,    0x3,    0x3,    0x3,    0x3,    0x3,    0x3,    0x3,    0x3,    0x3,    0x1,    0x1,    0x1,    0x1,
    0x1,    0x1,    0x1,    0x1,    0x1,    0x1,    0x1,    0x1,    0x1,    0x1,    0x1,    0x1,    0xffff, 0xffff,
    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
    0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000,
    0x8000, 0x8000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000,
    0xc000, 0xc000, 0xc000, 0xc000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000,
    0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xf000, 0xf000, 0xf000, 0xf000, 0xf000, 0xf000, 0xf000, 0xf000,
    0xf000, 0xf000, 0xf000, 0xf000, 0xf000, 0xf000, 0xf000, 0xf000, 0xf800, 0xf800, 0xf800, 0xf800, 0xf800, 0xf800,
    0xf800, 0xf800, 0xf800, 0xf800, 0xf800, 0xf800, 0xf800, 0xf800, 0xf800, 0xf800, 0xfc00, 0xfc00, 0xfc00, 0xfc00,
    0xfc00, 0xfc00, 0xfc00, 0xfc00, 0xfc00, 0xfc00, 0xfc00, 0xfc00, 0xfc00, 0xfc00, 0xfc00, 0xfc00, 0xfe00, 0xfe00,
    0xfe00, 0xfe00, 0xfe00, 0xfe00, 0xfe00, 0xfe00, 0xfe00, 0xfe00, 0xfe00, 0xfe00, 0xfe00, 0xfe00, 0xfe00, 0xfe00,
    0xff00, 0xff00, 0xff00, 0xff00, 0xff00, 0xff00, 0xff00, 0xff00, 0xff00, 0xff00, 0xff00, 0xff00, 0xff00, 0xff00,
    0xff00, 0xff00, 0xff80, 0xff80, 0xff80, 0xff80, 0xff80, 0xff80, 0xff80, 0xff80, 0xff80, 0xff80, 0xff80, 0xff80,
    0xff80, 0xff80, 0xff80, 0xff80, 0xffc0, 0xffc0, 0xffc0, 0xffc0, 0xffc0, 0xffc0, 0xffc0, 0xffc0, 0xffc0, 0xffc0,
    0xffc0, 0xffc0, 0xffc0, 0xffc0, 0xffc0, 0xffc0, 0xffe0, 0xffe0, 0xffe0, 0xffe0, 0xffe0, 0xffe0, 0xffe0, 0xffe0,
    0xffe0, 0xffe0, 0xffe0, 0xffe0, 0xffe0, 0xffe0, 0xffe0, 0xffe0, 0xfff0, 0xfff0, 0xfff0, 0xfff0, 0xfff0, 0xfff0,
    0xfff0, 0xfff0, 0xfff0, 0xfff0, 0xfff0, 0xfff0, 0xfff0, 0xfff0, 0xfff0, 0xfff0, 0xfff8, 0xfff8, 0xfff8, 0xfff8,
    0xfff8, 0xfff8, 0xfff8, 0xfff8, 0xfff8, 0xfff8, 0xfff8, 0xfff8, 0xfff8, 0xfff8, 0xfff8, 0xfff8, 0xfffc, 0xfffc,
    0xfffc, 0xfffc, 0xfffc, 0xfffc, 0xfffc, 0xfffc, 0xfffc, 0xfffc, 0xfffc, 0xfffc, 0xfffc, 0xfffc, 0xfffc, 0xfffc,
    0xfffe, 0xfffe, 0xfffe, 0xfffe, 0xfffe, 0xfffe, 0xfffe, 0xfffe, 0xfffe, 0xfffe, 0xfffe, 0xfffe, 0xfffe, 0xfffe,
    0xfffe, 0xfffe, 0x1,    0x3,    0x7,    0xf,    0x1f,   0x3f,   0x7f,   0xff,   0x1ff,  0x3ff,  0x7ff,  0xfff,
    0x1fff, 0x3fff, 0x7fff, 0xffff, 0xffff, 0x7fff, 0x3fff, 0x1fff, 0xfff,  0x7ff,  0x3ff,  0x1ff,  0xff,   0x7f,
    0x3f,   0x1f,   0xf,    0x7,    0x3,    0x1,    0x8000, 0xc000, 0xe000, 0xf000, 0xf800, 0xfc00, 0xfe00, 0xff00,
    0xff80, 0xffc0, 0xffe0, 0xfff0, 0xfff8, 0xfffc, 0xfffe, 0xffff, 0xffff, 0xfffe, 0xfffc, 0xfff8, 0xfff0, 0xffe0,
    0xffc0, 0xff80, 0xff00, 0xfe00, 0xfc00, 0xf800, 0xf000, 0xe000, 0xc000, 0x8000,
};
LineScrollRow gBg3LineScrollRowsKind5[2] = {
    {0x1b8, {}, 0x200, 0x2, {}},
    {0x7fff, {}, 0x500, 0x3, {}},
};
s32 gScrollEdgeY[2];
inline TileMapViewIndexFn TileMapView::HandlerForGroup3(s32 use) {
    return use == HANDLER_TILE_MAP_VIEW_REFRESH_BG3_FROM_TOP ? &TileMapView::TileMapViewRefreshBg3FromTop
                                                             : &TileMapView::RefreshBg1FromTop;
}
u8 gTileMapViewVisible;
u8 gUnreadSlotExecuteBlocked[2];
u8 gQuadGridValuesTile5b0[12] = {
    0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x8b, 0x8c, 0x8d, 0x8e,
};
LineScrollRow gBg3LineScrollRowsKind18[2] = {
    {0x167, {}, 0x400, 0x2, {}},
    {0x7fff, {}, 0x700, 0x3, {}},
};
u8 gScrollEdgeKind[2];
u16 gFileAndHandlerTableIndex;
u16 gBg3EntryScreenIndices[16];
u16 gBg3SequenceFrameTable0[2] = {0xa, 0xa};
s32 gFocusCenterX;
LineScrollRow gBg1LineScrollRowsKind2[1] = {
    {0x7fff, {}, 0x1000, 0x1, {}},
};
s32 gSlotRectLeftRightFixed[2][2];
u8 gPhaseRampState;
u16 gFiveTileImageOffsets[8] = {
    0x0, 0x4, 0x8, 0xc, 0x50, 0x54, 0x58, 0x5c,
};
s32 gFocusCenterY;
LineScrollRow gBg1LineScrollRowsKind9[2] = {
    {0x168, {}, 0x200, 0x2, {}},
    {0x7fff, {}, 0x1000, 0x0, {}},
};
s32 gLeftScrollBounds[2];
LineScrollRow gBg1LineScrollRowsKind11[3] = {
    {0x147, {}, 0x200, 0x4, {}},
    {0x18f, {}, 0x100, 0x5, {}},
    {0x7fff, {}, 0x1000, 0x0, {}},
};
u8 gRegionTransitionRecordNumber[2];
s32 gSlotTopBounds[2];
LineScrollRow gBg1LineScrollRowsKind19[4] = {
    {0x127, {}, 0x600, 0x2, {}},
    {0x156, {}, 0x400, 0x3, {}},
    {0x177, {}, 0x200, 0x4, {}},
    {0x7fff, {}, 0x1000, 0x0, {}},
};
u8 gUnreadFlagRampMask;
s32 gViewShakeDirections[8][2] = {
    {0x0, 0x1}, {0x1, 0x1}, {0x1, 0x0}, {0x1, -0x1}, {0x0, -0x1}, {-0x1, -0x1}, {-0x1, 0x0}, {-0x1, 0x1},
};
s32 gVerticalScrollOffsets[2];
TileMapView *gTileMapView;
u16 gBg3SequenceFrameTable2[2] = {0x14, 0x30};
u8 gDeathStartedForScroll[2];
u16 gBg1LineScrollKinds[2];
s32 gSlotRectTopBottomNegatedFixed[2][2];
u8 gHorizontalToTargetActive;
LineScrollRow gBg3LineScrollRowsKind11[3] = {
    {0xff, {}, 0x400, 0x2, {}},
    {0x14f, {}, 0x300, 0x3, {}},
    {0x7fff, {}, 0x1000, 0x0, {}},
};
s32 gScrollTargetX;
u8 gViewScrollMode;
u8 gRegionMovePending[2];
u8 gScrollCatchUpRequested[2];
s32 gZoom[2];
s32 gViewLeft[2];
LineScrollRow gBg3LineScrollRowsKind2[1] = {
    {0x7fff, {}, 0x1000, 0x1, {}},
};
LineScrollRow gBg1LineScrollRowsKind12[3] = {
    {0x147, {}, 0x400, 0x2, {}},
    {0x167, {}, 0x200, 0x3, {}},
    {0x7fff, {}, 0x1000, 0x0, {}},
};
LineScrollRow gBg3LineScrollRowsKind9[2] = {
    {0x148, {}, 0x400, 0x2, {}},
    {0x7fff, {}, 0x1000, 0x0, {}},
};
LineScrollRow gBg3LineScrollRowsKind12[2] = {
    {0x13f, {}, 0x400, 0x2, {}},
    {0x7fff, {}, 0x1000, 0x0, {}},
};
u8 gQuadGridValuesTile300[13] = {
    0x46, 0x47, 0x48, 0x4a, 0x4b, 0x4d, 0x4e, 0x50, 0x51, 0x52, 0x53, 0x55, 0x45,
};
u8 gPendingScreenWriteCount;
LineScrollRow gBg1LineScrollRowsKind6[5] = {
    {0x14f, {}, 0x400, 0x2, {}}, {0x15f, {}, 0x300, 0x3, {}},   {0x16f, {}, 0x200, 0x4, {}},
    {0x177, {}, 0x100, 0x5, {}}, {0x7fff, {}, 0x1000, 0x0, {}},
};
s32 *gFirstBg3LineScrollBuffer;
u16 gBg3SequenceImageTable0[2] = {0x0, 0x1};
LineScrollRow gBg1LineScrollRowsKind16[5] = {
    {0x87, {}, 0x100, 0x2, {}},  {0xf7, {}, 0x200, 0x3, {}},    {0x13f, {}, 0x300, 0x4, {}},
    {0x157, {}, 0x500, 0x5, {}}, {0x7fff, {}, 0x1000, 0x0, {}},
};
u32 gEntryOffsetsFileIds[76] = {
    0x274, 0xc301028c, 0x27c,      0x260, 0x26c, 0x2ae, 0x27c, 0x2b0,      0x274,      0x29e,      0x29e,
    0x298, 0x273,      0x262,      0x262, 0x2a0, 0x2a4, 0x280, 0xc401027f, 0x298,      0x29d,      0x270,
    0x2a4, 0x292,      0x2a3,      0x2a3, 0x280, 0x28c, 0x280, 0xc6040296, 0x294,      0x2b2,      0x28c,
    0x262, 0x274,      0xc102025d, 0x25b, 0x266, 0x268, 0x284, 0x276,      0xc301028c, 0x2a6,      0x2a8,
    0x2aa, 0x287,      0x2ac,      0x283, 0x29e, 0x289, 0x262, 0x298,      0x27c,      0x27c,      0x298,
    0x264, 0x2a0,      0x2ae,      0x28e, 0x26b, 0x29b, 0x28b, 0x289,      0x27b,      0x29d,      0x279,
    0x29d, 0x270,      0x270,      0x270, 0x270, 0x270, 0x270, 0x25f,      0x26f,      0xc2010274,
};
void *gNeverAssignedBuffer;
inline TileMapViewVoidNoArgFn TileMapView::HandlerForGroup4(s32 use) {
    return use == HANDLER_CYCLE_BG3_FOUR_TILE_IMAGES    ? &TileMapView::CycleBg3FourTileImages
           : use == HANDLER_ADVANCE_BG3_IMAGE_SEQUENCE2 ? &TileMapView::AdvanceBg3ImageSequence
           : use == HANDLER_ADVANCE_BG3_IMAGE_SEQUENCE  ? &TileMapView::AdvanceBg3ImageSequence
                                                        : &TileMapView::CycleBg3FiveTileImageSet;
}
inline TileMapViewIndexFn TileMapView::HandlerForGroup5(s32 use) {
    return use == HANDLER_REFRESH_BG1_FROM_BOTTOM ? &TileMapView::RefreshBg1FromBottom
                                                  : &TileMapView::RefreshBg1FromBottomAndBg1Control;
}
u16 *gTilePages[128];
u16 gTileColumnBitMasks[16] = {
    0x8000, 0x4000, 0x2000, 0x1000, 0x800, 0x400, 0x200, 0x100, 0x80, 0x40, 0x20, 0x10, 0x8, 0x4, 0x2, 0x1,
};
LineScrollRow gBg3LineScrollRowsKind15[3] = {
    {0xf7, {}, 0x600, 0x2, {}},
    {0x137, {}, 0x800, 0x2, {}},
    {0x7fff, {}, 0x1000, 0x0, {}},
};
inline TileMapViewVoidNoArgFn TileMapView::HandlerForGroup6(s32 use) {
    return use == HANDLER_CYCLE_BG1_FOUR_TILE_IMAGE_SET          ? &TileMapView::CycleBg1FourTileImageSet
           : use == HANDLER_ADVANCE_BG2_IMAGE_PHASES             ? &TileMapView::AdvanceBg2ImagePhases
           : use == HANDLER_CYCLE_INDEX_EVERY_EIGHT_CALLS3       ? &TileMapView::CycleIndexEveryEightCalls
           : use == HANDLER_CYCLE_BG1_THREE_TILE_IMAGE_SET_LOW2  ? &TileMapView::CycleBg1ThreeTileImageSetLow
           : use == HANDLER_CYCLE_INDEX_EVERY_EIGHT_CALLS2       ? &TileMapView::CycleIndexEveryEightCalls
           : use == HANDLER_CYCLE_BG1_THREE_TILE_IMAGE_SET_HIGH  ? &TileMapView::CycleBg1ThreeTileImageSetHigh
           : use == HANDLER_CYCLE_BG1_THREE_TILE_IMAGE_SET_HIGH2 ? &TileMapView::CycleBg1ThreeTileImageSetHigh
           : use == HANDLER_CYCLE_BG1_FOUR_TILE_IMAGES           ? &TileMapView::CycleBg1FourTileImages
           : use == HANDLER_CYCLE_INDEX_EVERY_EIGHT_CALLS4       ? &TileMapView::CycleIndexEveryEightCalls
                                                                 : &TileMapView::CycleIndexEveryEightCalls;
}
Vector gSlotViewVelocity[2];
BoundsRect gSlotZoomBoundsRect[2];
s32 gUnreadNegatedVerticalScroll[2];
s32 gViewTopBeforeShake[2];
u8 *gFirstPaletteTable;
LineScrollRow gBg1LineScrollRowsKind1[2] = {
    {0x180, {}, 0x1000, 0x1, {}},
    {0x7fff, {}, 0x1a00, 0x0, {}},
};
s32 gParallaxFactors[16] = {
    0x1000, 0x800,  0x400,  0x200,  0x1333, 0xc00,  0x100,  0x180,
    0x340,  0x1000, 0x1000, 0x1000, 0x1000, 0x2000, 0x4000, 0x8000,
};
LineScrollRow gBg1LineScrollRowsKind3[2] = {
    {0x158, {}, 0x200, 0x2, {}},
    {0x7fff, {}, 0x1000, 0x0, {}},
};
u16 gBg3LineScrollRowListIndices[76] = {
    0x3,  0x0, 0x0, 0x0, 0x7,  0x2, 0x0, 0x0, 0x0, 0x8, 0x8, 0x0, 0xf, 0x0, 0x0, 0x6, 0x0, 0x0, 0x0,
    0x0,  0x0, 0x0, 0x0, 0x0,  0x9, 0x9, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x5, 0x0, 0x0, 0x0, 0xb,
    0x11, 0x0, 0xc, 0x0, 0x0,  0x0, 0x0, 0x0, 0x0, 0x0, 0xe, 0x0, 0x5, 0x0, 0x0, 0x0, 0x0, 0x0, 0x6,
    0x0,  0x0, 0x0, 0x0, 0x12, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
};
LineScrollRow gBg1LineScrollRowsKind15[4] = {
    {0x117, {}, 0x100, 0x2, {}},
    {0x14f, {}, 0x200, 0x3, {}},
    {0x16c, {}, 0x400, 0x3, {}},
    {0x7fff, {}, 0x1000, 0x0, {}},
};
s32 gScrollEdgeX[2];
u8 gPathScrollNextPointIndex[2];
u16 gBg3CycleImageOffsets[8] = {
    0x30, 0x34, 0x38, 0x3c, 0x70, 0x74, 0x78, 0x7c,
};
s32 gViewHeight[2];
u16 *gAttributePages[128];
u16 gBg1ScreenIndexBySlot[2];
u8 gIsAlternateTileMode;
u32 *gTileFlagTable;
u8 gIsAutoScrollActive[2];
u16 gColumnBitMasks[16] = {
    0x8000, 0x4000, 0x2000, 0x1000, 0x800, 0x400, 0x200, 0x100, 0x80, 0x40, 0x20, 0x10, 0x8, 0x4, 0x2, 0x1,
};
inline RandomTileValueFn TileMapView::HandlerForGroup7(s32 use) {
    return use == HANDLER_REPLACE_THREE_TILE_VALUES_AT_RANDOM4 ? &TileMapView::ReplaceThreeTileValuesAtRandom
                                                               : &TileMapView::ReplaceSixTileValuesAtRandom2;
}
ReservedByte gTileMapViewReservedByte;
s32 gViewTop[2];
s32 gViewWidth[2];
u8 gIsAlternateFollowActive[2];
u8 gPaletteCycleMode;
s32 gSurfaceAlpha;
LineScrollRow gBg3LineScrollRowsKind6[3] = {
    {0x130, {}, 0x600, 0x2, {}},
    {0x140, {}, 0x500, 0x3, {}},
    {0x7fff, {}, 0x1000, 0x0, {}},
};
s32 gViewLeftBeforeShake[2];
TileMapViewIndexFn gBg1VerticalModeHandlers[6] = {
    &TileMapView::TileMapViewRefreshBg1FromBottom,
    TileMapView::HandlerForGroup10(HANDLER_TILE_MAP_VIEW_REFRESH_BG1_FROM_TOP),
    TileMapView::HandlerForGroup5(HANDLER_REFRESH_BG1_FROM_BOTTOM),
    TileMapView::HandlerForGroup3(HANDLER_REFRESH_BG1_FROM_TOP),
    TileMapView::HandlerForGroup5(HANDLER_REFRESH_BG1_FROM_BOTTOM_AND_BG1_CONTROL),
    TileMapView::HandlerForGroup10(HANDLER_REFRESH_BG1_FROM_TOP_AND_BG1_CONTROL),
};
TileMapViewIndexFn gBg3VerticalModeHandlers[6] = {
    TileMapView::HandlerForGroup10(HANDLER_TILE_MAP_VIEW_REFRESH_BG3_FROM_BOTTOM),
    TileMapView::HandlerForGroup3(HANDLER_TILE_MAP_VIEW_REFRESH_BG3_FROM_TOP),
    TileMapView::HandlerForGroup10(HANDLER_REFRESH_BG3_FROM_BOTTOM),
    TileMapView::HandlerForGroup10(HANDLER_REFRESH_BG3_FROM_TOP),
    &TileMapView::RefreshBg3FromBottomCopyHalves,
    TileMapView::HandlerForGroup10(HANDLER_REFRESH_BG3_FROM_TOP_COPY_HALVES),
};
u16 *gSecondBg1LineScrollBuffer;
s32 gSurfaceHeights[2];
u8 *gFileLoadBuffer = hw_vram;  // PORT: was 0x06000000
u8 gRegionEntryPassCount[2];
u8 *gQuadGridCellValues;
LineScrollRow gBg1LineScrollRowsKind17[3] = {
    {0x15f, {}, 0x200, 0x2, {}},
    {0x187, {}, 0x100, 0x3, {}},
    {0x7fff, {}, 0x1000, 0x0, {}},
};
s32 gUnreadFixedOne;
u8 gPathScrollResetFlags[2];
LineScrollRow gBg1LineScrollRowsKind10[5] = {
    {0xe7, {}, 0x400, 0x2, {}},  {0x107, {}, 0x300, 0x3, {}},   {0x14f, {}, 0x200, 0x4, {}},
    {0x15f, {}, 0x100, 0x5, {}}, {0x7fff, {}, 0x1000, 0x0, {}},
};
u16 gListedTileValues[24] = {
    0x1a5, 0x1b4, 0x1b5, 0x1ae, 0x1be, 0x1bf, 0x0,   0x0,   0x1a7, 0x1b6, 0x1b7,  0x1ac,
    0x1bc, 0x1bd, 0x0,   0x0,   0x1a9, 0x1b8, 0x1b9, 0x1aa, 0x1ba, 0x1bb, 0xffff, 0x0,
};
LineScrollRow gBg1LineScrollRowsKind20[1] = {
    {0x7fff, {}, -0x800, 0x2, {}},
};
u16 gListedScreenIndices[14] = {
    0x1, 0x2d, 0x27, 0x29, 0x2d, 0x2f, 0x31, 0x37, 0x3a, 0x3d, 0x3e, 0x3f, 0x41, 0x4c,
};
s32 gBottomBoundOverrides[2];
u16 *gTileChangeFlagTables[4];
LineScrollRow gBg1LineScrollRowsKind13[5] = {
    {0x17f, {}, 0x400, 0x2, {}}, {0x187, {}, 0x300, 0x3, {}},   {0x18f, {}, 0x200, 0x4, {}},
    {0x197, {}, 0x100, 0x5, {}}, {0x7fff, {}, 0x1000, 0x0, {}},
};
u16 gBg1SixTileImageOffsets[8] = {
    0x0, 0x4, 0x8, 0xc, 0x60, 0x64, 0x68, 0x6c,
};
inline RandomTileValueFn TileMapView::HandlerForGroup8(s32 use) {
    return use == HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM     ? &TileMapView::ReplaceSixTileValuesAtRandom
           : use == HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM23 ? &TileMapView::ReplaceSixTileValuesAtRandom2
           : use == HANDLER_REPLACE_SIX_AND_HIGH_TILE_VALUES_AT_RANDOM
               ? &TileMapView::ReplaceSixAndHighTileValuesAtRandom
           : use == HANDLER_REPLACE_TILE_FROM_VIEW_TABLE_AT_RANDOM5 ? &TileMapView::ReplaceTileFromViewTableAtRandom
           : use == HANDLER_REPLACE_TILE_FROM_VIEW_TABLE_AT_RANDOM4 ? &TileMapView::ReplaceTileFromViewTableAtRandom
           : use == HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM24     ? &TileMapView::ReplaceSixTileValuesAtRandom2
           : use == HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM26     ? &TileMapView::ReplaceSixTileValuesAtRandom2
           : use == HANDLER_REPLACE_SIX_AND_HIGH_TILE_VALUES_AT_RANDOM3
               ? &TileMapView::ReplaceSixAndHighTileValuesAtRandom
           : use == HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM3      ? &TileMapView::ReplaceSixTileValuesAtRandom
           : use == HANDLER_REPLACE_THREE_TILE_VALUES_AT_RANDOM     ? &TileMapView::ReplaceThreeTileValuesAtRandom
           : use == HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM10     ? &TileMapView::ReplaceSixTileValuesAtRandom
           : use == HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM14     ? &TileMapView::ReplaceSixTileValuesAtRandom
           : use == HANDLER_REPLACE_TILE_FROM_VIEW_TABLE_AT_RANDOM3 ? &TileMapView::ReplaceTileFromViewTableAtRandom
           : use == HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM12     ? &TileMapView::ReplaceSixTileValuesAtRandom
                                                                    : &TileMapView::ReplaceSixTileValuesAtRandom;
}
u16 gTileValueTable[140] = {
    0x0,  0x18, 0x50, 0x55, 0x94, 0x22, 0x29, 0x16, 0x17, 0x1c, 0x47, 0x54, 0x5f, 0x28, 0x1,  0xb3, 0x2d, 0x1d,
    0x3c, 0x8,  0x19, 0x70, 0x71, 0x80, 0x81, 0x72, 0x82, 0x73, 0x83, 0x8a, 0x8b, 0x74, 0x84, 0x75, 0x85, 0x7a,
    0x7b, 0x9e, 0x9f, 0xbe, 0xbf, 0xae, 0xaf, 0xab, 0xbb, 0xac, 0xbc, 0xad, 0xbd, 0x76, 0x77, 0x86, 0x87, 0x78,
    0x79, 0x88, 0x89, 0xe4, 0xe5, 0xf4, 0xf5, 0xe7, 0xf7, 0xe9, 0xfa, 0xd6, 0xd7, 0xe6, 0xf6, 0xe8, 0xf8, 0xc6,
    0xc7, 0xde, 0xdf, 0xd8, 0xd9, 0xc8, 0xc9, 0xc3, 0xd3, 0xc4, 0xd4, 0xc5, 0xd5, 0xea, 0xeb, 0xfa, 0xfb, 0xed,
    0xfd, 0xef, 0xff, 0xda, 0xdb, 0xfc, 0xec, 0xee, 0xfe, 0xca, 0xcb, 0xce, 0xcf, 0xdc, 0xdd, 0xcc, 0xcd, 0xc0,
    0xd0, 0xc1, 0xd1, 0xc2, 0xd2, 0x96, 0x97, 0x98, 0x99, 0x9c, 0x9d, 0x91, 0x92, 0x7e, 0x7f, 0x8e, 0x8f, 0xa0,
    0xa1, 0x9a, 0x9b, 0x1b, 0x30, 0x31, 0x2b, 0x2a, 0x2e, 0x2f, 0x66, 0x68, 0x69, 0x6a,
};
u8 gQuadGridValuesTile70[144] = {
    0xc,  0xe,  0x11, 0x13, 0xb,  0x14, 0x8,  0xa,  0x4,  0x6,  0x17, 0x18, 0x57, 0x59, 0x73, 0x76, 0x1,  0x2,
    0x10, 0x12, 0xd,  0xf,  0x7,  0x9,  0x3,  0x5,  0x15, 0x16, 0x56, 0x58, 0x74, 0x6d, 0x0,  0x6b, 0x6c, 0x0,
    0x0,  0x77, 0x74, 0x6d, 0x70, 0x71, 0x72, 0x75, 0x73, 0x76, 0xb,  0xd,  0x70, 0x71, 0x0,  0x0,  0x0,  0x0,
    0x0,  0x0,  0x0,  0x0,  0x0,  0x11, 0x14, 0x13, 0xc,  0xe,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,
    0x0,  0x0,  0x0,  0x10, 0xf,  0x12, 0x1,  0x2,  0x39, 0x3c, 0x3b, 0x25, 0x28, 0x27, 0x2b, 0x2c, 0x20, 0x22,
    0x3f, 0x40, 0x34, 0x36, 0x33, 0x35, 0x38, 0x37, 0x3a, 0x24, 0x23, 0x26, 0x29, 0x2a, 0x1d, 0x1e, 0x3d, 0x3e,
    0x31, 0x32, 0x1f, 0x21, 0x0,  0x0,  0x0,  0x0,  0x20, 0x22, 0x1f, 0x25, 0x28, 0x27, 0x34, 0x36, 0x35, 0x39,
    0x3c, 0x3b, 0x0,  0x0,  0x0,  0x0,  0x1d, 0x1e, 0x21, 0x24, 0x23, 0x26, 0x31, 0x32, 0x33, 0x38, 0x37, 0x3a,
};
u16 gThreeRandomTileValues[4] = {0x100, 0x101, 0x102, 0x100};
LineScrollRow gBg3LineScrollRowsKind14[3] = {
    {0x27, {}, 0x400, 0x2, {}},
    {0x37, {}, 0x200, 0x3, {}},
    {0x7fff, {}, 0x1000, 0x0, {}},
};
s32 gSFlagPosX;
inline TileMapViewIndexFn TileMapView::HandlerForGroup9(s32 use) {
    return use == HANDLER_ADVANCE_ROTATION_AND_START_SOUND ? &TileMapView::AdvanceRotationAndStartSound
           : use == HANDLER_APPROACH_ZERO_OFFSETS          ? &TileMapView::ApproachZeroOffsets
                                                           : &TileMapView::ToggleMirrorAndBuildScreen;
}
s32 gZoomFactorMax[2];
u16 gBg3LineScrollKinds[2];
u32 gAttributePageFileIds[6] = {
    0xc5170057, 0xc5140054, 0xc5160056, 0xc5150055, 0xc5190059, 0xc5180058,
};
LineScrollRow gBg1LineScrollRowsKind21[4] = {
    {0xd7, {}, 0x200, 0x2, {}},
    {0x13f, {}, 0x400, 0x3, {}},
    {0x157, {}, 0x600, 0x4, {}},
    {0x7fff, {}, 0x1000, 0x0, {}},
};
u16 *gBg3SequenceFrameTables[4] = {
    gBg3SequenceFrameTable0,
    gBg3SequenceFrameTable1,
    gBg3SequenceFrameTable2,
    gBg3SequenceFrameTable0,
};
u8 gQuadGridValuesTile315[9] = {
    0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a,
};
u16 gGlobalTimerCycle;
u8 *gSecondPaletteTable;
u16 gBg1LineScrollRowListIndices[76] = {
    0x3,  0x0, 0x0,  0x0, 0x7, 0x2, 0x0, 0x0, 0x13, 0x0,  0x0,  0x0,  0xf,  0x4,  0x0,  0x6,  0x1, 0xa, 0x10,
    0x0,  0x0, 0x14, 0x0, 0x0, 0x9, 0x9, 0xb, 0x0,  0x10, 0x0,  0x0,  0x0,  0x0,  0x0,  0x15, 0x0, 0x0, 0xb,
    0x11, 0x0, 0xc,  0x0, 0xd, 0xd, 0xd, 0x0, 0xd,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0, 0x0, 0x6,
    0x0,  0x0, 0x0,  0x0, 0x0, 0x0, 0x0, 0x0, 0x0,  0x0,  0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x0, 0x0, 0x0,
};
s32 gInverseZoom[2];
u32 gListedTileFlagValues[6] = {
    0x10000, 0x800000a, 0x10000, 0x10000, 0x10000, 0x8000005,
};
inline TileMapViewIndexFn TileMapView::HandlerForGroup10(s32 use) {
    return use == HANDLER_TILE_MAP_VIEW_REFRESH_BG1_FROM_TOP      ? &TileMapView::TileMapViewRefreshBg1FromTop
           : use == HANDLER_REFRESH_BG1_FROM_TOP_AND_BG1_CONTROL  ? &TileMapView::RefreshBg1FromTopAndBg1Control
           : use == HANDLER_TILE_MAP_VIEW_REFRESH_BG3_FROM_BOTTOM ? &TileMapView::TileMapViewRefreshBg3FromBottom
           : use == HANDLER_REFRESH_BG3_FROM_BOTTOM               ? &TileMapView::RefreshBg3FromBottom
           : use == HANDLER_REFRESH_BG3_FROM_TOP_COPY_HALVES      ? &TileMapView::RefreshBg3FromTopCopyHalves
                                                                  : &TileMapView::RefreshBg3FromTop;
}
LineScrollRow gBg3LineScrollRowsKind3[2] = {
    {0x158, {}, 0x400, 0x2, {}},
    {0x7fff, {}, 0x1000, 0x0, {}},
};
TileMapViewVoidNoArgFn gBg1ScreenHandlers[76] = {
    0,
    TileMapView::HandlerForGroup6(HANDLER_CYCLE_BG1_THREE_TILE_IMAGE_SET_LOW2),
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    TileMapView::HandlerForGroup6(HANDLER_CYCLE_BG1_FOUR_TILE_IMAGES),
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    TileMapView::HandlerForGroup6(HANDLER_CYCLE_BG1_THREE_TILE_IMAGE_SET_HIGH2),
    0,
    0,
    0,
    0,
    0,
    0,
    TileMapView::HandlerForGroup6(HANDLER_CYCLE_BG1_THREE_TILE_IMAGE_SET_HIGH),
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    TileMapView::HandlerForGroup13(HANDLER_CYCLE_BG1_SIX_TILE_IMAGE_SET),
    0,
    TileMapView::HandlerForGroup6(HANDLER_CYCLE_BG1_FOUR_TILE_IMAGE_SET),
    0,
    0,
    0,
    0,
    0,
    &TileMapView::CycleBg1FiveTileImageSet,
    0,
    0,
    TileMapView::HandlerForGroup11(HANDLER_CYCLE_BG1_THREE_TILE_IMAGE_SET_LOW),
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
};
TileMapViewVoidNoArgFn gFileAndHandlerTableHandlers[76] = {
    0,
    TileMapView::HandlerForGroup11(HANDLER_CYCLE_BG2_SIX_TILE_IMAGES),
    TileMapView::HandlerForGroup6(HANDLER_CYCLE_INDEX_EVERY_EIGHT_CALLS4),
    0,
    0,
    0,
    &TileMapView::CycleIndexEveryEightCalls,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    &TileMapView::CycleIndexEveryEightCalls,
    0,
    0,
    &TileMapView::AdvanceFlagFadeImagesAndBg3Cycle,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    TileMapView::HandlerForGroup6(HANDLER_ADVANCE_BG2_IMAGE_PHASES),
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    TileMapView::HandlerForGroup6(HANDLER_CYCLE_INDEX_EVERY_EIGHT_CALLS3),
    0,
    0,
    0,
    0,
    TileMapView::HandlerForGroup6(HANDLER_CYCLE_INDEX_EVERY_EIGHT_CALLS2),
    TileMapView::HandlerForGroup6(HANDLER_CYCLE_INDEX_EVERY_EIGHT_CALLS),
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
};
u8 gQuadGridValuesTile5f0[9] = {
    0x7a, 0x7b, 0x7c, 0x7d, 0x7e, 0x7f, 0x80, 0x81, 0x82,
};
LineScrollRow *gBg3LineScrollRowLists[21] = {
    0,
    gBg3LineScrollRowsKind2,
    gBg3LineScrollRowsKind3,
    0,
    gBg3LineScrollRowsKind5,
    gBg3LineScrollRowsKind6,
    gBg3LineScrollRowsKind7,
    gBg3LineScrollRowsKind8,
    gBg3LineScrollRowsKind9,
    0,
    gBg3LineScrollRowsKind11,
    gBg3LineScrollRowsKind12,
    0,
    gBg3LineScrollRowsKind14,
    gBg3LineScrollRowsKind15,
    0,
    gBg3LineScrollRowsKind17,
    gBg3LineScrollRowsKind18,
    0,
    0,
    0,
};
s32 gUnreadRightScrollBoundCopy[2];
u8 gGlobalTimerId;
inline TileMapViewVoidNoArgFn TileMapView::HandlerForGroup11(s32 use) {
    return use == HANDLER_CYCLE_BG1_THREE_TILE_IMAGE_SET_LOW ? &TileMapView::CycleBg1ThreeTileImageSetLow
                                                             : &TileMapView::CycleBg2SixTileImages;
}
u16 gTileMapViewTileValueTable[8] = {
    0x100, 0x101, 0x102, 0x103, 0x104, 0x105, 0x100, 0x101,
};
BgScrolls gVerticalScrolls[2];
s32 gScrollLockBits;
u8 *gTileImageFileBuffer;
u8 gIsTilePageRestoreRequested;
u16 gBg1FourTileImageOffsets[8] = {
    0x0, 0x4, 0x8, 0xc, 0x40, 0x44, 0x48, 0x4c,
};
u8 gNegativeYBlockedLatch[2];
TileMapViewVoidNoArgFn gBg3ScreenHandlers[76] = {
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    TileMapView::HandlerForGroup4(HANDLER_CYCLE_BG3_FOUR_TILE_IMAGES),
    0,
    0,
    0,
    0,
    0,
    0,
    TileMapView::HandlerForGroup4(HANDLER_ADVANCE_BG3_IMAGE_SEQUENCE2),
    &TileMapView::AdvanceBg3ImageSequence,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    &TileMapView::CycleBg3FiveTileImageSet,
    0,
    0,
    0,
    TileMapView::HandlerForGroup4(HANDLER_CYCLE_BG3_FIVE_TILE_IMAGE_SET),
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    TileMapView::HandlerForGroup4(HANDLER_ADVANCE_BG3_IMAGE_SEQUENCE),
    0,
    0,
    0,
    0,
    0,
    0,
    TileMapView::HandlerForGroup13(HANDLER_CYCLE_BG3_THREE_TILE_IMAGE_SET),
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
};
u16 gFlaggedTileValueIndices[16] = {
    0x0, 0x0, 0x0, 0x0, 0x1, 0x1, 0x1, 0xa, 0xb, 0x0, 0x0, 0x0, 0xa, 0xa, 0xa, 0x0,
};
u8 gRegionPartNumber[2];
u8 gFlagFadeMasks[4] = {0x1, 0x2, 0x4, 0x0};
u8 *gBg2CharSourceBlock;
u8 gQuadGridValuesTilePairs[4] = {0x5e, 0x5a, 0x0, 0x0};
TileMapViewVoidNoArgFn gTileMapViewHandlers[3] = {
    TileMapView::HandlerForGroup13(HANDLER_CYCLE_TWO_BG_PALETTES),
    &TileMapView::CycleFourBgPalettes,
    &TileMapView::CycleFourBgPalettes,
};
LineScrollRow gBg1LineScrollRowsKind7[1] = {
    {0x7fff, {}, 0x200, 0x2, {}},
};
RandomTileValueFn gRandomTileValueHandlers[76] = {
    TileMapView::HandlerForGroup12(HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM18),
    0,
    TileMapView::HandlerForGroup12(HANDLER_REPLACE_TILE_FROM_VIEW_TABLE_AT_RANDOM6),
    TileMapView::HandlerForGroup12(HANDLER_REPLACE_SIX_AND_HIGH_TILE_VALUES_AT_RANDOM4),
    0,
    TileMapView::HandlerForGroup8(HANDLER_REPLACE_TILE_FROM_VIEW_TABLE_AT_RANDOM5),
    TileMapView::HandlerForGroup8(HANDLER_REPLACE_TILE_FROM_VIEW_TABLE_AT_RANDOM4),
    0,
    TileMapView::HandlerForGroup12(HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM17),
    TileMapView::HandlerForGroup8(HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM26),
    TileMapView::HandlerForGroup7(HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM25),
    TileMapView::HandlerForGroup7(HANDLER_REPLACE_THREE_TILE_VALUES_AT_RANDOM4),
    TileMapView::HandlerForGroup12(HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM16),
    TileMapView::HandlerForGroup12(HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM15),
    TileMapView::HandlerForGroup8(HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM14),
    TileMapView::HandlerForGroup12(HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM13),
    TileMapView::HandlerForGroup8(HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM12),
    &TileMapView::ReplaceFourHighTileValuesAtRandom,
    0,
    TileMapView::HandlerForGroup12(HANDLER_REPLACE_THREE_TILE_VALUES_AT_RANDOM3),
    &TileMapView::ReplaceSixTileValuesAtRandom2,
    0,
    0,
    0,
    TileMapView::HandlerForGroup2(HANDLER_REPLACE_FOUR_TILE_VALUES_AT_RANDOM2),
    TileMapView::HandlerForGroup12(HANDLER_REPLACE_FOUR_TILE_VALUES_AT_RANDOM),
    TileMapView::HandlerForGroup12(HANDLER_REPLACE_FOUR_HIGH_TILE_VALUES_AT_RANDOM2),
    TileMapView::HandlerForGroup12(HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM11),
    TileMapView::HandlerForGroup12(HANDLER_REPLACE_FOUR_HIGH_TILE_VALUES_AT_RANDOM),
    0,
    0,
    TileMapView::HandlerForGroup8(HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM10),
    0,
    TileMapView::HandlerForGroup12(HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM9),
    TileMapView::HandlerForGroup12(HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM8),
    TileMapView::HandlerForGroup8(HANDLER_REPLACE_SIX_AND_HIGH_TILE_VALUES_AT_RANDOM3),
    TileMapView::HandlerForGroup12(HANDLER_REPLACE_SIX_AND_HIGH_TILE_VALUES_AT_RANDOM2),
    TileMapView::HandlerForGroup12(HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM7),
    TileMapView::HandlerForGroup12(HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM6),
    0,
    TileMapView::HandlerForGroup12(HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM5),
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    TileMapView::HandlerForGroup8(HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM24),
    0,
    TileMapView::HandlerForGroup8(HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM4),
    TileMapView::HandlerForGroup12(HANDLER_REPLACE_THREE_TILE_VALUES_AT_RANDOM2),
    TileMapView::HandlerForGroup8(HANDLER_REPLACE_TILE_FROM_VIEW_TABLE_AT_RANDOM3),
    TileMapView::HandlerForGroup12(HANDLER_REPLACE_TILE_FROM_VIEW_TABLE_AT_RANDOM2),
    TileMapView::HandlerForGroup8(HANDLER_REPLACE_THREE_TILE_VALUES_AT_RANDOM),
    0,
    TileMapView::HandlerForGroup8(HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM3),
    TileMapView::HandlerForGroup12(HANDLER_REPLACE_TILE_FROM_VIEW_TABLE_AT_RANDOM),
    0,
    0,
    TileMapView::HandlerForGroup8(HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM23),
    0,
    0,
    0,
    TileMapView::HandlerForGroup12(HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM22),
    0,
    TileMapView::HandlerForGroup2(HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM2),
    0,
    0,
    0,
    0,
    0,
    0,
    TileMapView::HandlerForGroup8(HANDLER_REPLACE_SIX_AND_HIGH_TILE_VALUES_AT_RANDOM),
    0,
    TileMapView::HandlerForGroup8(HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM),
};
u16 *gPaletteCycleTable;
u16 *gFirstBg1LineScrollBuffer;
u16 *gBg3SequenceImageTables[4] = {
    gBg3SequenceImageTable0,
    gBg3SequenceImageTable1,
    gBg3SequenceImageTable2,
    gBg3SequenceImageTable0,
};
u8 gMirrorTransitionState;
s32 gSFlagPosY;
u8 gQuadGridValuesByTileValueIndex[108] = {
    0xc,  0xe,  0x1,  0x2,  0x11, 0x10, 0x13, 0x12, 0x15, 0x16, 0xb,  0xd,  0x14, 0xf,  0x17, 0x18, 0xb,  0xd,
    0x1,  0x2,  0xc,  0xe,  0x11, 0x10, 0x14, 0xf,  0x13, 0x12, 0x8,  0xa,  0x7,  0x9,  0x4,  0x6,  0x3,  0x5,
    0x20, 0x22, 0x1d, 0x1e, 0x25, 0x24, 0x27, 0x26, 0x29, 0x2a, 0x1f, 0x21, 0x28, 0x23, 0x2b, 0x2c, 0x1f, 0x21,
    0x1d, 0x1e, 0x20, 0x22, 0x25, 0x24, 0x28, 0x23, 0x27, 0x26, 0x34, 0x36, 0x31, 0x32, 0x39, 0x38, 0x3b, 0x3a,
    0x3d, 0x3e, 0x33, 0x35, 0x3c, 0x37, 0x3f, 0x40, 0x33, 0x35, 0x31, 0x32, 0x34, 0x36, 0x39, 0x38, 0x3c, 0x37,
    0x3b, 0x3a, 0x74, 0x6d, 0x70, 0x71, 0x73, 0x76, 0x6b, 0x6c, 0x73, 0x76, 0x74, 0x6d, 0x70, 0x71, 0x72, 0x75,
};
s32 *gSecondBg3LineScrollBuffer;
s32 gPrevSurfaceHeights[2];
u32 gEntryDataFileIds[76] = {
    0x271, 0xc3000285, 0x277,      0x259, 0x269, 0x2ad, 0x277, 0x2af,      0x271,      0x299,      0x299,
    0x297, 0x272,      0x261,      0x261, 0x29f, 0x2a1, 0x27d, 0xc400027e, 0x297,      0x29c,      0x26d,
    0x2a1, 0x291,      0x2a2,      0x2a2, 0x27d, 0x285, 0x27d, 0xc6030295, 0x293,      0x2b1,      0x285,
    0x261, 0x271,      0xc101025c, 0x25a, 0x265, 0x267, 0x281, 0x275,      0xc3000285, 0x2a5,      0x2a7,
    0x2a9, 0x286,      0x2ab,      0x282, 0x299, 0x288, 0x261, 0x297,      0x277,      0x277,      0x297,
    0x263, 0x29f,      0x2ad,      0x28d, 0x269, 0x29a, 0x28a, 0x288,      0x27a,      0x29c,      0x278,
    0x29c, 0x26d,      0x26d,      0x26d, 0x26d, 0x26d, 0x26d, 0x25e,      0x26e,      0xc2000271,
};
s32 gRightScrollBounds[2];
u16 gSixAndFourRandomTileValues[8] = {
    0x100, 0x101, 0x102, 0x103, 0x104, 0x105, 0x100, 0x101,
};
inline RandomTileValueFn TileMapView::HandlerForGroup12(s32 use) {
    return use == HANDLER_REPLACE_FOUR_TILE_VALUES_AT_RANDOM        ? &TileMapView::ReplaceFourTileValuesAtRandom
           : use == HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM8      ? &TileMapView::ReplaceSixTileValuesAtRandom
           : use == HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM22     ? &TileMapView::ReplaceSixTileValuesAtRandom2
           : use == HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM9      ? &TileMapView::ReplaceSixTileValuesAtRandom
           : use == HANDLER_REPLACE_TILE_FROM_VIEW_TABLE_AT_RANDOM6 ? &TileMapView::ReplaceTileFromViewTableAtRandom
           : use == HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM5      ? &TileMapView::ReplaceSixTileValuesAtRandom
           : use == HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM7      ? &TileMapView::ReplaceSixTileValuesAtRandom
           : use == HANDLER_REPLACE_SIX_AND_HIGH_TILE_VALUES_AT_RANDOM2
               ? &TileMapView::ReplaceSixAndHighTileValuesAtRandom
           : use == HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM16      ? &TileMapView::ReplaceSixTileValuesAtRandom
           : use == HANDLER_REPLACE_THREE_TILE_VALUES_AT_RANDOM3     ? &TileMapView::ReplaceThreeTileValuesAtRandom
           : use == HANDLER_REPLACE_FOUR_HIGH_TILE_VALUES_AT_RANDOM2 ? &TileMapView::ReplaceFourHighTileValuesAtRandom
           : use == HANDLER_REPLACE_FOUR_HIGH_TILE_VALUES_AT_RANDOM  ? &TileMapView::ReplaceFourHighTileValuesAtRandom
           : use == HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM15      ? &TileMapView::ReplaceSixTileValuesAtRandom
           : use == HANDLER_REPLACE_TILE_FROM_VIEW_TABLE_AT_RANDOM2  ? &TileMapView::ReplaceTileFromViewTableAtRandom
           : use == HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM18      ? &TileMapView::ReplaceSixTileValuesAtRandom
           : use == HANDLER_REPLACE_SIX_AND_HIGH_TILE_VALUES_AT_RANDOM4
               ? &TileMapView::ReplaceSixAndHighTileValuesAtRandom
           : use == HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM17    ? &TileMapView::ReplaceSixTileValuesAtRandom
           : use == HANDLER_REPLACE_TILE_FROM_VIEW_TABLE_AT_RANDOM ? &TileMapView::ReplaceTileFromViewTableAtRandom
           : use == HANDLER_REPLACE_THREE_TILE_VALUES_AT_RANDOM2   ? &TileMapView::ReplaceThreeTileValuesAtRandom
           : use == HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM13    ? &TileMapView::ReplaceSixTileValuesAtRandom
           : use == HANDLER_REPLACE_SIX_TILE_VALUES_AT_RANDOM6     ? &TileMapView::ReplaceSixTileValuesAtRandom
                                                                   : &TileMapView::ReplaceSixTileValuesAtRandom;
}
u16 *gBg2ScreenEntryTable;
LineScrollRow *gBg1LineScrollRowLists[21] = {
    gBg1LineScrollRowsKind1,
    gBg1LineScrollRowsKind2,
    gBg1LineScrollRowsKind3,
    gBg1LineScrollRowsKind4,
    0,
    gBg1LineScrollRowsKind6,
    gBg1LineScrollRowsKind7,
    0,
    gBg1LineScrollRowsKind9,
    gBg1LineScrollRowsKind10,
    gBg1LineScrollRowsKind11,
    gBg1LineScrollRowsKind12,
    gBg1LineScrollRowsKind13,
    0,
    gBg1LineScrollRowsKind15,
    gBg1LineScrollRowsKind16,
    gBg1LineScrollRowsKind17,
    0,
    gBg1LineScrollRowsKind19,
    gBg1LineScrollRowsKind20,
    gBg1LineScrollRowsKind21,
};
inline TileMapViewVoidNoArgFn TileMapView::HandlerForGroup13(s32 use) {
    return use == HANDLER_CYCLE_TWO_BG_PALETTES          ? &TileMapView::CycleTwoBgPalettes
           : use == HANDLER_CYCLE_BG1_SIX_TILE_IMAGE_SET ? &TileMapView::CycleBg1SixTileImageSet
                                                         : &TileMapView::CycleBg3ThreeTileImageSet;
}
TileMapViewIndexFn gMirrorTransitionStateHandlers[5] = {
    &TileMapView::StartMirrorTransitionIfChanged,
    TileMapView::HandlerForGroup9(HANDLER_APPROACH_ZERO_OFFSETS),
    &TileMapView::EnterRotationState,
    TileMapView::HandlerForGroup9(HANDLER_ADVANCE_ROTATION_AND_START_SOUND),
    TileMapView::HandlerForGroup9(HANDLER_TOGGLE_MIRROR_AND_BUILD_SCREEN),
};
u16 gGlobalTimerRemaining;
void TileMapView::RefreshBg1HorizontalParallax(s32 slotIndex) {
    s32 parallaxScroll;
    s32 parallaxFactor;

    s32 scrollFromLeft = gHorizontalScrolls[slotIndex].mMainScroll - gSlotRectLeftRightFixed[slotIndex][0];
    parallaxFactor = gParallaxFactors[mBg1Layers[slotIndex].mHorizontalMode & BG_LAYER_MODE_PARALLAX_INDEX_MASK];
    parallaxScroll = MUL_FIXED12_ROUNDED(scrollFromLeft, parallaxFactor);
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP) == 0) {
        if (parallaxScroll < 0) {
            parallaxScroll = 0;
        } else if (parallaxScroll >= mBg1ParallaxLimit[slotIndex]) {
            parallaxScroll = mBg1ParallaxLimit[slotIndex];
        }
    }
    gHorizontalScrolls[slotIndex].mBg1Scroll = parallaxScroll;
}

void TileMapView::RefreshBg1HorizontalAutoScroll(s32 slotIndex) {
    s32 speed;
    u32 offset;
    u32 nextOffset;
    RefreshBg1HorizontalParallax(slotIndex);
    u8 executeBlocked = gExecuteBlockedMask & 4;
    gHorizontalScrolls[slotIndex].mBg1Scroll =
        gHorizontalScrolls[slotIndex].mBg1Scroll + (offset = mAutoScrollOffset[slotIndex]);
    if (executeBlocked != 0) {
        return;
    }
    speed = mAutoScrollSpeed[slotIndex];
    if (gIsAutoScrollActive[slotIndex] != 0) {
        speed = speed + 0x1000;
        if (speed >= 0x8000) {
            speed = 0x8000;
        }
    } else if (speed != 0) {
        speed = ApproachZero(speed, 0x1000);
    }
    mAutoScrollSpeed[slotIndex] = speed;
    nextOffset = mAutoScrollOffset[slotIndex] + speed;
    mAutoScrollOffset[slotIndex] = nextOffset;
}

// Same result as RefreshBg1FromBottom, written another way; slot 0 of the Bg1 vertical table.
void TileMapView::TileMapViewRefreshBg1FromBottom(s32 slotIndex) {
    s32 negatedBottom;
    s32 parallaxFactor;
    s32 scrollWithOffset;
    s32 parallaxScroll;
    negatedBottom = ComputeNegatedViewBottomPlusOffset(this, slotIndex);
    parallaxFactor = gParallaxFactors[mBg1Layers[slotIndex].mVerticalMode & BG_LAYER_MODE_PARALLAX_INDEX_MASK];
    parallaxScroll = (s32) ((s64) negatedBottom * parallaxFactor + 0x800 >> 12);
    scrollWithOffset = 0x140000 - parallaxScroll + mBg1Layers[slotIndex].mVerticalOffset;
    gVerticalScrolls[slotIndex].mBg1Scroll = scrollWithOffset - ComputeZoomScrollOffset(this, slotIndex);
}

// Same statements as RefreshBg1FromTop; slot 1 of the Bg1 vertical table.
void TileMapView::TileMapViewRefreshBg1FromTop(s32 slotIndex) {
    s32 scrollPlusOffset;
    s32 parallaxFactor;
    s32 scrollWithOffset;
    s32 parallaxScroll;
    scrollPlusOffset = ComputeVerticalScrollPlusOffset(this, slotIndex);
    parallaxFactor = gParallaxFactors[mBg1Layers[slotIndex].mVerticalMode & BG_LAYER_MODE_PARALLAX_INDEX_MASK];
    parallaxScroll = (s32) ((s64) scrollPlusOffset * parallaxFactor + 0x800 >> 12);
    scrollWithOffset = parallaxScroll + mBg1Layers[slotIndex].mVerticalOffset;
    gVerticalScrolls[slotIndex].mBg1Scroll = scrollWithOffset - ComputeZoomScrollOffset(this, slotIndex);
}

void TileMapView::RefreshBg1FromBottom(s32 slotIndex) {
    s32 negatedBottom;
    s32 parallaxFactor;
    s32 scrollWithOffset;
    s32 bottomScroll;
    negatedBottom = ComputeNegatedViewBottomPlusOffset(this, slotIndex);
    parallaxFactor = gParallaxFactors[mBg1Layers[slotIndex].mVerticalMode & BG_LAYER_MODE_PARALLAX_INDEX_MASK];
    bottomScroll = 0x140000 - (s32) ((s64) negatedBottom * parallaxFactor + 0x800 >> 12);
    scrollWithOffset = bottomScroll + mBg1Layers[slotIndex].mVerticalOffset;
    gVerticalScrolls[slotIndex].mBg1Scroll = scrollWithOffset - ComputeZoomScrollOffset(this, slotIndex);
}

void TileMapView::RefreshBg1FromTop(s32 slotIndex) {
    s32 scrollWithOffset;
    s32 parallaxFactor;
    s32 scrollPlusOffset;
    s32 parallaxScroll;
    scrollPlusOffset = ComputeVerticalScrollPlusOffset(this, slotIndex);
    parallaxFactor = gParallaxFactors[mBg1Layers[slotIndex].mVerticalMode & BG_LAYER_MODE_PARALLAX_INDEX_MASK];
    parallaxScroll = (s32) ((s64) scrollPlusOffset * parallaxFactor + 0x800 >> 12);
    scrollWithOffset = parallaxScroll + mBg1Layers[slotIndex].mVerticalOffset;
    gVerticalScrolls[slotIndex].mBg1Scroll = scrollWithOffset - ComputeZoomScrollOffset(this, slotIndex);
}

void TileMapView::RefreshBg1FromBottomAndBg1Control(s32 slotIndex) {
    s32 negatedBottom;
    s32 parallaxFactor;
    s32 scrollWithOffset;
    s32 scroll;
    s32 bottomScroll;
    Bg1ControlWord bg1ControlWord;

    negatedBottom = ComputeNegatedViewBottomPlusOffset(this, slotIndex);
    parallaxFactor = gParallaxFactors[mBg1Layers[slotIndex].mVerticalMode & BG_LAYER_MODE_PARALLAX_INDEX_MASK];
    bottomScroll = 0x140000 - MUL_FIXED12_ROUNDED(negatedBottom, parallaxFactor);
    scrollWithOffset = bottomScroll + mBg1Layers[slotIndex].mVerticalOffset;
    bg1ControlWord = ReadBg1Control();
    if (scrollWithOffset < 0x10000) {
        if (bg1ControlWord.mScreenSize == 3) {
            reg_G2_BG1CNT = (bg1ControlWord.mColorMode << 7) | ((reg_G2_BG1CNT & 0x43) | 0x4000) |
                            (bg1ControlWord.mScreenBlock << 8) | (bg1ControlWord.mCharBlock << 2) |
                            (bg1ControlWord.mWrap << 13);
        }
    } else {
        if (bg1ControlWord.mScreenSize != 3) {
            reg_G2_BG1CNT = (bg1ControlWord.mColorMode << 7) | ((reg_G2_BG1CNT & 0x43) | 0xc000) |
                            (bg1ControlWord.mScreenBlock << 8) | (bg1ControlWord.mCharBlock << 2) |
                            (bg1ControlWord.mWrap << 13);
        }
    }
    scroll = scrollWithOffset - ComputeZoomScrollOffset(this, slotIndex);
    gVerticalScrolls[slotIndex].mBg1Scroll = scroll;
    if (scroll + 0xc0000 > 0x200000) {
        gVerticalScrolls[slotIndex].mBg1Scroll = gVerticalScrolls[slotIndex].mBg1Scroll - (scroll - 0x140000);
    }
}

void TileMapView::RefreshBg1FromTopAndBg1Control(s32 slotIndex) {
    s32 scrollPlusOffset;
    s32 parallaxFactor;
    s32 scrollWithOffset;
    s32 scroll;
    s32 parallaxScroll;
    Bg1ControlWord bg1ControlWord;

    scrollPlusOffset = ComputeVerticalScrollPlusOffset(this, slotIndex);
    parallaxFactor = gParallaxFactors[mBg1Layers[slotIndex].mVerticalMode & BG_LAYER_MODE_PARALLAX_INDEX_MASK];
    parallaxScroll = MUL_FIXED12_ROUNDED(scrollPlusOffset, parallaxFactor);
    scrollWithOffset = parallaxScroll + mBg1Layers[slotIndex].mVerticalOffset;
    scroll = scrollWithOffset - ComputeZoomScrollOffset(this, slotIndex);
    gVerticalScrolls[slotIndex].mBg1Scroll = scroll;
    bg1ControlWord = ReadBg1Control();
    if (scroll + 0xc0000 > 0x1f0000) {
        if (bg1ControlWord.mScreenSize != 3) {
            return;
        }
        reg_G2_BG1CNT = (bg1ControlWord.mColorMode << 7) | ((reg_G2_BG1CNT & 0x43) | 0x8000) |
                        ((bg1ControlWord.mScreenBlock + 2) << 8) | (bg1ControlWord.mCharBlock << 2) |
                        (bg1ControlWord.mWrap << 13);
    } else {
        if (bg1ControlWord.mScreenSize == 3) {
            return;
        }
        s32 screenBlock = mBg1ScreenBlock[slotIndex];
        reg_G2_BG1CNT = (bg1ControlWord.mColorMode << 7) | ((reg_G2_BG1CNT & 0x43) | 0xc000) | (screenBlock << 8) |
                        (bg1ControlWord.mCharBlock << 2) | (bg1ControlWord.mWrap << 13);
    }
}

// Moves the scroll so the zoomed view stays between the left and right bounds;
// mHorizontalLimited is set when the left edge is at or past the left bound or the right edge is past the right bound.
s32 TileMapView::ClampHorizontalScrollToBounds(ViewTransform *viewTransform, s32 scroll, s32 slotIndex) {
    Vector zoomedPoint;
    s32 boundOverride;
    s32 bound;
    u8 *limitedFlagPointer;

    limitedFlagPointer = mHorizontalLimited;
    limitedFlagPointer = limitedFlagPointer + slotIndex;
    *limitedFlagPointer = FALSE;
    WriteZoomedPoint(this, scroll, gVerticalScrolls[slotIndex].mMainScroll, &zoomedPoint, viewTransform);
    bound = gSlotLeftBounds[slotIndex];
    boundOverride = gLeftBoundOverrides[slotIndex];
    if (boundOverride != 0) {
        bound = boundOverride;
    }
    if (zoomedPoint.x <= bound) {
        *limitedFlagPointer = TRUE;
        scroll = scroll + FX_Div(bound - zoomedPoint.x, gZoom[slotIndex]);
        if (gZoom[slotIndex] < 0x1000) {
            scroll = (scroll + 0xfff) & -0x1000;
        } else if (gZoom[slotIndex] != 0x1000) {
            scroll = (scroll + 0xfff) & -0x1000;
        }
    }
    zoomedPoint.x = zoomedPoint.x + gViewWidth[slotIndex];
    bound = gSlotRightBounds[slotIndex];
    if (zoomedPoint.x > bound) {
        *limitedFlagPointer = TRUE;
        scroll = scroll - FX_Div(zoomedPoint.x - bound, gZoom[slotIndex]);
        if (gZoom[slotIndex] < 0x1000) {
            scroll = (scroll + 0xfff) & -0x1000;
        } else if (gZoom[slotIndex] != 0x1000) {
            scroll = (scroll + 0xfff) & -0x1000;
        }
    }
    return scroll;
}

void TileMapView::AdvanceKeyScrollOffset(s32 slotIndex) {
    s32 ramp;
    s32 currentSlot;
    s32 offset;
    s32 slotBit;
    u16 downBits;
    currentSlot = gCurrentSlot;
    offset = mKeyScrollOffset[slotIndex];
    slotBit = 4 << slotIndex;
    if ((gCourseEndFlags & slotBit) != 0 || (gCourseEndFlags & (u32) 0x80000000 << slotIndex) != 0 ||
        gIsKeyScrollDisabled[slotIndex] != 0 || (gScrollLockBits & 1) != 0) {
        if (offset != 0) {
            mKeyScrollOffset[slotIndex] = ApproachZero(offset, KEY_SCROLL_OFFSET_TO_ZERO_PER_CALL);
            if (slotIndex != currentSlot) {
                return;
            }
            if (mKeyScrollSoundOn[slotIndex] == 0) {
                return;
            }
            StartSoundId(SE_SYS_BACK, NULL);
            mKeyScrollSoundOn[slotIndex] = FALSE;
            return;
        }
        mKeyScrollRamp[slotIndex] = 0;
        return;
    }
    if ((u8) (gExecuteBlockedMask & 4) != 0) {
        return;
    }
    ramp = mKeyScrollRamp[slotIndex];
    downBits = gParticipantInputBits[slotIndex].mDownBits;
    if ((downBits & 0x200) != 0 && gScrollEdgeKind[slotIndex] != 2) {
        ramp -= KEY_SCROLL_RAMP_PER_CALL;
        if (ramp <= -KEY_SCROLL_RAMP_LIMIT) {
            offset = offset - KEY_SCROLL_OFFSET_PER_CALL;
            ramp = -KEY_SCROLL_RAMP_LIMIT;
            if (offset <= -KEY_SCROLL_OFFSET_LIMIT) {
                offset = -KEY_SCROLL_OFFSET_LIMIT;
            } else if (slotIndex == currentSlot && mHorizontalLimited[slotIndex] == 0) {
                mKeyScrollSoundOn[slotIndex] = TRUE;
                StartSoundIdUnlessRunning(SE_SYS_CAMERA_MOVE, NULL);
            }
        }
    } else if ((downBits & 0x100) != 0) {
        ramp = ramp + KEY_SCROLL_RAMP_PER_CALL;
        if (ramp >= KEY_SCROLL_RAMP_LIMIT) {
            offset = offset + KEY_SCROLL_OFFSET_PER_CALL;
            ramp = KEY_SCROLL_RAMP_LIMIT;
            if (offset >= KEY_SCROLL_OFFSET_LIMIT) {
                offset = KEY_SCROLL_OFFSET_LIMIT;
            } else if (slotIndex == currentSlot && mHorizontalLimited[slotIndex] == 0) {
                mKeyScrollSoundOn[slotIndex] = TRUE;
                StartSoundIdUnlessRunning(SE_SYS_CAMERA_MOVE, NULL);
            }
        }
    } else if (offset != 0) {
        offset = ApproachZero(offset, KEY_SCROLL_OFFSET_TO_ZERO_PER_CALL);
        if (slotIndex == currentSlot) {
            if (mKeyScrollSoundOn[slotIndex] != 0) {
                StartSoundId(SE_SYS_BACK, NULL);
                mKeyScrollSoundOn[slotIndex] = FALSE;
            }
        }
    } else {
        ramp = 0;
    }
    mKeyScrollRamp[slotIndex] = ramp;
    mKeyScrollOffset[slotIndex] = offset;
}

void TileMapView::AdvanceHorizontalLead(s32 position, Vector *velocity, s32 slotIndex) {
    s32 lead;
    s32 leadAmount;

    lead = mHorizontalLead[slotIndex];
    if ((gCourseEndFlags & (4 << slotIndex)) != 0) {
        if (lead < 0x28000) {
            lead = Approach(lead, 0x28000, 0x1000);
        }
    } else {
        if ((u8) (gExecuteBlockedMask & 4) != 0) {
            return;
        }
        if (position != mPrevLeadPosition[slotIndex]) {
            if (mHorizontalLimited[slotIndex] != 0 || (gScrollLockBits & 1) != 0) {
                if (lead != 0) {
                    lead = ApproachZero(lead, 0x800);
                }
            } else {
                leadAmount = (velocity->x & -0x200) >> 1;
                if (leadAmount < 0) {
                    if (lead > -0x20000) {
                        if (lead > 0) {
                            lead += leadAmount >> 1;
                        }
                        lead += leadAmount;
                        if (lead < -0x20000) {
                            lead = -0x20000;
                        }
                    }
                } else if (leadAmount > 0) {
                    if (lead < 0x20000) {
                        if (lead < 0) {
                            lead += leadAmount >> 1;
                        }
                        lead += leadAmount;
                        if (lead > 0x20000) {
                            lead = 0x20000;
                        }
                    }
                }
            }
        }
        mPrevLeadPosition[slotIndex] = position;
    }
    mHorizontalLead[slotIndex] = lead;
    mHorizontalLeadPixels[slotIndex] = lead >> 12;
}

s32 TileMapView::AdvanceHorizontalCatchUp(s32 scroll, s32 position, s32 slotIndex) {
    s32 gap;
    s32 *gapPointer;
    u8 *statePointer;

    statePointer = &mScrollCatchUps[slotIndex].mHorizontalState;
    switch (*statePointer) {
        case 1:
            *statePointer = 2;
            mScrollCatchUps[slotIndex].mHorizontalGap =
                (scroll - mScrollCatchUps[slotIndex].mSavedHorizontalScroll + 0xfff) & -0x1000;
        case 2:
            gapPointer = &mScrollCatchUps[slotIndex].mHorizontalGap;
            gap = *gapPointer;
            scroll = scroll - gap;
            if (gap > -0x20000 && gap < 0x20000) {
                mHorizontalLead[slotIndex] = 0x80000 - (position - gHorizontalScrolls[slotIndex].mMainScroll);
                *statePointer = 0;
                gap = 0;
            } else if (gap <= -0x20000) {
                gap += 0x1000;
                if (gap >= -0x20000 || mHorizontalLimited[slotIndex] != 0) {
                    *statePointer = 0;
                    mHorizontalLead[slotIndex] = 0x20000;
                    gap = 0;
                }
            } else {
                gap -= 0x1000;
                if (gap <= 0x20000 || mHorizontalLimited[slotIndex] != 0) {
                    *statePointer = 0;
                    mHorizontalLead[slotIndex] = -0x20000;
                    gap = 0;
                }
            }
            *gapPointer = gap;
            break;
        default:
            break;
    }
    return scroll;
}

void TileMapView::UpdateHorizontalScroll(ViewTransform *viewTransform, Vector *velocity, Vector *position,
                                         s32 slotIndex) {
    TileMapView *tileMapView;
    TileMapView *zoneOffsetView;
    s32 offsetSum;
    s32 scroll;
    s32 newScroll;

    tileMapView = this;
    zoneOffsetView = this;
    if (tileMapView->mFrozenScrollX != 0) {
        gHorizontalScrolls[slotIndex].mMainScroll = tileMapView->mFrozenScrollX;
        return;
    }
    if ((gCourseEndFlags & 0x2000) != 0) {
        return;
    }
    if (gViewScrollMode == 2) {
        newScroll = gHorizontalScrolls[slotIndex].mMainScroll;
        newScroll = newScroll + gScrollTargetX;
        gScrollTargetX = 0;
        gHorizontalScrolls[slotIndex].mMainScroll = newScroll;
        return;
    }
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP) == 0 ||
        tileMapView->mWrapMask >= TILE_MAP_VIEW_WRAP_MASK_LIMIT) {
        if (gMirrorTransitionState == 0 && (u8) (gCourseGateFlags & COURSE_START_BANNER_ACTIVE) == 0 &&
            tileMapView->mScrollCatchUps[slotIndex].mHorizontalState == 0 &&
            tileMapView->mScrollCatchUps[slotIndex].mHorizontalGap == 0) {
            tileMapView->AdvanceKeyScrollOffset(slotIndex);
            tileMapView->AdvanceHorizontalLead(position->x, velocity, slotIndex);
        }
    }
    offsetSum = tileMapView->mKeyScrollOffset[slotIndex] + tileMapView->mHorizontalLead[slotIndex];
    offsetSum = offsetSum + zoneOffsetView->mZoneOffset[slotIndex];
    if (offsetSum < 0) {
        if (offsetSum <= -0x80000) {
            offsetSum = -0x80000;
        }
    } else if (offsetSum >= 0x80000) {
        offsetSum = 0x80000;
    }
    scroll = position->x - (0x80000 - offsetSum);
    scroll = scroll + gHorizontalScrollOffset;
    if (offsetSum < 0) {
        offsetSum += 0x20000;
    } else if (offsetSum != 0) {
        offsetSum -= 0x10000;
    }
    tileMapView->mFillOffset[slotIndex] = 0xfff0 & (offsetSum >> 12);
    if (tileMapView->mScrollCatchUps[slotIndex].mHorizontalState != 0) {
        scroll = tileMapView->AdvanceHorizontalCatchUp(scroll, position->x, slotIndex);
    }
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP) == 0 ||
        tileMapView->mWrapMask < TILE_MAP_VIEW_WRAP_MASK_LIMIT) {
        scroll = ClampHorizontalScrollToBounds(viewTransform, scroll, slotIndex);
    }
    gHorizontalScrolls[slotIndex].mMainScroll = scroll;
}

void TileMapView::AdvanceHorizontalToTarget(Vector *position, s32 slotIndex) {
    TileMapView *tileMapView;
    s32 scroll;
    s32 target;
    s32 newScroll;
    s32 perCall;
    s32 *perCallPointer;

    tileMapView = this;
    scroll = gHorizontalScrolls[slotIndex].mMainScroll;
    target = gScrollTargetX;
    if (scroll >= target) {
        newScroll = target;
    } else {
        perCallPointer = &tileMapView->mScrollLimits[slotIndex].mScrollPerCall;
        perCall = *perCallPointer;
        if (scroll + 0x40000 < position->x) {
            perCall += 0x100;
            if (perCall >= 0x3000) {
                perCall = 0x3000;
            }
        } else if (perCall != 0x1000) {
            perCall = Approach(perCall, 0x1000, 0x180);
        }
        *perCallPointer = perCall;
        newScroll = Approach(scroll, target, perCall);
        if (newScroll >= target) {
            newScroll = target;
        }
    }
    gHorizontalScrolls[slotIndex].mMainScroll = newScroll;
}

// Moves the scroll so the zoomed view stays above the bottom bound minus the view height
// and, unless gViewScrollMode is 1, below the top bound.
s32 TileMapView::ClampVerticalScrollToBounds(ViewTransform *viewTransform, s32 scroll, s32 slotIndex) {
    TileMapView *tileMapView;
    ViewTransform *transform;
    s32 zoomedScroll;
    s32 bottomLimit;
    s32 z;
    s32 zoom;

    tileMapView = this;
    transform = viewTransform;
    gNegativeYBlockedLatch[slotIndex] = 0;
    zoom = gZoom[slotIndex];
    z = scroll - (transform->mCenterY << 12);
    zoomedScroll = (s32) (((s64) z * zoom + 0x800) >> 12) + (transform->mCenterY << 12);
    bottomLimit = tileMapView->mBottomBound[slotIndex] - gViewHeight[slotIndex];
    if (gBottomBoundOverrides[slotIndex] != 0) {
        bottomLimit = gBottomBoundOverrides[slotIndex] - gViewHeight[slotIndex];
    }
    if (zoomedScroll >= bottomLimit) {
        scroll = scroll - FX_Div(zoomedScroll - bottomLimit, zoom);
        if (gZoom[slotIndex] == 0x1400) {
            if (scroll >= gVerticalScrolls[slotIndex].mMainScroll) {
                scroll = gVerticalScrolls[slotIndex].mMainScroll;
            }
        }
    } else {
        if (gViewScrollMode != 1) {
            z = gSlotTopBounds[slotIndex];
            if (zoomedScroll < z) {
                scroll = scroll + FX_Div(z - zoomedScroll, zoom);
            }
        }
    }
    return scroll;
}

s32 TileMapView::AdvanceVerticalCatchUp(s32 scroll, s32 slotIndex) {
    SlotPlayer *player;

    player = GetObjectBySlot(slotIndex);
    switch (mScrollCatchUps[slotIndex].mVerticalState) {
        case SCROLL_CATCH_UP_STATE_WAIT_ACTIONS:
            if (player->mActionsBlocked != 0) {
                return mScrollCatchUps[slotIndex].mSavedVerticalScroll;
            }
            mScrollCatchUps[slotIndex].mVerticalState = SCROLL_CATCH_UP_STATE_CLOSING_GAP;
            mScrollCatchUps[slotIndex].mVerticalGap =
                (scroll - mScrollCatchUps[slotIndex].mSavedVerticalScroll + 0xfff) & -0x1000;
        case SCROLL_CATCH_UP_STATE_CLOSING_GAP: {
            s32 gap;

            gap = mScrollCatchUps[slotIndex].mVerticalGap;
            scroll = scroll - gap;
            if (gap <= 0) {
                gap += 0x1000;
                if (gap >= 0) {
                    gap = 0;
                    mScrollCatchUps[slotIndex].mVerticalState = SCROLL_CATCH_UP_STATE_IDLE;
                }
            } else {
                gap -= 0x1000;
                if (gap <= 0) {
                    gap = 0;
                    mScrollCatchUps[slotIndex].mVerticalState = SCROLL_CATCH_UP_STATE_IDLE;
                }
            }
            mScrollCatchUps[slotIndex].mVerticalGap = gap;
        } break;
        default:
            break;
    }
    return scroll;
}

void TileMapView::ApproachFollowOffsets(s32 slotIndex) {
    SlotPlayer *player;
    s32 giantCount;
    s32 target;

    player = GetObjectBySlot(slotIndex);
    giantCount = 0;
    if (player != NULL) {
        BOOL isGiant;

        isGiant = player->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
        if (isGiant != 0) {
            giantCount++;
        }
    }
    if (gIsAlternateFollowActive[slotIndex] != 0) {
        target = mVerticalFollows[slotIndex].mTopAlternateFollowTarget;
        if (giantCount != 0) {
            target += 0x30000;
            if (0x20000 - target > 0) {
                target = -0x20000;
            }
        }
        if (target != mVerticalFollows[slotIndex].mTopFollowOffset) {
            mVerticalFollows[slotIndex].mTopFollowOffset =
                Approach(mVerticalFollows[slotIndex].mTopFollowOffset, target, 0x800);
        }
        target = mVerticalFollows[slotIndex].mBottomAlternateFollowTarget;
        if (giantCount != 0) {
            target += 0x30000;
            if (target + 0x20000 < 0) {
                target = 0x20000;
            }
        }
        if (target == mVerticalFollows[slotIndex].mBottomFollowOffset) {
            return;
        }
        mVerticalFollows[slotIndex].mBottomFollowOffset =
            Approach(mVerticalFollows[slotIndex].mBottomFollowOffset, target, 0x800);
    } else {
        target = mVerticalFollows[slotIndex].mTopFollowTarget;
        if (giantCount != 0) {
            target += 0x30000;
            if (0x20000 - target > 0) {
                target = -0x20000;
            }
        }
        if (target != mVerticalFollows[slotIndex].mTopFollowOffset) {
            mVerticalFollows[slotIndex].mTopFollowOffset =
                Approach(mVerticalFollows[slotIndex].mTopFollowOffset, target, 0x800);
        }
        target = mVerticalFollows[slotIndex].mBottomFollowTarget;
        if (giantCount != 0) {
            target += 0x30000;
            if (target + 0x20000 < 0) {
                target = 0x20000;
            }
        }
        if (target == mVerticalFollows[slotIndex].mBottomFollowOffset) {
            return;
        }
        mVerticalFollows[slotIndex].mBottomFollowOffset =
            Approach(mVerticalFollows[slotIndex].mBottomFollowOffset, target, 0x800);
    }
}

// Eases the follow offsets, then returns the scroll for the target against the top and bottom follow lines.
s32 TileMapView::AdvanceVerticalFollowScroll(ViewTransform *viewTransform, s32 target, s32 slotIndex) {
    s32 zoomedScroll;
    s32 centerY;
    s32 zoomShift;
    s32 zoomedFollow;
    s32 bottomFollow;
    s32 topFollow;
    s32 newScroll;
    s32 flagBit;

    centerY = viewTransform->mCenterY;
    zoomedScroll = MUL_FIXED12_ROUNDED(gVerticalScrolls[slotIndex].mMainScroll - (centerY << 12), gZoom[slotIndex]) +
                   (centerY << 12);
    zoomShift = MUL_FIXED12_ROUNDED(0x60000, gZoom[slotIndex]) - 0x60000;
    ApproachFollowOffsets(slotIndex);
    flagBit = gCourseGateFlags & COURSE_START_BANNER_ACTIVE;
    if ((u8) flagBit != 0) {
        topFollow = 0x60000 - (0x20000 - mFollowOffsetOverride[slotIndex]);
    } else {
        topFollow = 0x60000 - (0x20000 - mVerticalFollows[slotIndex].mTopFollowOffset);
    }
    zoomedFollow = MUL_FIXED12_ROUNDED(topFollow, gZoom[slotIndex]);
    mVerticalFollows[slotIndex].mTopFollowY = zoomedScroll + zoomedFollow;
    if (zoomedScroll + zoomedFollow < target) {
        if ((u8) flagBit != 0) {
            bottomFollow = mFollowOffsetOverride[slotIndex] + 0x80000;
        } else {
            bottomFollow = mVerticalFollows[slotIndex].mBottomFollowOffset + 0x80000;
        }
        zoomedFollow = MUL_FIXED12_ROUNDED(bottomFollow, gZoom[slotIndex]);
        mVerticalFollows[slotIndex].mBottomFollowY = zoomedScroll + zoomedFollow;
        if (zoomedScroll + zoomedFollow <= target) {
            if (gZoom[slotIndex] >= 0x1000) {
                newScroll = target - zoomedFollow;
                newScroll = newScroll + zoomShift;
            } else {
                newScroll = target - FX_Div(zoomedFollow, gZoom[slotIndex]);
            }
        } else {
            newScroll = gVerticalScrolls[slotIndex].mMainScroll;
        }
        if (gViewScrollMode == 1) {
            if (newScroll < gVerticalScrolls[slotIndex].mMainScroll) {
                newScroll = gVerticalScrolls[slotIndex].mMainScroll;
            }
        }
    } else {
        if (gViewScrollMode == 1) {
            return gVerticalScrolls[slotIndex].mMainScroll;
        }
        if (gZoom[slotIndex] >= 0x1000) {
            newScroll = target - zoomedFollow;
            newScroll = newScroll + zoomShift;
        } else {
            newScroll = target - FX_Div(zoomedFollow, gZoom[slotIndex]);
        }
    }
    newScroll = newScroll - gVerticalScrollOffsets[slotIndex];
    if ((gCourseEndFlags & (4 << slotIndex)) != 0) {
        newScroll &= -0x1000;
    }
    return newScroll;
}

void TileMapView::UpdateVerticalScroll(ViewTransform *viewTransform, Vector *position, s32 slotIndex) {
    TileMapView *tileMapView;
    ViewTransform *transform;
    s32 bottomLimit;
    s32 followScroll;
    s32 newScroll;

    tileMapView = this;
    transform = viewTransform;
    bottomLimit = tileMapView->mBottomBound[slotIndex] - gViewHeight[slotIndex];
    if (gBottomBoundOverrides[slotIndex] != 0) {
        bottomLimit = gBottomBoundOverrides[slotIndex] - gViewHeight[slotIndex];
    }
    if ((gCourseEndFlags & (4 << slotIndex)) != 0) {
        if (gVerticalScrolls[slotIndex].mMainScroll >= bottomLimit) {
            return;
        }
    }
    if (tileMapView->mFrozenScrollY != 0) {
        gVerticalScrolls[slotIndex].mMainScroll = tileMapView->mFrozenScrollY;
        return;
    }
    followScroll = tileMapView->AdvanceVerticalFollowScroll(transform, -position->y, slotIndex);
    if (tileMapView->mScrollCatchUps[slotIndex].mVerticalState != SCROLL_CATCH_UP_STATE_IDLE) {
        followScroll = tileMapView->AdvanceVerticalCatchUp(followScroll, slotIndex);
    }
    newScroll = ClampVerticalScrollToBounds(transform, followScroll, slotIndex);
    if ((u8) (gCourseGateFlags & COURSE_START_BANNER_ACTIVE) == 0) {
        if (gViewScrollMode == 0) {
            transform->mCenterY = newScroll >> 12;
            transform->mCenterY += 0x60;
        }
    }
    gVerticalScrolls[slotIndex].mMainScroll = newScroll;
}

void TileMapView::RefreshBg3ParallaxAndSwapHalves(s32 slotIndex) {
    TileMapView *tileMapView;
    TileMapView *parallaxView;
    s32 parallaxScroll;
    u8 *screenSecondHalf;
    u8 *backupSource;
    u16 i;

    tileMapView = this;
    parallaxView = this;
    parallaxScroll = MUL_FIXED12_ROUNDED(
        gHorizontalScrolls[slotIndex].mMainScroll - gSlotRectLeftRightFixed[slotIndex][0],
        gParallaxFactors[parallaxView->mBg3Layers[slotIndex].mHorizontalMode & BG_LAYER_MODE_PARALLAX_INDEX_MASK]);
    if (gFileAndHandlerTableIndex != 30) {
        if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP) == 0) {
            if (parallaxScroll < 0) {
                parallaxScroll = 0;
            } else if (parallaxScroll >= parallaxView->mBg3ParallaxLimit[slotIndex]) {
                parallaxScroll = parallaxView->mBg3ParallaxLimit[slotIndex];
            }
        }
    }
    gHorizontalScrolls[slotIndex].mBg3Scroll = parallaxScroll;
    if (tileMapView->mBg3Layers[slotIndex].mScreenIndex != 8) {
        return;
    }
    screenSecondHalf = BG3_SCR_U8() + 0x1000;
    backupSource = gSavedBg3ScreenBySlot[slotIndex];
    if (parallaxScroll > 0x100000) {
        if (tileMapView->mBg3HalvesSwapped[slotIndex] != 0) {
            return;
        }
        backupSource += 0x40;
        for (i = 0; i < 32; i++) {
            MIi_CpuCopy16(backupSource, screenSecondHalf, 0x40);
            backupSource += 0x80;
            screenSecondHalf += 0x80;
        }
        tileMapView->mBg3HalvesSwapped[slotIndex] = TRUE;
    } else {
        if (tileMapView->mBg3HalvesSwapped[slotIndex] == 0) {
            return;
        }
        for (i = 0; i < 32; i++) {
            MIi_CpuCopy16(backupSource, screenSecondHalf, 0x40);
            backupSource += 0x80;
            screenSecondHalf += 0x80;
        }
        tileMapView->mBg3HalvesSwapped[slotIndex] = FALSE;
    }
}

// Same statements as RefreshBg3FromBottom; slot 0 of the Bg3 vertical table.
void TileMapView::TileMapViewRefreshBg3FromBottom(s32 slotIndex) {
    s32 negatedBottom;
    s32 parallaxFactor;
    s32 scrollWithOffset;

    negatedBottom = ComputeNegatedViewBottomPlusOffset(this, slotIndex);
    parallaxFactor = gParallaxFactors[mBg3Layers[slotIndex].mVerticalMode & BG_LAYER_MODE_PARALLAX_INDEX_MASK];
    scrollWithOffset = 0x140000 - (s32) (((s64) negatedBottom * parallaxFactor + 0x800) >> 12);
    scrollWithOffset = scrollWithOffset + mBg3Layers[slotIndex].mVerticalOffset;
    gVerticalScrolls[slotIndex].mBg3Scroll = scrollWithOffset - ComputeZoomScrollOffset(this, slotIndex);
}

// Same statements as RefreshBg3FromTop; slot 1 of the Bg3 vertical table.
void TileMapView::TileMapViewRefreshBg3FromTop(s32 slotIndex) {
    s32 scrollPlusOffset;
    s32 parallaxFactor;
    s32 scrollWithOffset;

    scrollPlusOffset = ComputeVerticalScrollPlusOffset(this, slotIndex);
    parallaxFactor = gParallaxFactors[mBg3Layers[slotIndex].mVerticalMode & BG_LAYER_MODE_PARALLAX_INDEX_MASK];
    scrollWithOffset = (s32) (((s64) scrollPlusOffset * parallaxFactor + 0x800) >> 12);
    scrollWithOffset = scrollWithOffset + mBg3Layers[slotIndex].mVerticalOffset;
    gVerticalScrolls[slotIndex].mBg3Scroll = scrollWithOffset - ComputeZoomScrollOffset(this, slotIndex);
}

void TileMapView::RefreshBg3FromBottom(s32 slotIndex) {
    s32 negatedBottom;
    s32 parallaxFactor;
    s32 scrollWithOffset;

    negatedBottom = ComputeNegatedViewBottomPlusOffset(this, slotIndex);
    parallaxFactor = gParallaxFactors[mBg3Layers[slotIndex].mVerticalMode & BG_LAYER_MODE_PARALLAX_INDEX_MASK];
    scrollWithOffset = 0x140000 - (s32) (((s64) negatedBottom * parallaxFactor + 0x800) >> 12);
    scrollWithOffset = scrollWithOffset + mBg3Layers[slotIndex].mVerticalOffset;
    gVerticalScrolls[slotIndex].mBg3Scroll = scrollWithOffset - ComputeZoomScrollOffset(this, slotIndex);
}

void TileMapView::RefreshBg3FromTop(s32 slotIndex) {
    s32 scrollPlusOffset;
    s32 parallaxFactor;
    s32 scrollWithOffset;

    scrollPlusOffset = ComputeVerticalScrollPlusOffset(this, slotIndex);
    parallaxFactor = gParallaxFactors[mBg3Layers[slotIndex].mVerticalMode & BG_LAYER_MODE_PARALLAX_INDEX_MASK];
    scrollWithOffset = (s32) (((s64) scrollPlusOffset * parallaxFactor + 0x800) >> 12);
    scrollWithOffset = scrollWithOffset + mBg3Layers[slotIndex].mVerticalOffset;
    gVerticalScrolls[slotIndex].mBg3Scroll = scrollWithOffset - ComputeZoomScrollOffset(this, slotIndex);
}

void TileMapView::RefreshBg3FromBottomCopyHalves(s32 slotIndex) {
    u8 *screen;
    s32 negatedBottom;
    s32 parallaxFactor;
    s32 scrollWithOffset;
    s32 scroll;

    screen = BG3_SCR_U8();
    negatedBottom = ComputeNegatedViewBottomPlusOffset(this, slotIndex);
    parallaxFactor = gParallaxFactors[mBg3Layers[slotIndex].mVerticalMode & BG_LAYER_MODE_PARALLAX_INDEX_MASK];
    scrollWithOffset = 0x140000 - (s32) (((s64) negatedBottom * parallaxFactor + 0x800) >> 12);
    scrollWithOffset = scrollWithOffset + mBg3Layers[slotIndex].mVerticalOffset;
    scroll = scrollWithOffset - ComputeZoomScrollOffset(this, slotIndex);
    gVerticalScrolls[slotIndex].mBg3Scroll = scroll;
    if (gSavedBg3ScreenBySlot[slotIndex] == NULL) {
        return;
    }
    if (scroll < 0x10000) {
        if (mBg3HalvesSwapped[slotIndex] == 0) {
            MIi_CpuCopy16(screen, screen + 0x1000, 0x1000);
            mBg3HalvesSwapped[slotIndex] = TRUE;
        }
    } else {
        if (mBg3HalvesSwapped[slotIndex] != 0) {
            MIi_CpuCopy16(gSavedBg3ScreenBySlot[slotIndex], screen + 0x1000, 0x1000);
            mBg3HalvesSwapped[slotIndex] = FALSE;
        }
    }
    if (scroll + 0xc0000 > 0x200000) {
        gVerticalScrolls[slotIndex].mBg3Scroll = gVerticalScrolls[slotIndex].mBg3Scroll - (scroll - 0x140000);
    }
}

void TileMapView::RefreshBg3FromTopCopyHalves(s32 slotIndex) {
    u8 *screen;
    s32 scrollPlusOffset;
    s32 scrollWithOffset;
    s32 scroll;
    s32 parallaxFactor;
    s32 parallaxScroll;
    screen = BG3_SCR_U8();
    scrollPlusOffset = ComputeVerticalScrollPlusOffset(this, slotIndex);
    parallaxFactor = gParallaxFactors[mBg3Layers[slotIndex].mVerticalMode & BG_LAYER_MODE_PARALLAX_INDEX_MASK];
    parallaxScroll = (s32) ((s64) scrollPlusOffset * parallaxFactor + 0x800 >> 12);
    scrollWithOffset = parallaxScroll + mBg3Layers[slotIndex].mVerticalOffset;
    scroll = scrollWithOffset - ComputeZoomScrollOffset(this, slotIndex);
    gVerticalScrolls[slotIndex].mBg3Scroll = scroll;
    if (gSavedBg3ScreenBySlot[slotIndex] == NULL) {
        return;
    }
    if (scroll + 0xc0000 > 0x1f0000) {
        if (mBg3HalvesSwapped[slotIndex] != 0) {
            return;
        }
        MIi_CpuCopy16(screen + 0x1000, screen, 0x1000);
        mBg3HalvesSwapped[slotIndex] = TRUE;
    } else {
        if (mBg3HalvesSwapped[slotIndex] == 0) {
            return;
        }
        MIi_CpuCopy16(gSavedBg3ScreenBySlot[slotIndex], screen, 0x1000);
        mBg3HalvesSwapped[slotIndex] = FALSE;
    }
}

void WriteZoomedPoint(void *tileMapView, s32 scrollX, s32 scrollY, Vector *zoomedPoint, ViewTransform *viewTransform) {
    s32 currentSlot = gCurrentSlot;
    scrollX = scrollX - (viewTransform->mCenterX << 12);
    scrollY = scrollY - (viewTransform->mCenterY << 12);
    scrollX = ComputeFixed12ProductForZoom(gZoom[currentSlot], scrollX);
    s32 zoomedX = scrollX + (viewTransform->mCenterX << 12);
    zoomedPoint->x = zoomedX;
    scrollY = ComputeFixed12ProductForZoom(gZoom[currentSlot], scrollY);
    scrollY += viewTransform->mCenterY << 12;
    zoomedPoint->y = scrollY;
}

s32 ComputeNegatedViewBottomPlusOffset(void *tileMapView, s32 slotIndex) {
    s32 heightWithOffset;

    heightWithOffset = gSlotRectTopBottomNegatedFixed[slotIndex][1] + gViewHeight[slotIndex];
    return -(heightWithOffset + gViewTop[slotIndex]);
}

s32 ComputeVerticalScrollPlusOffset(void *tileMapView, s32 slotIndex) {
    return gVerticalScrolls[slotIndex].mMainScroll + gSlotRectTopBottomNegatedFixed[slotIndex][0];
}

s32 ComputeZoomScrollOffset(void *tileMapView, s32 slotIndex) {
    s32 scroll;
    s32 shiftedScroll;
    s32 zoomedDelta;
    s32 offset;
    offset = 0;
    if ((u8) (gCourseGateFlags & COURSE_START_BANNER_ACTIVE) != 0) {
        scroll = gVerticalScrolls[slotIndex].mMainScroll;
        shiftedScroll = scroll + 0x60000;
        zoomedDelta = (s64) (scroll - shiftedScroll) * gZoom[slotIndex] + 0x800 >> 12;
        offset = (s64) (zoomedDelta + shiftedScroll - scroll) * gZoom[slotIndex] + 0x800 >> 12;
    }
    return offset;
}

void TileMapView::UpdateSlotScroll(Vector *position, Vector *velocity, u8 slotIndex) {
    ViewTransform *viewTransform;
    u16 layerMode;

    viewTransform = mSlotViews[slotIndex].mViews;
    if (gScrollCatchUpRequested[slotIndex] == 0) {
        if (gDeathStartedForScroll[slotIndex] != 0) {
            if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP) == 0 ||
                mWrapMask < TILE_MAP_VIEW_WRAP_MASK_LIMIT) {
                gHorizontalScrolls[slotIndex].mMainScroll = ClampHorizontalScrollToBounds(
                    mSlotViews[slotIndex].mViews, gHorizontalScrolls[slotIndex].mMainScroll, slotIndex);
            }
            gVerticalScrolls[slotIndex].mMainScroll = ClampVerticalScrollToBounds(
                mSlotViews[slotIndex].mViews, gVerticalScrolls[slotIndex].mMainScroll, slotIndex);
            if (gZoom[slotIndex] == 0x1000) {
                mUnk_5a4[slotIndex] = 0;
            } else if (gZoom[slotIndex] >= 0x1200) {
                mUnk_5a4[slotIndex] >>= 1;
            }
        } else if (gPathScrollNextPointIndex[slotIndex] >= 2) {
            AdvancePathScroll(viewTransform, position, velocity, slotIndex);
        } else {
            if (gHorizontalToTargetActive != 0) {
                AdvanceHorizontalToTarget(position, slotIndex);
            } else {
                UpdateHorizontalScroll(viewTransform, velocity, position, slotIndex);
                if (gPathScrollNextPointIndex[slotIndex] != 0) {
                    AdvanceToNextPathPointIfReached(position, slotIndex);
                }
            }
            UpdateVerticalScroll(viewTransform, position, slotIndex);
        }
    } else if (gZoom[slotIndex] > 0x1000) {
        gVerticalScrolls[slotIndex].mMainScroll = ClampVerticalScrollToBounds(
            mSlotViews[slotIndex].mViews, gVerticalScrolls[slotIndex].mMainScroll, slotIndex);
    }
    RefreshScaledScroll(slotIndex);
    if (gViewScrollMode != 2) {
        layerMode = mBg1Layers[slotIndex].mHorizontalMode;
        if (layerMode != 0xffff) {
            if (layerMode >= 0x100) {
                RefreshBg1HorizontalAutoScroll(slotIndex);
            } else {
                RefreshBg1HorizontalParallax(slotIndex);
            }
        }
        layerMode = mBg1Layers[slotIndex].mVerticalMode;
        if (layerMode != 0xffff) {
            (this->*gBg1VerticalModeHandlers[((u32) layerMode << 12) >> 16])(slotIndex);
        }
        layerMode = mBg3Layers[slotIndex].mHorizontalMode;
        if (layerMode != 0xffff) {
            RefreshBg3ParallaxAndSwapHalves(slotIndex);
        }
        layerMode = mBg3Layers[slotIndex].mVerticalMode;
        if (layerMode != 0xffff) {
            (this->*gBg3VerticalModeHandlers[((u32) layerMode << 12) >> 16])(slotIndex);
        }
    }
    gUnreadNegatedVerticalScroll[slotIndex] = -0x100000 - gVerticalScrolls[slotIndex].mMainScroll;
}

u16 TileMapView::FindScrollZoneIndex(s32 horizontal, s32 vertical) {
    u16 i;
    u16 zoneCount;

    zoneCount = mScrollZoneCount;
    for (i = 0; i < zoneCount; i++) {
        if (mScrollZones[i].mTop < vertical && mScrollZones[i].mBottom >= vertical &&
            mScrollZones[i].mLeft <= horizontal && mScrollZones[i].mRight > horizontal) {
            return i;
        }
    }
    return 0xffff;
}

void TileMapView::RefreshZoneOffset(s32 horizontal, s32 vertical, u32 slot) {
    s32 offsetSum;
    u16 i;
    u16 zoneCount;
    u16 zoneIndex;

    zoneIndex = FindScrollZoneIndex(horizontal, vertical);
    if (zoneIndex != 0xffff) {
        mScrollZones[slot].mCurrentOffset =
            (s32) (((s64) ((horizontal - mScrollZones[zoneIndex].mLeft) << 12) * mScrollZones[zoneIndex].mOffsetRatio +
                    0x800) >>
                   12);
    }
    zoneCount = mScrollZoneCount;
    offsetSum = 0;
    for (i = 0; i < zoneCount; i++) {
        offsetSum += mScrollZones[i].mCurrentOffset;
    }
    mZoneOffset[slot] = offsetSum;
}

void TileMapView::InsertSortedScrollEdge(s32 edge, s32 isLeft, u8 regionIndex, s32 slotIndex) {
    s16 i;
    s16 j;

    if (isLeft != 0) {
        for (i = 0; i < 4; i++) {
            if (edge <= mRegionScrollEdges[regionIndex].mLeftEdges[i][slotIndex]) {
                break;
            }
        }
        if (i >= 4) {
            return;
        }
        for (j = 3; j != i; j--) {
            mRegionScrollEdges[regionIndex].mLeftEdges[j][slotIndex] =
                mRegionScrollEdges[regionIndex].mLeftEdges[j - 1][slotIndex];
        }
        mRegionScrollEdges[regionIndex].mLeftEdges[i][slotIndex] = edge;
        mRegionScrollEdges[regionIndex].mLeftEdgeCounts[slotIndex]++;
    } else {
        for (i = 0; i < 4; i++) {
            if (edge >= mRegionScrollEdges[regionIndex].mRightEdges[i][slotIndex]) {
                break;
            }
        }
        if (i >= 4) {
            return;
        }
        for (j = 3; j != i; j--) {
            mRegionScrollEdges[regionIndex].mRightEdges[j][slotIndex] =
                mRegionScrollEdges[regionIndex].mRightEdges[j - 1][slotIndex];
        }
        mRegionScrollEdges[regionIndex].mRightEdges[i][slotIndex] = edge;
        mRegionScrollEdges[regionIndex].mRightEdgeCounts[slotIndex]++;
    }
}

void TileMapView::AddScrollZone(ScrollZone *zone, u32 rectId) {
    RectRecord *rectRecord;
    u16 zoneIndex;

    rectRecord = FindRectById(rectId, NULL);
    zoneIndex = mScrollZoneCount;
    if (zoneIndex >= 16) {
        return;
    }
    mScrollZones[zoneIndex].mTop = zone->mTop;
    if (zone->mBottom != zone->mTop) {
        mScrollZones[zoneIndex].mBottom = zone->mBottom;
    } else {
        mScrollZones[zoneIndex].mBottom = rectRecord->mTop + rectRecord->mHeight;
    }
    mScrollZones[zoneIndex].mLeft = zone->mLeft;
    if (zone->mRight != zone->mLeft) {
        mScrollZones[zoneIndex].mRight = zone->mRight;
    } else {
        mScrollZones[zoneIndex].mRight = rectRecord->mLeft + rectRecord->mWidth;
    }
    mScrollZones[zoneIndex].mOffset = zone->mOffset;
    mScrollZones[zoneIndex].mOffsetRatio = zone->mOffsetRatio;
    mScrollZones[zoneIndex].mCurrentOffset = 0;
    mScrollZoneCount = zoneIndex + 1;
}

// Returns when the buffer exists or the file id is FILE_TABLE_ENTRY_END_FILE_ID; else allocates the 0x3400 byte buffer
// and loads into it.
void LoadCompressedFileUnlessLoaded(void *tileMapView, s32 tableIndex) {
    u8 *buffer;

    buffer = gTileImageFileBuffer;
    if (buffer != NULL) {
        return;
    }
    if (gTileImageFileIds[tableIndex] == FILE_TABLE_ENTRY_END_FILE_ID) {
        return;
    }
    if (buffer == NULL) {
        buffer = (u8 *) AllocBufferFromCurrentHeap(0x3400);
        gTileImageFileBuffer = buffer;
    }
    LoadCompressedFileInto(gTileImageFileIds[tableIndex], buffer);
}

void TileMapView::CopyBg2FrameImages(s32 frameIndex) {
    u8 *charData;
    u16 imageIndex;
    charData = BG2_CHAR_U8();
    if (mBg2CopyFlags & 1) {
        MIi_CpuCopy16(gBg2CharSourceBlock + ((u16) ((s64) (frameIndex << 1)) << 6), charData + 0x380, 0x80);
        MIi_CpuCopy16(gBg2CharSourceBlock + ((u32) ((u16) ((s64) (frameIndex << 1))) + 8 << 6), charData + 0x400, 0x80);
    }
    if (mBg2CopyFlags & 2) {
        imageIndex = frameIndex << 1;
        MIi_CpuCopy16(gBg2CharSourceBlock + (imageIndex << 6), charData + 0x180, 0x80);
        imageIndex = frameIndex << 1;
        MIi_CpuCopy16(gBg2CharSourceBlock + (imageIndex + 8 << 6), charData + 0x200, 0x80);
    }
    if ((mBg2CopyFlags & 4) == 0) {
        imageIndex = frameIndex << 1;
        MIi_CpuCopy16(gBg2CharSourceBlock + (imageIndex << 6), charData + 0x1380, 0x80);
        imageIndex = frameIndex << 1;
        MIi_CpuCopy16(gBg2CharSourceBlock + (imageIndex + 8 << 6), charData + 0x1b80, 0x80);
    }
    if ((mBg2CopyFlags & 8) != 0) {
        imageIndex = frameIndex << 1;
        MIi_CpuCopy16(gBg2CharSourceBlock + (imageIndex << 6), charData + 0x1480, 0x80);
        imageIndex = frameIndex << 1;
        MIi_CpuCopy16(gBg2CharSourceBlock + (imageIndex + 8 << 6), charData + 0x1c80, 0x80);
    }
}

void TileMapView::CopyBg2BlockImagesByTimerParity() {
    u8 *charData;
    s32 imageOffset;
    u8 holdFrame;
    s32 imageIndex;
    charData = BG2_CHAR_U8();
    if (gGlobalTimerId & 1) {
        if (mBg2CopyFlags & 5) {
            mBg2CopyFlags ^= 5;
        }
        MIi_CpuCopy16(gBg2CharSourceBlock + 0x400, charData + 0x380, 0x80);
        MIi_CpuCopy16(gBg2CharSourceBlock + 0x600, charData + 0x400, 0x80);
        MIi_CpuCopy16(gBg2CharSourceBlock + 0x400, charData + 0x2380, 0x80);
        MIi_CpuCopy16(gBg2CharSourceBlock + 0x600, charData + 0x2400, 0x80);
        MIi_CpuCopy16(gBg2CharSourceBlock + 0x400, charData + 0x2480, 0x80);
        MIi_CpuCopy16(gBg2CharSourceBlock + 0x600, charData + 0x2500, 0x80);
        MIi_CpuCopy16(gBg2CharSourceBlock + 0x400, charData + 0x2580, 0x80);
        MIi_CpuCopy16(gBg2CharSourceBlock + 0x600, charData + 0x2600, 0x80);
        holdFrame = gHoldFrameIndex;
        if (holdFrame == mShownHoldFrame) {
            return;
        }
        imageOffset = holdFrame << 1;
        mShownHoldFrame = holdFrame;
        imageIndex = (u16) imageOffset;
        MIi_CpuCopy16(gBg2CharSourceBlock + (imageIndex + 16 << 6), charData + 0x880, 0x80);
        MIi_CpuCopy16(gBg2CharSourceBlock + ((u16) ((u16) imageOffset + 8) + 16 << 6), charData + 0x900, 0x80);
    } else {
        if ((mBg2CopyFlags & 4) == 0) {
            MIi_CpuClear16(0, charData + 0x1380, 0x80);
            MIi_CpuClear16(0, charData + 0x1b80, 0x80);
        }
        if ((mBg2CopyFlags & 5) == 0) {
            mShownCycleFrame = gCycleFrameIndex + 1;
        }
        mBg2CopyFlags |= 5;
    }
}

void TileMapView::CycleBg2HoldTileImages() {
    u8 *charData;
    u8 holdFrame;
    u32 imageOffset;
    holdFrame = gHoldFrameIndex;
    charData = BG2_CHAR_U8();
    if (gGlobalTimerId & 1) {
        if ((mBg2CopyFlags & 2) == 0) {
            mBg2CopyFlags |= 2;
        }
        return;
    }
    if (mBg2CopyFlags & 2) {
        mBg2CopyFlags ^= 2;
        mShownHoldFrame = 0xffff;
    }
    if (holdFrame == mShownHoldFrame) {
        return;
    }
    imageOffset = holdFrame << 1;
    mShownHoldFrame = holdFrame;
    MIi_CpuCopy16(gBg2CharSourceBlock + ((u16) imageOffset + 16 << 6), charData + 0x180, 0x80);
    MIi_CpuCopy16(gBg2CharSourceBlock + ((u16) imageOffset + 16 << 6), charData + 0x880, 0x80);
    CopyBlockCpu16(gBg2CharSourceBlock + (GetBg2CharBlockIndexFirst(imageOffset) << 6), charData + 0x200, 0x80);
    MIi_CpuCopy16(gBg2CharSourceBlock + (GetBg2CharBlockIndexSecond(imageOffset) << 6), charData + 0x900, 0x80);
}

void TileMapView::CycleBg2QuarterTileImages() {
    u8 quarterFrame;
    u8 *charData;
    quarterFrame = gQuarterFrameIndex;
    if (quarterFrame == mShownQuarterFrame) {
        return;
    }
    mShownQuarterFrame = quarterFrame;
    charData = BG2_CHAR_U8();
    MIi_CpuCopy16(gBg2CharSourceBlock + ((s32) ((u16) (quarterFrame << 1)) + 32 << 6), charData + 0x80, 0x80);
    MIi_CpuCopy16(gBg2CharSourceBlock + ((u16) ((u16) ((s32) ((s32) (quarterFrame << 1))) + 8) + 32 << 6),
                  charData + 0x100, 0x80);
}

void TileMapView::CycleBg2TenTileImages() {
    u16 i;
    u16 j;
    u16 imageIndex;
    u8 *charData;

    i = mBg2TenCount + 1;
    if (i >= 7) {
        i = 0;
        j = mBg2TenIndex + 1;
        if (j >= 10) {
            j = i;
        }
        mBg2TenIndex = j;
        imageIndex = gBg2TenImageIndices[j];
        charData = BG2_CHAR_U8();
        MIi_CpuCopy16(gBg2CharSourceBlock + ((imageIndex + 48) << 6), charData + 0x980, 0x80);
        MIi_CpuCopy16(gBg2CharSourceBlock + (((u16) (imageIndex + 12) + 48) << 6), charData + 0xa00, 0x80);
    }
    mBg2TenCount = i;
}

void TileMapView::AdvanceBg2ImagePhases() {
    u8 *charData;
    s32 phase;
    s32 unusedValue;
    u16 firstImageIndex;
    u16 imagePairIndex;
    s32 imageIndex;
    s32 phasePerCall;
    u16 unusedHalf;
    s32 unusedSecondValue;
    u16 k;

    charData = BG2_CHAR_U8();
    phase = mFirstPhase + mPhasePerCall;
    if (phase >= 0x2000) {
        phase &= 0xfff;
        firstImageIndex = mFirstImageIndex;
        if (gIsAlternateTileMode != 0) {
            firstImageIndex = firstImageIndex - 1;
            if (firstImageIndex & 0x8000) {
                firstImageIndex = 7;
            }
        } else {
            firstImageIndex = firstImageIndex + 1;
            if (firstImageIndex >= 8) {
                firstImageIndex = 0;
            }
        }
        mFirstImageIndex = firstImageIndex;
        imageIndex = firstImageIndex + 24;
        MIi_CpuCopy16(gTileImageFileBuffer + (imageIndex << 6), charData + 0x4540, 0x40);
        MIi_CpuCopy16(gTileImageFileBuffer + (imageIndex << 6), charData + 0x4580, 0x40);
        MIi_CpuCopy16(gTileImageFileBuffer + (imageIndex << 6), charData + 0x7b00, 0x40);
        MIi_CpuCopy16(gTileImageFileBuffer + (imageIndex << 6), charData + 0x7b40, 0x40);
        imageIndex = firstImageIndex + 32;
        MIi_CpuCopy16(gTileImageFileBuffer + (imageIndex << 6), charData + 0x4d40, 0x40);
        MIi_CpuCopy16(gTileImageFileBuffer + (imageIndex << 6), charData + 0x4d80, 0x40);
        MIi_CpuCopy16(gTileImageFileBuffer + (imageIndex << 6), charData + 0x7300, 0x40);
        MIi_CpuCopy16(gTileImageFileBuffer + (imageIndex << 6), charData + 0x7340, 0x40);
        imagePairIndex = firstImageIndex << 1;
        MIi_CpuCopy16(gTileImageFileBuffer + ((imagePairIndex + 96) << 6), charData + 0x9100, 0x80);
        MIi_CpuCopy16(gTileImageFileBuffer + ((imagePairIndex + 112) << 6), charData + 0x9900, 0x80);
        MIi_CpuCopy16(gTileImageFileBuffer + ((imagePairIndex + 128) << 6), charData + 0x9180, 0x80);
        MIi_CpuCopy16(gTileImageFileBuffer + ((imagePairIndex + 144) << 6), charData + 0x9980, 0x80);
        imagePairIndex = 14 - imagePairIndex;
        imagePairIndex = imagePairIndex & 15;
        MIi_CpuCopy16(gTileImageFileBuffer + ((imagePairIndex + 96) << 6), charData + 0x9200, 0x80);
        MIi_CpuCopy16(gTileImageFileBuffer + ((imagePairIndex + 112) << 6), charData + 0x9a00, 0x80);
        MIi_CpuCopy16(gTileImageFileBuffer + ((imagePairIndex + 128) << 6), charData + 0x9280, 0x80);
        MIi_CpuCopy16(gTileImageFileBuffer + ((imagePairIndex + 144) << 6), charData + 0x9a80, 0x80);
    }
    mFirstPhase = phase;
    imageIndex = mSecondPhase + mPhasePerCall;
    if (imageIndex >= 0x1000) {
        imageIndex &= 0xfff;
        imagePairIndex = mSecondImageIndex;
        if (gIsAlternateTileMode != 0) {
            imagePairIndex = imagePairIndex - 1;
            if (imagePairIndex & 0x8000) {
                imagePairIndex = 7;
            }
        } else {
            imagePairIndex = imagePairIndex + 1;
            if (imagePairIndex >= 8) {
                imagePairIndex = 0;
            }
        }
        mSecondImageIndex = imagePairIndex;
        phase = imagePairIndex + 24;
        MIi_CpuCopy16(gTileImageFileBuffer + (phase << 6), charData + 0x45c0, 0x40);
        MIi_CpuCopy16(gTileImageFileBuffer + (phase << 6), charData + 0x4600, 0x40);
        MIi_CpuCopy16(gTileImageFileBuffer + (phase << 6), charData + 0x7b80, 0x40);
        MIi_CpuCopy16(gTileImageFileBuffer + (phase << 6), charData + 0x7bc0, 0x40);
        phase = imagePairIndex + 32;
        MIi_CpuCopy16(gTileImageFileBuffer + (phase << 6), charData + 0x4dc0, 0x40);
        MIi_CpuCopy16(gTileImageFileBuffer + (phase << 6), charData + 0x4e00, 0x40);
        MIi_CpuCopy16(gTileImageFileBuffer + (phase << 6), charData + 0x7380, 0x40);
        MIi_CpuCopy16(gTileImageFileBuffer + (phase << 6), charData + 0x73c0, 0x40);
        imagePairIndex = imagePairIndex << 1;
        MIi_CpuCopy16(gTileImageFileBuffer + ((imagePairIndex + 96) << 6), charData + 0x9300, 0x80);
        MIi_CpuCopy16(gTileImageFileBuffer + ((imagePairIndex + 112) << 6), charData + 0x9b00, 0x80);
        MIi_CpuCopy16(gTileImageFileBuffer + ((imagePairIndex + 128) << 6), charData + 0x9380, 0x80);
        MIi_CpuCopy16(gTileImageFileBuffer + ((imagePairIndex + 144) << 6), charData + 0x9b80, 0x80);
        imagePairIndex = 14 - imagePairIndex;
        imagePairIndex = imagePairIndex & 15;
        MIi_CpuCopy16(gTileImageFileBuffer + ((imagePairIndex + 96) << 6), charData + 0x9400, 0x80);
        MIi_CpuCopy16(gTileImageFileBuffer + ((imagePairIndex + 112) << 6), charData + 0x9c00, 0x80);
        MIi_CpuCopy16(gTileImageFileBuffer + ((imagePairIndex + 128) << 6), charData + 0x9480, 0x80);
        MIi_CpuCopy16(gTileImageFileBuffer + ((imagePairIndex + 144) << 6), charData + 0x9c80, 0x80);
    }
    mSecondPhase = imageIndex;
    phasePerCall = mPhasePerCall;
    switch (gPhaseRampState) {
        case PHASE_RAMP_STATE_RAMP_DOWN:
            phasePerCall -= 0x1000;
            if (phasePerCall <= 0) {
                gPhaseRampState = PHASE_RAMP_STATE_SWAP_TILE_MODE;
                phasePerCall = 0;
            }
            break;
        case PHASE_RAMP_STATE_SWAP_TILE_MODE:
            gPhaseRampState = PHASE_RAMP_STATE_RAMP_UP;
            if (gIsAlternateTileMode != 0) {
                gIsAlternateTileMode = 0;
            } else {
                gIsAlternateTileMode = 1;
            }
            mUnk_528 = 0;
            break;
        case PHASE_RAMP_STATE_RAMP_UP:
            phasePerCall += 0x1000;
            if (phasePerCall >= 0x1000) {
                gPhaseRampState = PHASE_RAMP_STATE_FINISHED;
                phasePerCall = 0x1000;
            }
            break;
        case 0:
            if ((gFlags & 0x4000000000000000ULL) != 0) {
                gPhaseRampState = PHASE_RAMP_STATE_RAMP_DOWN;
            }
            break;
        case PHASE_RAMP_STATE_FINISHED:
            break;
    }
    mPhasePerCall = phasePerCall;
}

void TileMapView::CycleBg1FourTileImageSet() {
    u8 *charData;
    u16 imageOffset;

    mImageSetFrames++;
    if (mImageSetFrames < 5) {
        return;
    }
    mImageSetFrames = 0;
    mImageSetIndex++;
    if (mImageSetIndex >= 8) {
        mImageSetIndex = 0;
    }
    charData = BG1_CHAR_U8();
    imageOffset = gBg1FourTileImageOffsets[mImageSetIndex];
    MIi_CpuCopy16(gTileImageFileBuffer + (imageOffset << 6), charData + 0x8000, 0x100);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (imageOffset + 16) << 6), charData + 0x8800, 0x100);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (imageOffset + 32) << 6), charData + 0x8100, 0x100);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (imageOffset + 48) << 6), charData + 0x8900, 0x100);
}

void TileMapView::CycleBg1ThreeTileImageSetLow() {
    u8 *charData;
    u16 imageOffset;

    mImageSetFrames++;
    if (mImageSetFrames < 5) {
        return;
    }
    mImageSetFrames = 0;
    mImageSetIndex++;
    if (mImageSetIndex >= 8) {
        mImageSetIndex = 0;
    }
    charData = BG1_CHAR_U8();
    imageOffset = gImageSetOffsets[mImageSetIndex];
    MIi_CpuCopy16(gTileImageFileBuffer + (imageOffset << 6), charData + 0x4380, 0x100);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (imageOffset + 16) << 6), charData + 0x4b80, 0x100);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (imageOffset + 32) << 6), charData + 0x5380, 0x100);
}

void TileMapView::CycleBg2SixTileImages() {
    u8 *charData;
    u16 imageIndex;

    charData = BG2_CHAR_U8();
    mBg2SixFrames++;
    if (mBg2SixFrames >= 7) {
        mBg2SixFrames = 0;
        mBg2SixIndex++;
        if (mBg2SixIndex >= 6) {
            mBg2SixIndex = 0;
        }
        imageIndex = mBg2SixIndex << 1;
        MIi_CpuCopy16(gTileImageFileBuffer + (imageIndex << 6), charData + 0x6200, 0x80);
        MIi_CpuCopy16(gTileImageFileBuffer + ((imageIndex + 12) << 6), charData + 0x6a00, 0x80);
    }
    AdvanceBg2ImagePhases();
}

void TileMapView::CycleBg1FiveTileImageSet() {
    u8 *charData;
    u16 imageOffset;

    mImageSetFrames++;
    if (mImageSetFrames < 5) {
        return;
    }
    mImageSetFrames = 0;
    mImageSetIndex++;
    if (mImageSetIndex >= 8) {
        mImageSetIndex = 0;
    }
    charData = BG1_CHAR_U8();
    imageOffset = gFiveTileImageOffsets[mImageSetIndex];
    MIi_CpuCopy16(gTileImageFileBuffer + (imageOffset << 6), charData + 0x9000, 0x100);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (imageOffset + 16) << 6), charData + 0x9800, 0x100);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (imageOffset + 32) << 6), charData + 0xa000, 0x100);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (imageOffset + 48) << 6), charData + 0xa800, 0x100);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (imageOffset + 64) << 6), charData + 0xb000, 0x100);
}

void TileMapView::CycleBg3FiveTileImageSet() {
    u8 *charData;
    u16 imageOffset;

    mImageSetFrames++;
    if (mImageSetFrames < 5) {
        return;
    }
    mImageSetFrames = 0;
    mImageSetIndex++;
    if (mImageSetIndex >= 8) {
        mImageSetIndex = 0;
    }
    charData = BG3_CHAR_U8();
    imageOffset = gFiveTileImageOffsets[mImageSetIndex];
    MIi_CpuCopy16(gTileImageFileBuffer + (imageOffset << 6), charData + 0x8000, 0x100);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (imageOffset + 16) << 6), charData + 0x8800, 0x100);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (imageOffset + 32) << 6), charData + 0x8100, 0x100);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (imageOffset + 48) << 6), charData + 0x8900, 0x100);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (imageOffset + 64) << 6), charData + 0x8200, 0x100);
}

void TileMapView::CycleBg1ThreeTileImageSetHigh() {
    u8 *charData;
    u16 imageOffset;

    mImageSetFrames++;
    if (mImageSetFrames < 5) {
        return;
    }
    mImageSetFrames = 0;
    mImageSetIndex++;
    if (mImageSetIndex >= 8) {
        mImageSetIndex = 0;
    }
    charData = BG1_CHAR_U8();
    imageOffset = gImageSetOffsets[mImageSetIndex];
    MIi_CpuCopy16(gTileImageFileBuffer + (imageOffset << 6), charData + 0x8800, 0x100);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (imageOffset + 16) << 6), charData + 0x8900, 0x100);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (imageOffset + 32) << 6), charData + 0x8a00, 0x100);
}

void TileMapView::CycleBg1SixTileImageSet() {
    u8 *charData;
    u16 imageOffset;

    mImageSetFrames++;
    if (mImageSetFrames < 5) {
        return;
    }
    mImageSetFrames = 0;
    mImageSetIndex++;
    if (mImageSetIndex >= 8) {
        mImageSetIndex = 0;
    }
    charData = BG1_CHAR_U8();
    imageOffset = gBg1SixTileImageOffsets[mImageSetIndex];
    MIi_CpuCopy16(gTileImageFileBuffer + (imageOffset << 6), charData + 0xd500, 0x100);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (imageOffset + 16) << 6), charData + 0xdd00, 0x100);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (imageOffset + 32) << 6), charData + 0xd600, 0x100);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (imageOffset + 48) << 6), charData + 0xde00, 0x100);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (imageOffset + 64) << 6), charData + 0xd700, 0x100);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (imageOffset + 80) << 6), charData + 0xdf00, 0x100);
}

void TileMapView::CycleIndexEveryEightCalls() {
    mTileCycleFrames++;
    if (mTileCycleFrames < 8) {
        return;
    }
    mTileCycleFrames = 0;
    mTileCycleIndex++;
    if (mTileCycleIndex >= 4) {
        mTileCycleIndex = 0;
    }
}

void TileMapView::CycleBg3ThreeTileImageSet() {
    u8 *charData;
    u16 imageOffset;

    mImageSetFrames++;
    if (mImageSetFrames < 5) {
        return;
    }
    mImageSetFrames = 0;
    mImageSetIndex++;
    if (mImageSetIndex >= 8) {
        mImageSetIndex = 0;
    }
    charData = BG3_CHAR_U8();
    imageOffset = gImageSetOffsets[mImageSetIndex];
    MIi_CpuCopy16(gTileImageFileBuffer + (imageOffset << 6), charData + 0x8800, 0x100);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (imageOffset + 16) << 6), charData + 0x8900, 0x100);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (imageOffset + 32) << 6), charData + 0x8a00, 0x100);
}

void TileMapView::AdvanceFlagFadeImagesAndBg3Cycle() {
    u8 *charData;
    u16 i;
    u32 shiftedFlags = (u32) (gFlags >> 13);
    u8 lastFlagBits = mLastFlagBits;
    u8 currentFlagBits = shiftedFlags & 7;
    u8 fadingFlagBits = mFadingFlagBits;
    u8 changedFlagBits = currentFlagBits ^ lastFlagBits;
    charData = BG2_CHAR_U8();
    for (i = 0; i < 3; i++) {
        u8 *flagMaskPtr = gFlagFadeMasks + i;
        u8 flagMask = *flagMaskPtr;
        if (fadingFlagBits & flagMask) {
            mImageSteps[i].mStepFrames++;
            u16 stepIndex = mImageSteps[i].mStepIndex;
            if (mImageSteps[i].mStepFrames >= gFlagFadeStepFrames[stepIndex]) {
                mImageSteps[i].mStepFrames = 0;
                flagMask = *flagMaskPtr;
                if (lastFlagBits & flagMask) {
                    stepIndex--;
                    if ((s16) stepIndex <= 0) {
                        stepIndex = 0;
                        fadingFlagBits &= -1 - flagMask;
                    }
                } else {
                    stepIndex = stepIndex + 1;
                    if (stepIndex >= 3) {
                        stepIndex = 3;
                        fadingFlagBits &= -1 - flagMask;
                    }
                }
                mImageSteps[i].mStepIndex = stepIndex;
                s32 imageIndex = stepIndex * 3;
                MIi_CpuCopy16(gTileImageFileBuffer + ((u16) imageIndex << 6), charData + gFlagFadeCharOffsets[i], 0xc0);
                imageIndex = (u16) imageIndex;
                imageIndex += 12;
                MIi_CpuCopy16(gTileImageFileBuffer + ((u16) imageIndex << 6),
                              charData + gFlagFadeCharOffsets[i] + 0x800, 0xc0);
            }
        } else if (changedFlagBits & flagMask) {
            if (lastFlagBits & flagMask) {
                lastFlagBits &= -1 - flagMask;
            } else {
                lastFlagBits |= flagMask;
            }
            fadingFlagBits |= flagMask;
            mImageSteps[i].mStepFrames = 0;
        }
    }
    mLastFlagBits = lastFlagBits;
    mFadingFlagBits = fadingFlagBits;
    mImageSteps[3].mStepFrames++;
    if (mImageSteps[3].mStepFrames < 6) {
        return;
    }
    mImageSteps[3].mStepFrames = 0;
    mImageSteps[3].mStepIndex++;
    if (mImageSteps[3].mStepIndex >= 8) {
        mImageSteps[3].mStepIndex = 0;
    }
    charData = BG3_CHAR_U8();
    u16 cycleImageOffset = gBg3CycleImageOffsets[mImageSteps[3].mStepIndex];
    MIi_CpuCopy16(gTileImageFileBuffer + (cycleImageOffset << 6), charData + 0x4000, 0x100);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (cycleImageOffset + 16) << 6), charData + 0x4100, 0x100);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (cycleImageOffset + 32) << 6), charData + 0x4200, 0x100);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (cycleImageOffset + 48) << 6), charData + 0x4300, 0x100);
}

void TileMapView::CycleBg1FourTileImages() {
    u8 *charBase;
    u16 tileOffset;

    mBg1FourFrames++;
    if (mBg1FourFrames < 15) {
        return;
    }
    mBg1FourFrames = 0;
    charBase = BG1_CHAR_U8();
    tileOffset = mBg1FourIndex * 6;
    MIi_CpuCopy16(gTileImageFileBuffer + ((tileOffset + 96) << 6), charBase + 0x9380, 0x180);
    mBg1FourIndex++;
    if (mBg1FourIndex >= 4) {
        mBg1FourIndex = 0;
    }
}

void TileMapView::AdvanceBg3ImageSequence() {
    s32 currentSlot;
    u16 *sequenceTable;
    u16 imageId;
    u16 sequencePosition;
    u8 *charBase;

    currentSlot = gCurrentSlot;
    mBg3SequenceFrames++;
    sequencePosition = mBg3SequencePosition;
    if (sequencePosition & 0x8000) {
        sequenceTable = gBg3SequenceFrameTables[0];
    } else {
        sequenceTable = gBg3SequenceFrameTables[(sequencePosition >> 8) & 3];
    }
    if (mBg3SequenceFrames < sequenceTable[sequencePosition & 1]) {
        return;
    }
    sequencePosition += 1;
    mBg3SequenceFrames = 0;
    if (!(sequencePosition & 0x8000)) {
        if ((sequencePosition & 0xff) >= gBg3SequenceLengths[(sequencePosition >> 8) & 3]) {
            sequencePosition = (u16) ((u16) (sequencePosition & 0xff00) + 0x100);
            if (sequencePosition >= 0x300) {
                sequencePosition = 0;
            }
        }
    }
    mBg3SequencePosition = sequencePosition;
    if (sequencePosition & 0x8000) {
        sequenceTable = gBg3SequenceImageTables[0];
    } else {
        sequenceTable = gBg3SequenceImageTables[(sequencePosition >> 8) & 3];
    }
    imageId = sequenceTable[sequencePosition & 1];
    if ((gCourseEndFlags & COURSE_END_SLOT_BITS) == 0 && mBg3Layers[currentSlot].mScreenIndex != 0x38 && imageId == 5) {
        Vector point;

        point.x = gHorizontalScrolls[currentSlot].mBg3Scroll;
        point.y = gVerticalScrolls[currentSlot].mBg3Scroll;
        point.x = point.x & 0xff000;
        point.y = point.y & 0x1ff000;
        if (mBg3Layers[currentSlot].mScreenIndex == 15) {
            point.x = 0x2a000 - point.x;
            point.y = 0x150000 - point.y;
        } else {
            point.x = 0x38000 - point.x;
            point.y = 0x148000 - point.y;
        }
        point.x += gHorizontalScrolls[currentSlot].mMainScroll;
        point.y += gVerticalScrolls[currentSlot].mMainScroll;
        point.y *= -1;
        point.z = 0;
        TryCreateWYouganWithSound(point, mRegionIndex[currentSlot]);
        point.x = point.x + 0x100000;
        TryCreateWYouganWithSound(point, mRegionIndex[currentSlot]);
        if (gZoom[currentSlot] == 0x1000 && mShake.mAmplitude == 0) {
            StartShake();
        }
    }
    charBase = BG3_CHAR_U8();
    if (mBg3Layers[currentSlot].mScreenIndex == 15 || mBg3Layers[currentSlot].mScreenIndex == 0x38) {
        MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (imageId << 4) << 6), charBase + 0x8c00, 0x400);
    } else {
        MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (imageId << 4) << 6), charBase + 0x79c0, 0x400);
    }
}

void TileMapView::RefreshAlternateImagePair() {
    u8 *charBase;

    charBase = BG2_CHAR_U8();
    if ((gGlobalTimerId & 2) || (gGlobalTimerId & 4)) {
        if (mAlternatePairLatch != 0) {
            return;
        }
        MIi_CpuCopy16(gBg2CharSourceBlock + 0x1400, charBase + 0x1500, 0x80);
        MIi_CpuCopy16(gBg2CharSourceBlock + 0x1480, charBase + 0x1d00, 0x80);
        mAlternatePairLatch = 1;
    } else {
        if (mAlternatePairLatch == 0) {
            return;
        }
        MIi_CpuCopy16(gBg2CharSourceBlock + 0x1200, charBase + 0x1500, 0x80);
        MIi_CpuCopy16(gBg2CharSourceBlock + 0x1280, charBase + 0x1d00, 0x80);
        mAlternatePairLatch = 0;
    }
}

void TileMapView::RefreshAlternateImage() {
    u8 *charBase;

    charBase = BG2_CHAR_U8();
    if (gGlobalTimerId & 2) {
        if (mAlternateImageLatch != 0) {
            return;
        }
        mBg2CopyFlags |= 8;
        mAlternateImageLatch = 1;
    } else {
        if (mAlternateImageLatch == 0) {
            return;
        }
        mBg2CopyFlags ^= 8;
        MIi_CpuCopy16(gBg2CharSourceBlock + 0x1300, charBase + 0x1480, 0x80);
        MIi_CpuCopy16(gBg2CharSourceBlock + 0x1380, charBase + 0x1c80, 0x80);
        mAlternateImageLatch = 0;
    }
}

void TileMapView::CycleBg3FourTileImages() {
    u8 *charBase;
    u16 tileOffset;

    mImageSetFrames++;
    if (mImageSetFrames < 7) {
        return;
    }
    mImageSetFrames = 0;
    mImageSetIndex++;
    if (mImageSetIndex >= 4) {
        mImageSetIndex = 0;
    }
    charBase = BG3_CHAR_U8();
    tileOffset = gBg3FourTileImageOffsets[mImageSetIndex];
    MIi_CpuCopy16(gTileImageFileBuffer + (tileOffset << 6), charBase + 0x8000, 0x180);
    MIi_CpuCopy16(gTileImageFileBuffer + ((u16) (tileOffset + 16) << 6), charBase + 0x8800, 0x180);
}

void TileMapView::CycleThemeTileImages() {
    s32 currentSlot;
    u16 screenIndex;
    u8 cycleFrameIndex;

    currentSlot = gCurrentSlot;
    if (gMenuOpen != 0) {
        return;
    }
    CopyBg2BlockImagesByTimerParity();
    CycleBg2HoldTileImages();
    CycleBg2QuarterTileImages();
    CycleBg2TenTileImages();
    screenIndex = mBg1Layers[currentSlot].mScreenIndex;
    if (screenIndex != 0xffff) {
        if (gBg1ScreenHandlers[screenIndex] != 0) {
            (this->*gBg1ScreenHandlers[screenIndex])();
        }
    }
    if (gFileAndHandlerTableHandlers[gFileAndHandlerTableIndex] != 0) {
        (this->*gFileAndHandlerTableHandlers[gFileAndHandlerTableIndex])();
    }
    screenIndex = mBg3Layers[currentSlot].mScreenIndex;
    if (screenIndex != 0xffff) {
        if (gBg3ScreenHandlers[screenIndex] != 0) {
            (this->*gBg3ScreenHandlers[screenIndex])();
        }
    }
    RefreshAlternateImagePair();
    RefreshAlternateImage();
    cycleFrameIndex = gCycleFrameIndex;
    if (cycleFrameIndex != mShownCycleFrame) {
        mShownCycleFrame = cycleFrameIndex;
        CopyBg2FrameImages(cycleFrameIndex);
    }
}

void TileMapView::CycleTwoBgPalettes() {
    mFirstPaletteFrames++;
    if (mFirstPaletteFrames >= 16) {
        mFirstPaletteFrames = 0;
        mFirstPaletteIndex++;
        if (mFirstPaletteIndex >= 8) {
            mFirstPaletteIndex = 0;
        }
        if (gFirstPaletteTable != NULL) {  // PORT: the end of the level frees the table first; the DS reads its fast memory at 0 then
            DC_FlushRange(gFirstPaletteTable + (mFirstPaletteIndex << 5), 16);
            GX_BeginLoadBGExtPltt();
            GX_LoadBGExtPltt(gFirstPaletteTable + (mFirstPaletteIndex << 5), 0x74a0, 16);
            GX_EndLoadBGExtPltt();
        }
    }
    mSecondPaletteFrames++;
    if (mSecondPaletteFrames < 8) {
        return;
    }
    mSecondPaletteFrames = 0;
    mSecondPaletteIndex++;
    if (mSecondPaletteIndex >= 8) {
        mSecondPaletteIndex = 0;
    }
    if (gSecondPaletteTable == NULL) {  // PORT: as above
        return;
    }
    DC_FlushRange(gSecondPaletteTable + (mSecondPaletteIndex << 5), 16);
    GX_BeginLoadBGExtPltt();
    GX_LoadBGExtPltt(gSecondPaletteTable + (mSecondPaletteIndex << 5), 0x70a0, 16);
    GX_EndLoadBGExtPltt();
}

void TileMapView::CycleFourBgPalettes() {
    u16 nextTimerValue;
    u16 timerValue;
    u16 stepIndex;
    s32 tableOffset;
    u8 i;
    for (i = 0; i < 4; i++) {
        timerValue = mPaletteCycles[i].mTimer;
        if (timerValue != 0) {
            nextTimerValue = timerValue - 1;
        } else {
            mPaletteCycles[i].mStepIndex = mPaletteCycles[i].mStepIndex + 1;
            nextTimerValue = 4;
            stepIndex = mPaletteCycles[i].mStepIndex;
            if (stepIndex >= 6) {
                stepIndex = 0;
                nextTimerValue = AdvanceRandomAndSetCaller() >> 8 & 0x7f;
            }
            mPaletteCycles[i].mStepIndex = stepIndex;
            tableOffset = gPaletteCycleStepOffsets[stepIndex] + (i << 2) << 4;
            if (gPaletteCycleTable != NULL) {  // PORT: as above
                DC_FlushRange(gPaletteCycleTable + tableOffset, 16);
                GX_BeginLoadBGExtPltt();
                GX_LoadBGExtPltt(gPaletteCycleTable + tableOffset, (i << 5) + 0x4600, 16);
                GX_EndLoadBGExtPltt();
            }
        }
        mPaletteCycles[i].mTimer = nextTimerValue;
    }
}

void TileMapView::AdvancePathOffsetHorizontal(s32 slot) {
    s32 newSpeed;
    s32 targetSpeed;
    s32 *speedPtr;
    s32 currentSpeed;
    speedPtr = &mPathScroll[slot].mHorizontalSpeed;
    targetSpeed = mPathScroll[slot].mHorizontalTargetSpeed;
    currentSpeed = *speedPtr;
    if (targetSpeed == 0) {
        newSpeed = currentSpeed - mPathScroll[slot].mHorizontalSpeedPerCall;
        if (mPathScroll[slot].mHorizontalSpeedPerCall > 0) {
            if (newSpeed < 0) {
                newSpeed = 0;
            }
        } else {
            if (newSpeed > 0) {
                newSpeed = 0;
            }
        }
    } else {
        newSpeed = currentSpeed + mPathScroll[slot].mHorizontalSpeedPerCall;
        if (targetSpeed > 0) {
            if (newSpeed >= targetSpeed) {
                newSpeed = targetSpeed;
            }
        } else {
            if (newSpeed <= targetSpeed) {
                newSpeed = targetSpeed;
            }
        }
    }
    *speedPtr = newSpeed;
    targetSpeed = ClampHorizontalScrollToBounds(
        mSlotViews[slot].mViews, newSpeed + gHorizontalScrolls[slot].mMainScroll + mPathScroll[slot].mHorizontalOffset,
        slot);
    gHorizontalScrolls[slot].mMainScroll = targetSpeed;
    gLeftScrollBounds[slot] = targetSpeed;
    gRightScrollBounds[slot] = targetSpeed + 0x100000;
    mPathScroll[slot].mHorizontalOffset = ApproachZero(mPathScroll[slot].mHorizontalOffset, 0x100);
}

void TileMapView::AdvancePathOffsetVertical(s32 slot) {
    s32 newSpeed;
    s32 targetSpeed;
    s32 *speedPtr;
    s32 currentSpeed;
    u32 currentScroll;
    currentSpeed = mPathScroll[slot].mVerticalSpeed;
    targetSpeed = mPathScroll[slot].mVerticalTargetSpeed;
    speedPtr = &mPathScroll[slot].mVerticalSpeed;
    if (targetSpeed == 0) {
        newSpeed = currentSpeed - mPathScroll[slot].mVerticalSpeedPerCall;
        if (mPathScroll[slot].mVerticalSpeedPerCall > 0) {
            if (newSpeed < 0) {
                newSpeed = 0;
            }
        } else {
            if (newSpeed > 0) {
                newSpeed = 0;
            }
        }
    } else {
        newSpeed = currentSpeed + mPathScroll[slot].mVerticalSpeedPerCall;
        if (targetSpeed >= 0) {
            if (newSpeed >= targetSpeed) {
                newSpeed = targetSpeed;
            }
        } else {
            if (newSpeed <= targetSpeed) {
                newSpeed = targetSpeed;
            }
        }
    }
    *speedPtr = newSpeed;
    currentScroll = gVerticalScrolls[slot].mMainScroll;
    gVerticalScrolls[slot].mMainScroll =
        ClampVerticalScrollToBounds(mSlotViews[slot].mViews, currentScroll + newSpeed, slot);
}

BOOL TileMapView::IsPathPointReachedHorizontally(s32 slot) {
    PathPoint *targetPoint;
    s32 pointXFixed;
    s32 scrollPlusOffset;
    s32 speedPerCall;
    u16 pathRectId;
    s32 pointX;
    u8 objectRectId;
    PathScroll *pathScroll;
    if (GetObjectBySlot(slot) == NULL) {
        return FALSE;
    }
    pathRectId = mPathScroll[slot].mContainingRectId;
    objectRectId = GetObjectBySlot(slot)->mContainingRectId;
    if (objectRectId != (u8) pathRectId) {
        return FALSE;
    }
    pathScroll = &mPathScroll[slot];
    targetPoint = mPathScroll[slot].mTargetPoint;
    scrollPlusOffset = gHorizontalScrolls[slot].mMainScroll + 0x80000;
    pointX = targetPoint->mX;
    pointXFixed = pointX << 12;
    if (targetPoint == pathScroll->mFirstPoint) {
        if (pointX <= targetPoint[1].mX) {
            if (scrollPlusOffset < pointXFixed) {
                return FALSE;
            }
        } else {
            if (scrollPlusOffset > pointXFixed) {
                return FALSE;
            }
        }
    } else {
        speedPerCall = mPathScroll[slot].mHorizontalSpeedPerCall;
        if (speedPerCall == 0) {
            return TRUE;
        }
        if (speedPerCall > 0) {
            if (scrollPlusOffset < pointXFixed) {
                return FALSE;
            }
        } else {
            if (scrollPlusOffset > pointXFixed) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

BOOL TileMapView::IsPathPointReachedVertically(s32 slot) {
    PathPoint *targetPoint;
    s32 pointYFixed;
    s32 scrollPlusOffset;
    s32 speedPerCall;
    u16 pathRectId;
    s32 pointY;
    u8 objectRectId;
    PathScroll *pathScroll;
    if (GetObjectBySlot(slot) == NULL) {
        return FALSE;
    }
    pathRectId = mPathScroll[slot].mContainingRectId;
    objectRectId = GetObjectBySlot(slot)->mContainingRectId;
    if (objectRectId != (u8) pathRectId) {
        return FALSE;
    }
    pathScroll = &mPathScroll[slot];
    targetPoint = mPathScroll[slot].mTargetPoint;
    scrollPlusOffset = gVerticalScrolls[slot].mMainScroll + 0x60000;
    pointY = targetPoint->mY;
    pointYFixed = pointY << 12;
    if (targetPoint == pathScroll->mFirstPoint) {
        if (pointY <= targetPoint[1].mY) {
            if (scrollPlusOffset < pointYFixed) {
                return FALSE;
            }
        } else {
            if (scrollPlusOffset > pointYFixed) {
                return FALSE;
            }
        }
    } else {
        speedPerCall = mPathScroll[slot].mVerticalSpeedPerCall;
        if (speedPerCall == 0) {
            return TRUE;
        }
        if (speedPerCall > 0) {
            if (scrollPlusOffset < pointYFixed) {
                return FALSE;
            }
        } else {
            if (scrollPlusOffset > pointYFixed) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

void TileMapView::StartScrollCatchUpAndClearOffsets(s32 slotIndex) {
    gScrollCatchUpRequested[slotIndex] = 1;
    StartScrollCatchUp(slotIndex);
    mHorizontalLead[slotIndex] = 0;
    mKeyScrollOffset[slotIndex] = 0;
}

void TileMapView::AdvanceToNextPathPoint(Vector *position, s32 slot) {
    u8 *pointIndexPtr;
    PathPoint *nextPoint;
    PathPoint *currentPoint;
    s32 horizontalFactor;
    s32 loopStartIndex;
    s32 verticalFactor;
    u32 pointIndex;
    s32 angleIndex;
    s32 horizontalTargetSpeed;
    s32 verticalTargetSpeed;
    PathPoint **targetPointPtr;
    Vector *viewVelocity;
    pointIndexPtr = &gPathScrollNextPointIndex[slot];
    pointIndex = *pointIndexPtr;
    if (pointIndex == 0x7f) {
        return;
    }
    targetPointPtr = &mPathScroll[slot].mTargetPoint;
    currentPoint = *targetPointPtr;
    if (pointIndex >= mPathScroll[slot].mPointCount) {
        switch (mPathScroll[slot].mEndAction) {
            case PATH_SCROLL_END_ACTION_CLEAR_OFFSETS:
                if (mPathScroll[slot].mLoopStartIndex != 0) {
                    *pointIndexPtr = 0x7f;
                } else {
                    *pointIndexPtr = 0;
                }
                gLeftScrollBounds[slot] = 0;
                gRightScrollBounds[slot] = 0;
                StartScrollCatchUpAndClearOffsets(slot);
                return;

            case PATH_SCROLL_END_ACTION_ZERO_SPEEDS:
                *pointIndexPtr = 0x7f;
                mPathScroll[slot].mHorizontalTargetSpeed = 0;
                mPathScroll[slot].mVerticalTargetSpeed = 0;
                return;

            case PATH_SCROLL_END_ACTION_LEFT_EDGE:
                *pointIndexPtr = 0;
                StartScrollCatchUpAndClearOffsets(slot);
                InsertSortedScrollEdge(gHorizontalScrolls[slot].mMainScroll, 1, mRegionIndex[slot], slot);
                return;

            case PATH_SCROLL_END_ACTION_RIGHT_EDGE:
                *pointIndexPtr = 0;
                StartScrollCatchUpAndClearOffsets(slot);
                InsertSortedScrollEdge(gHorizontalScrolls[slot].mMainScroll + 0x100000, 0, mRegionIndex[slot], slot);
                return;

            case PATH_SCROLL_END_ACTION_LOOP:
                loopStartIndex = mPathScroll[slot].mLoopStartIndex;
                nextPoint = mPathScroll[slot].mFirstPoint;
                pointIndex = 0;
                while (pointIndex != loopStartIndex) {
                    pointIndex = (u16) (pointIndex + 1);
                    nextPoint += 1;
                }
                *pointIndexPtr = pointIndex;
                break;
        }

    } else {
        nextPoint = currentPoint + 1;
    }
    if (pointIndex == 1) {
        viewVelocity = &gSlotViewVelocity[slot];
        mPathScroll[slot].mHorizontalOffset = viewVelocity->x;
    }
    mPathScroll[slot].mTargetX = nextPoint->mX << 12;
    mPathScroll[slot].mTargetY = nextPoint->mY << 12;
    angleIndex = FX_Atan2Idx(nextPoint->mY - currentPoint->mY << 12, nextPoint->mX - currentPoint->mX << 12) >> 4;
    horizontalFactor = FX_SinCosTable_[angleIndex * 2 + 1];
    horizontalTargetSpeed = (s32) ((s64) horizontalFactor * currentPoint->mTargetSpeed + 0x800 >> 12);
    mPathScroll[slot].mHorizontalTargetSpeed = horizontalTargetSpeed;
    if (horizontalTargetSpeed != 0) {
        mPathScroll[slot].mHorizontalSpeedPerCall =
            (s32) ((s64) horizontalFactor * currentPoint->mSpeedPerCall + 0x800 >> 12);
    }
    verticalFactor = FX_SinCosTable_[angleIndex * 2];
    verticalTargetSpeed = (s32) ((s64) verticalFactor * currentPoint->mTargetSpeed + 0x800 >> 12);
    mPathScroll[slot].mVerticalTargetSpeed = verticalTargetSpeed;
    if (verticalTargetSpeed != 0) {
        mPathScroll[slot].mVerticalSpeedPerCall =
            (s32) ((s64) verticalFactor * currentPoint->mSpeedPerCall + 0x800 >> 12);
    }
    *targetPointPtr = nextPoint;
    gPathScrollNextPointIndex[slot]++;
}

void TileMapView::StartPathScroll(u32 pathCode, u16 rectId) {
    Path *entry;
    PathPoint *element;
    u32 shifted;
    u32 nibble;

    entry = FindPathById(pathCode);
    mPathScroll[0].mPointCount = entry->mPointCount;
    mPathScroll[1].mPointCount = entry->mPointCount;
    element = gCourseTables[11].mPathPoints + entry->mFirstPointIndex;
    mPathScroll[0].mFirstPoint = element;
    mPathScroll[0].mTargetPoint = element;
    mPathScroll[1].mTargetPoint = element;
    gPathScrollNextPointIndex[0] = 1;
    gPathScrollNextPointIndex[1] = 1;
    mUnk_5a4[0] = 0;
    mUnk_5a4[1] = 0;
    mPathScroll[0].mContainingRectId = rectId;
    mPathScroll[1].mContainingRectId = rectId;
    nibble = (u8) (pathCode >> 4) & 0xf;
    shifted = pathCode >> 8;
    mPathScroll[0].mPathCodeNibble = nibble;
    mPathScroll[1].mPathCodeNibble = nibble;
    mPathScroll[0].mLoopStartIndex = shifted;
    mPathScroll[1].mLoopStartIndex = shifted;
    mPathScroll[0].mEndAction = (u8) (pathCode >> 16) & 0xf;
    mPathScroll[1].mEndAction = (u8) (pathCode >> 16) & 0xf;
    mPathScroll[0].mAxisMode = (u8) (pathCode >> 20) & 0xf;
    mPathScroll[1].mAxisMode = (u8) (pathCode >> 20) & 0xf;
    pathCode >>= 24;
    if (pathCode != 0) {
        u16 reduced = entry->mPointCount - pathCode;
        mPathScroll[0].mPointCount = reduced;
        mPathScroll[1].mPointCount = reduced;
        for (; pathCode != 0; pathCode--) {
            element += 1;
        }
        mPathScroll[0].mTargetPoint = element;
        mPathScroll[1].mTargetPoint = element;
    }
}

void TileMapView::AdvanceToNextPathPointIfReached(Vector *position, s32 slot) {
    switch (mPathScroll[slot].mAxisMode) {
        default:
        case PATH_SCROLL_AXIS_MODE_BOTH:
            if (IsPathPointReachedHorizontally(slot) != 1) {
                return;
            }
            if (IsPathPointReachedVertically(slot) != 1) {
                return;
            }
            AdvanceToNextPathPoint(position, slot);
            break;
        case PATH_SCROLL_AXIS_MODE_HORIZONTAL:
            if (IsPathPointReachedHorizontally(slot) != 1) {
                return;
            }
            AdvanceToNextPathPoint(position, slot);
            break;
        case PATH_SCROLL_AXIS_MODE_VERTICAL:
            if (IsPathPointReachedVertically(slot) != 1) {
                return;
            }
            AdvanceToNextPathPoint(position, slot);
            break;
    }
}

void TileMapView::AdvancePathScroll(ViewTransform *viewTransform, Vector *position, Vector *velocity, s32 slot) {
    if ((gCourseEndFlags & COURSE_END_SLOT_BITS) != 0) {
        gPathScrollNextPointIndex[slot] = 0;
        gLeftScrollBounds[slot] = 0;
        gLeftBoundOverrides[slot] = 0;
        gRightScrollBounds[slot] = 0;
        gUnreadRightScrollBoundCopy[slot] = 0;
        StartScrollCatchUpAndClearOffsets(slot);
        return;
    }
    if ((u8) (gExecuteBlockedMask & 4) != 0) {
        return;
    }
    switch (mPathScroll[slot].mAxisMode) {
        default:
        case PATH_SCROLL_AXIS_MODE_BOTH:
            AdvancePathOffsetHorizontal(slot);
            AdvancePathOffsetVertical(slot);
            if (IsPathPointReachedHorizontally(slot) == 1 && IsPathPointReachedVertically(slot) == 1) {
                AdvanceToNextPathPoint(position, slot);
            }
            break;
        case PATH_SCROLL_AXIS_MODE_HORIZONTAL:
            AdvancePathOffsetHorizontal(slot);
            if (IsPathPointReachedHorizontally(slot) == 1) {
                AdvanceToNextPathPoint(position, slot);
            }
            UpdateVerticalScroll(viewTransform, position, slot);
            break;
        case PATH_SCROLL_AXIS_MODE_VERTICAL:
            UpdateHorizontalScroll(viewTransform, velocity, position, slot);
            AdvancePathOffsetVertical(slot);
            if (IsPathPointReachedVertically(slot) == 1) {
                AdvanceToNextPathPoint(position, slot);
            }
            break;
    }
    if (gPathScrollResetFlags[slot] == 0) {
        return;
    }
    gPathScrollNextPointIndex[slot] = 0;
    gLeftScrollBounds[slot] = 0;
    gLeftBoundOverrides[slot] = 0;
    gRightScrollBounds[slot] = 0;
    gUnreadRightScrollBoundCopy[slot] = 0;
    StartScrollCatchUpAndClearOffsets(slot);
}

s32 TileMapView::GetPathOffsetHorizontal(s32 slot) {
    return mPathScroll[slot].mHorizontalSpeed;
}

void TileMapView::GetOrCreateTilePage(TileRectWriter *writer) {
    u32 pageTableIndex;
    u16 pageIndex;
    u16 *newPage;
    u8 *pageIndexPtr;
    u8 *tileBytes;
    if (writer->mColumn >= RECT_WRITER_COLUMN_LIMIT || writer->mRow >= RECT_WRITER_ROW_LIMIT) {
        writer->mPageIndex = RECT_WRITER_NO_PAGE;
        return;
    }
    pageTableIndex = (u16) (((u32) (writer->mRow >> 4 << 21) >> 16) + ((u32) (writer->mColumn << 12) >> 16));
    pageIndexPtr = &mTilePageIndices[pageTableIndex];
    if (*pageIndexPtr == 0) {
        pageIndex = mNextTilePageIndex;
        tileBytes = (u8 *) this;
        (tileBytes + pageTableIndex)[0x64] = pageIndex;
        if (((u8 *) this + pageTableIndex)[0x264] == 0) {
            ((u8 *) this + pageTableIndex)[0x264] = pageIndex;
        }
        if (gTilePages[pageIndex] == NULL) {
            newPage = (u16 *) AllocBufferFromCurrentHeap(0x200);
            MIi_CpuClear16(gTileValueTable[14], newPage, 0x200);
            gTilePages[pageIndex] = newPage;
        }
        mNextTilePageIndex = pageIndex + 1;
    }
    if (writer->mTileValue >= 1 && writer->mTileValue <= RECT_WRITER_ATTRIBUTE_TILE_LAST) {
        mAttributePageIndices[pageTableIndex] = gAttributePageIndicesByTileValue[writer->mTileValue - 1];
    }
    writer->mPageIndex = *pageIndexPtr;
    writer->mPageEntryIndex = writer->mColumn & 0xf;
    writer->mPageEntryIndex = writer->mPageEntryIndex | (u32) ((u16) (writer->mRow & 0xf) << 20) >> 16;
}

void TileMapView::ReplaceSixTileValuesAtRandom(TileRectWriter *writer) {
    u32 draw;

    draw = (AdvanceRandomAndSetCaller() << 8) >> 16;
    if (writer->mTileValue >= RECT_WRITER_RANDOM_TILE_FIRST && writer->mTileValue <= RECT_WRITER_RANDOM_TILE_LAST) {
        writer->mTileValue = gSixAndFourRandomTileValues[draw & 7];
    }
}

void TileMapView::ReplaceSixAndHighTileValuesAtRandom(TileRectWriter *writer) {
    u32 draw;

    draw = (AdvanceRandomAndSetCaller() << 8) >> 16;
    if (writer->mTileValue >= RECT_WRITER_RANDOM_TILE_FIRST && writer->mTileValue <= RECT_WRITER_RANDOM_TILE_LAST) {
        writer->mTileValue = gSixAndHighRandomTileValues[draw & 7];
    } else if (writer->mTileValue >= RECT_WRITER_SIX_HIGH_RANDOM_TILE_FIRST &&
               writer->mTileValue <= RECT_WRITER_SIX_HIGH_RANDOM_TILE_LAST) {
        writer->mTileValue = gSixAndHighRandomTileValues[draw & 7] + 0x30;
    }
}

void TileMapView::ReplaceTileFromViewTableAtRandom(TileRectWriter *writer) {
    u32 randomValue;

    randomValue = (AdvanceRandomAndSetCaller() << 8) >> 16;
    if (writer->mTileValue >= RECT_WRITER_RANDOM_TILE_FIRST && writer->mTileValue <= RECT_WRITER_RANDOM_TILE_LAST) {
        writer->mTileValue = gTileMapViewTileValueTable[randomValue & 7];
    }
}

void TileMapView::ReplaceSixTileValuesAtRandom2(TileRectWriter *writer) {
    u32 randomValue;

    randomValue = (AdvanceRandomAndSetCaller() << 8) >> 16;
    if (writer->mTileValue >= RECT_WRITER_RANDOM_TILE_FIRST && writer->mTileValue <= RECT_WRITER_RANDOM_TILE_LAST) {
        writer->mTileValue = gSixAndFourRandomTileValues[randomValue & 7];
    }
}

void TileMapView::ReplaceThreeTileValuesAtRandom(TileRectWriter *writer) {
    u32 draw;

    draw = (AdvanceRandomAndSetCaller() << 8) >> 16;
    if (writer->mTileValue >= RECT_WRITER_RANDOM_TILE_FIRST &&
        writer->mTileValue <= RECT_WRITER_THREE_RANDOM_TILE_LAST) {
        writer->mTileValue = gThreeRandomTileValues[draw & 3];
    }
}

void TileMapView::ReplaceFourTileValuesAtRandom(TileRectWriter *writer) {
    u32 draw;

    draw = (AdvanceRandomAndSetCaller() << 8) >> 16;
    if (writer->mTileValue >= RECT_WRITER_RANDOM_TILE_FIRST &&
        writer->mTileValue <= RECT_WRITER_FOUR_RANDOM_TILE_LAST) {
        writer->mTileValue = gSixAndFourRandomTileValues[draw & 3];
    }
}

void TileMapView::ReplaceFourHighTileValuesAtRandom(TileRectWriter *writer) {
    u32 draw;

    draw = (AdvanceRandomAndSetCaller() << 8) >> 16;
    if (writer->mTileValue >= RECT_WRITER_FOUR_HIGH_RANDOM_TILE_FIRST &&
        writer->mTileValue <= RECT_WRITER_FOUR_HIGH_RANDOM_TILE_LAST) {
        writer->mTileValue = gSixAndFourRandomTileValues[draw & 3];
        writer->mTileValue += 0x60;
    }
}

void TileMapView::ReplaceFlaggedTileValue(TileRectWriter *writer, u32 listIndex) {
    u16 x;
    u16 y;
    u16 z;
    u16 columnInPage;
    s32 flagBits;
    x = (u16) ((writer->mRow & 0xf0) >> 4 << 9);
    y = writer->mRow & 0xf;
    x = x + y;
    z = writer->mColumn & 0x1f0;
    x = x + z;
    columnInPage = writer->mColumn & 0xf;
    flagBits = gTileChangeFlagTables[writer->mFlagTableIndex][x];
    if ((flagBits & gTileColumnBitMasks[columnInPage]) == 0) {
        return;
    }
    writer->mTileValue = gTileValueTable[gFlaggedTileValueIndices[listIndex]];
}

void TileMapView::ReadTileEntry(TileRectWriter *writer, s32 offset) {
    writer->mTileValue = writer->mEntries[offset] & 0xff;
    writer->mTileValue = writer->mTileValue | ((u16) ((writer->mEntries[offset + 1] & 0xff) << 8));
}

void TileMapView::StoreDecodedTile(TileRectWriter *writer) {
    u16 listIndex;
    u16 matched;
    s32 isLinkSession;

    if (writer->mTileValue >= 1 && writer->mTileValue <= RECT_WRITER_ATTRIBUTE_TILE_LAST) {
        return;
    }
    if (gFileAndHandlerTableIndex != 0xffff && gRandomTileValueHandlers[gFileAndHandlerTableIndex] != 0) {
        (this->*(gRandomTileValueHandlers[gFileAndHandlerTableIndex]))(writer);
    }
    isLinkSession = gLinkSessionKind != 0;
    if (isLinkSession == 0) {
        listIndex = 0;
        matched = 0;
        while (gFlaggedTileValues[listIndex] != 0xffff) {
            listIndex++;
            if (writer->mTileValue == gFlaggedTileValues[listIndex]) {
                matched++;
                break;
            }
        }
        if (matched != 0) {
            ReplaceFlaggedTileValue(writer, listIndex);
        }
    }
    gTilePages[writer->mPageIndex][writer->mPageEntryIndex] = writer->mTileValue;
}

void TileMapView::WriteEntryRow(TileRectWriter *writer, s32 *position, s32 count) {
    s32 writtenCount;
    s32 i;
    s32 rowEnd;
    s32 j;
    s32 columnsBeforeLastRun;

    s32 entryIndex = *position;
    s32 scanIndex = entryIndex;
    u8 *entryPointer = writer->mEntries + scanIndex;
    for (;;) {
        if ((*entryPointer & 1) == 1) {
            break;
        }
        if (writer->mEntries[scanIndex] == RECT_WRITER_ENTRY_ROW_END) {
            break;
        }
        entryPointer += 3;
        scanIndex += 3;
    }
    s32 secondRunEnd = scanIndex;
    entryPointer = writer->mEntries + secondRunEnd;
    for (;;) {
        if ((*entryPointer & 1) != 1) {
            break;
        }
        if (writer->mEntries[secondRunEnd] == RECT_WRITER_ENTRY_ROW_END) {
            break;
        }
        entryPointer += 3;
        secondRunEnd += 3;
    }
    rowEnd = secondRunEnd;
    entryPointer = writer->mEntries + rowEnd;
    for (;;) {
        if (*entryPointer == RECT_WRITER_ENTRY_ROW_END) {
            break;
        }
        rowEnd++;
        entryPointer++;
    }
    u32 startColumn = writer->mColumn;
    if (scanIndex == secondRunEnd && scanIndex == rowEnd) {
        if (count < 0) {
            count = -count;
            writer->mColumn = startColumn + (count - 1);
            scanIndex -= 3;
            writtenCount = 0;
            for (; writtenCount < count; writtenCount++) {
                if (writer->mEntries[scanIndex] != RECT_WRITER_ENTRY_TILE) {
                    break;
                }
                ReadTileEntry(writer, scanIndex + 1);
                GetOrCreateTilePage(writer);
                if (writer->mPageIndex != RECT_WRITER_NO_PAGE) {
                    StoreDecodedTile(writer);
                }
                writer->mColumn--;
                scanIndex -= 3;
                if (scanIndex < entryIndex) {
                    break;
                }
            }
            if (scanIndex >= entryIndex) {
                i = scanIndex;
                for (; i >= entryIndex; i -= 3) {
                    if (writer->mEntries[i] == RECT_WRITER_ENTRY_TILE) {
                        break;
                    }
                }
                if (i >= entryIndex && writer->mEntries[i] == RECT_WRITER_ENTRY_TILE) {
                    s32 scanPosition = scanIndex;
                    j = count - (i / 3 + 1);
                    for (; writtenCount < j; writtenCount++) {
                        ReadTileEntry(writer, scanPosition + 1);
                        GetOrCreateTilePage(writer);
                        if (writer->mPageIndex != RECT_WRITER_NO_PAGE) {
                            StoreDecodedTile(writer);
                        }
                        writer->mColumn--;
                        scanPosition -= 3;
                        if (scanPosition <= i) {
                            scanPosition = scanIndex;
                        }
                    }
                    for (; writtenCount < count; writtenCount++) {
                        ReadTileEntry(writer, i + 1);
                        GetOrCreateTilePage(writer);
                        if (writer->mPageIndex != RECT_WRITER_NO_PAGE) {
                            StoreDecodedTile(writer);
                        }
                        writer->mColumn--;
                        i -= 3;
                    }
                } else {
                    i = scanIndex;
                    for (; writtenCount < count; writtenCount++) {
                        ReadTileEntry(writer, i + 1);
                        GetOrCreateTilePage(writer);
                        if (writer->mPageIndex != RECT_WRITER_NO_PAGE) {
                            StoreDecodedTile(writer);
                        }
                        writer->mColumn--;
                        i -= 3;
                        if (i < entryIndex) {
                            i = scanIndex;
                        }
                    }
                }
            }
            writer->mColumn = startColumn;
            writer->mRow++;
        } else {
            writtenCount = 0;
            for (; writtenCount < count; writtenCount++) {
                if (writer->mEntries[entryIndex] != RECT_WRITER_ENTRY_TILE) {
                    break;
                }
                ReadTileEntry(writer, entryIndex + 1);
                GetOrCreateTilePage(writer);
                if (writer->mPageIndex != RECT_WRITER_NO_PAGE) {
                    StoreDecodedTile(writer);
                }
                writer->mColumn++;
                entryIndex += 3;
                if (entryIndex >= scanIndex) {
                    break;
                }
            }
            if (entryIndex < scanIndex) {
                i = entryIndex;
                for (; i < scanIndex; i += 3) {
                    if (writer->mEntries[i] == RECT_WRITER_ENTRY_TILE) {
                        break;
                    }
                }
                if (writer->mEntries[i] == RECT_WRITER_ENTRY_TILE) {
                    j = count - (scanIndex - i) / 3;
                    scanIndex = entryIndex;
                    for (; writtenCount < j; writtenCount++) {
                        ReadTileEntry(writer, scanIndex + 1);
                        GetOrCreateTilePage(writer);
                        if (writer->mPageIndex != RECT_WRITER_NO_PAGE) {
                            StoreDecodedTile(writer);
                        }
                        writer->mColumn++;
                        scanIndex += 3;
                        if (scanIndex >= i) {
                            scanIndex = entryIndex;
                        }
                    }
                    for (; writtenCount < count; writtenCount++) {
                        ReadTileEntry(writer, i + 1);
                        GetOrCreateTilePage(writer);
                        if (writer->mPageIndex != RECT_WRITER_NO_PAGE) {
                            StoreDecodedTile(writer);
                        }
                        writer->mColumn++;
                        i += 3;
                    }
                    writer->mColumn = startColumn;
                    writer->mRow++;
                } else {
                    i = entryIndex;
                    for (; writtenCount < count; writtenCount++) {
                        ReadTileEntry(writer, i + 1);
                        GetOrCreateTilePage(writer);
                        if (writer->mPageIndex != RECT_WRITER_NO_PAGE) {
                            StoreDecodedTile(writer);
                        }
                        writer->mColumn++;
                        i += 3;
                        if (i >= scanIndex) {
                            i = entryIndex;
                        }
                    }
                    writer->mColumn = startColumn;
                    writer->mRow++;
                }
            }
        }
    } else {
        s32 lastRunCount = (rowEnd - secondRunEnd) / 3;
        if (count < 0) {
            count = -count;
        }
        columnsBeforeLastRun = count - lastRunCount;
        j = entryIndex;
        writtenCount = 0;
        for (; writtenCount < count; writtenCount++) {
            if (entryIndex + writtenCount * 3 >= scanIndex) {
                break;
            }
            ReadTileEntry(writer, j + 1);
            GetOrCreateTilePage(writer);
            if (writer->mPageIndex != RECT_WRITER_NO_PAGE) {
                StoreDecodedTile(writer);
            }
            writer->mColumn++;
            j += 3;
            if (j >= scanIndex) {
                j = entryIndex;
            }
        }
        entryIndex = scanIndex;
        for (; writtenCount < count; writtenCount++) {
            if (writtenCount >= columnsBeforeLastRun) {
                break;
            }
            ReadTileEntry(writer, entryIndex + 1);
            GetOrCreateTilePage(writer);
            if (writer->mPageIndex != RECT_WRITER_NO_PAGE) {
                StoreDecodedTile(writer);
            }
            writer->mColumn++;
            entryIndex += 3;
            if (entryIndex >= secondRunEnd) {
                entryIndex = scanIndex;
            }
        }
        entryIndex = secondRunEnd;
        for (; writtenCount < count; writtenCount++) {
            ReadTileEntry(writer, entryIndex + 1);
            GetOrCreateTilePage(writer);
            if (writer->mPageIndex != RECT_WRITER_NO_PAGE) {
                StoreDecodedTile(writer);
            }
            writer->mColumn++;
            entryIndex += 3;
            if (entryIndex >= rowEnd) {
                entryIndex = secondRunEnd;
            }
        }
        writer->mColumn = startColumn;
        writer->mRow++;
    }
    *position = rowEnd;
}

void TileMapView::WriteBlockAt(TileRectWriter *writer, s32 column, s32 row, TileEntryBlock *blocks) {
    s32 entryPosition;
    s32 i;
    s32 lastColumnRowIndex;
    s32 rowIndex;
    s32 reverseRowIndex;
    s32 targetRow;
    s32 columnCountOffset;
    s32 reverseRowStep;
    s32 lastColumnRowStep;

    if (*writer->mEntries == RECT_WRITER_BLOCK_LAST_ROW_FIRST_COLUMN) {
        s32 j;
        s32 cycleRowIndex;
        for (i = 0; i < blocks->mRowCount; i++) {
            targetRow = row - i;
            if (targetRow < 0) {
                break;
            }
            writer->mRow = writer->mTop + targetRow;
            entryPosition = blocks->mRowOffsets[blocks->mRowCount - i - 1];
            for (j = 0; j < blocks->mColumnCount; j++) {
                if (column + j >= writer->mWidth) {
                    break;
                }
                writer->mColumn = j + (writer->mLeft + column);
                ReadTileEntry(writer, entryPosition + 1);
                GetOrCreateTilePage(writer);
                if (writer->mPageIndex != RECT_WRITER_NO_PAGE) {
                    StoreDecodedTile(writer);
                }
                entryPosition += 3;
            }
        }
        if (column + blocks->mColumnCount < writer->mWidth && blocks[2].mRowOffsets != NULL) {
            cycleRowIndex = blocks[2].mRowCount - 1;
            for (i = 0; i < blocks->mRowCount; i++) {
                targetRow = row - i;
                if (targetRow < 0) {
                    break;
                }
                writer->mColumn = blocks->mColumnCount + (writer->mLeft + column);
                writer->mRow = writer->mTop + targetRow;
                entryPosition = blocks[2].mRowOffsets[cycleRowIndex];
                WriteEntryRow(writer, &entryPosition, writer->mWidth - column - blocks->mColumnCount);
                if (cycleRowIndex == 0) {
                    cycleRowIndex = blocks[2].mRowCount - 1;
                } else {
                    cycleRowIndex--;
                }
            }
        }
        if (column <= 0) {
            return;
        }
        if (blocks[1].mRowOffsets == NULL) {
            return;
        }
        cycleRowIndex = blocks[1].mRowCount - 1;
        for (i = 0; i < blocks->mRowCount; i++) {
            targetRow = row - i;
            if (targetRow < 0) {
                return;
            }
            writer->mColumn = writer->mLeft;
            writer->mRow = writer->mTop + targetRow;
            entryPosition = blocks[1].mRowOffsets[cycleRowIndex];
            if (column > writer->mWidth) {
                WriteEntryRow(writer, &entryPosition, writer->mWidth);
            } else {
                WriteEntryRow(writer, &entryPosition, column);
            }
            if (cycleRowIndex == 0) {
                cycleRowIndex = blocks[1].mRowCount - 1;
            } else {
                cycleRowIndex--;
            }
        }
    } else if (*writer->mEntries == RECT_WRITER_BLOCK_LAST_ROW_LAST_COLUMN) {
        s32 j;
        s32 cycleRowIndex;
        for (reverseRowIndex = 0; reverseRowIndex < blocks->mRowCount; reverseRowIndex++) {
            targetRow = row - reverseRowIndex;
            if (targetRow < 0) {
                break;
            }
            writer->mColumn = writer->mLeft + column + blocks->mColumnCount - 1;
            writer->mRow = writer->mTop + targetRow;
            entryPosition =
                blocks->mRowOffsets[blocks->mRowCount - reverseRowIndex - 1] + (1 - blocks->mColumnCount) * -3;
            for (j = blocks->mColumnCount - 1; j >= 0; j--) {
                if (column + j < 0) {
                    break;
                }
                ReadTileEntry(writer, entryPosition + 1);
                GetOrCreateTilePage(writer);
                if (writer->mPageIndex != RECT_WRITER_NO_PAGE) {
                    StoreDecodedTile(writer);
                }
                writer->mColumn--;
                entryPosition -= 3;
            }
        }
        if (column > 0 && blocks[2].mRowOffsets != NULL) {
            cycleRowIndex = blocks[2].mRowCount - 1;
            for (reverseRowStep = 0; reverseRowStep < blocks->mRowCount; reverseRowStep++) {
                targetRow = row - reverseRowStep;
                if (targetRow < 0) {
                    break;
                }
                writer->mColumn = writer->mLeft;
                writer->mRow = writer->mTop + targetRow;
                entryPosition = blocks[2].mRowOffsets[cycleRowIndex];
                if (column > writer->mWidth) {
                    WriteEntryRow(writer, &entryPosition, -writer->mWidth);
                } else {
                    WriteEntryRow(writer, &entryPosition, -column);
                }
                if (cycleRowIndex == 0) {
                    cycleRowIndex = blocks[2].mRowCount - 1;
                } else {
                    cycleRowIndex--;
                }
            }
        }
        if (column + blocks->mColumnCount >= writer->mWidth) {
            return;
        }
        if (blocks[1].mRowOffsets == NULL) {
            return;
        }
        cycleRowIndex = blocks[1].mRowCount - 1;
        for (reverseRowIndex = 0; reverseRowIndex < blocks->mRowCount; reverseRowIndex++) {
            targetRow = row - reverseRowIndex;
            if (targetRow < 0) {
                return;
            }
            entryPosition = blocks[1].mRowOffsets[cycleRowIndex];
            writer->mRow = writer->mTop + targetRow;
            if (column + blocks->mColumnCount < 0) {
                writer->mColumn = writer->mLeft;
                WriteEntryRow(writer, &entryPosition, writer->mWidth);
            } else {
                writer->mColumn = writer->mLeft + column + blocks->mColumnCount;
                WriteEntryRow(writer, &entryPosition, writer->mWidth - column - blocks->mColumnCount);
            }
            if (cycleRowIndex == 0) {
                cycleRowIndex = blocks[1].mRowCount - 1;
            } else {
                cycleRowIndex--;
            }
        }
    } else if (*writer->mEntries == RECT_WRITER_BLOCK_FIRST_ROW_FIRST_COLUMN) {
        s32 j;
        s32 cycleRowIndex;
        for (rowIndex = 0; rowIndex < blocks->mRowCount; rowIndex++) {
            targetRow = row + rowIndex;
            if (targetRow >= writer->mHeight) {
                break;
            }
            writer->mColumn = writer->mLeft + column;
            writer->mRow = writer->mTop + targetRow;
            entryPosition = blocks->mRowOffsets[rowIndex];
            for (j = 0; j < blocks->mColumnCount; j++) {
                if (column + j >= writer->mWidth) {
                    break;
                }
                ReadTileEntry(writer, entryPosition + 1);
                GetOrCreateTilePage(writer);
                if (writer->mPageIndex != RECT_WRITER_NO_PAGE) {
                    StoreDecodedTile(writer);
                }
                writer->mColumn++;
                entryPosition += 3;
            }
        }
        if (column + blocks->mColumnCount < writer->mWidth && blocks[2].mRowOffsets != NULL) {
            cycleRowIndex = 0;
            for (rowIndex = 0; rowIndex < blocks->mRowCount; rowIndex++) {
                targetRow = row + rowIndex;
                if (targetRow >= writer->mHeight) {
                    break;
                }
                writer->mColumn = writer->mLeft + column + blocks->mColumnCount;
                writer->mRow = writer->mTop + targetRow;
                entryPosition = blocks[2].mRowOffsets[cycleRowIndex];
                WriteEntryRow(writer, &entryPosition, writer->mWidth - column - blocks->mColumnCount);
                cycleRowIndex++;
                if (cycleRowIndex == blocks[2].mRowCount) {
                    cycleRowIndex = 0;
                }
            }
        }
        if (column <= 0) {
            return;
        }
        if (blocks[1].mRowOffsets == NULL) {
            return;
        }
        cycleRowIndex = 0;
        for (rowIndex = 0; rowIndex < blocks->mRowCount; rowIndex++) {
            targetRow = row + rowIndex;
            if (targetRow >= writer->mHeight) {
                return;
            }
            writer->mColumn = writer->mLeft;
            writer->mRow = writer->mTop + targetRow;
            entryPosition = blocks[1].mRowOffsets[cycleRowIndex];
            if (column > writer->mWidth) {
                WriteEntryRow(writer, &entryPosition, writer->mWidth);
            } else {
                WriteEntryRow(writer, &entryPosition, column);
            }
            cycleRowIndex++;
            if (cycleRowIndex == blocks[1].mRowCount) {
                cycleRowIndex = 0;
            }
        }
    } else if (*writer->mEntries == RECT_WRITER_BLOCK_FIRST_ROW_LAST_COLUMN) {
        s32 j;
        s32 cycleRowIndex;
        for (lastColumnRowIndex = 0; lastColumnRowIndex < blocks->mRowCount; lastColumnRowIndex++) {
            targetRow = row + lastColumnRowIndex;
            if (targetRow >= writer->mHeight) {
                break;
            }
            writer->mColumn = writer->mLeft + column + blocks->mColumnCount - 1;
            writer->mRow = writer->mTop + targetRow;
            columnCountOffset = (1 - blocks->mColumnCount) * -3;
            entryPosition = blocks->mRowOffsets[lastColumnRowIndex] + columnCountOffset;
            for (j = blocks->mColumnCount - 1; j >= 0; j--) {
                if (column + j < 0) {
                    break;
                }
                ReadTileEntry(writer, entryPosition + 1);
                GetOrCreateTilePage(writer);
                if (writer->mPageIndex != RECT_WRITER_NO_PAGE) {
                    StoreDecodedTile(writer);
                }
                writer->mColumn--;
                entryPosition -= 3;
            }
        }
        if (column > 0 && blocks[2].mRowOffsets != NULL) {
            cycleRowIndex = 0;
            for (lastColumnRowStep = 0; lastColumnRowStep < blocks->mRowCount; lastColumnRowStep++) {
                targetRow = row + lastColumnRowStep;
                if (targetRow >= writer->mHeight) {
                    break;
                }
                writer->mColumn = writer->mLeft;
                writer->mRow = writer->mTop + targetRow;
                entryPosition = blocks[2].mRowOffsets[cycleRowIndex];
                if (column > writer->mWidth) {
                    WriteEntryRow(writer, &entryPosition, -writer->mWidth);
                } else {
                    WriteEntryRow(writer, &entryPosition, -column);
                }
                cycleRowIndex++;
                if (cycleRowIndex == blocks[2].mRowCount) {
                    cycleRowIndex = 0;
                }
            }
        }
        if (column + blocks->mColumnCount >= writer->mWidth) {
            return;
        }
        if (blocks[1].mRowOffsets == NULL) {
            return;
        }
        cycleRowIndex = 0;
        for (lastColumnRowIndex = 0; lastColumnRowIndex < blocks->mRowCount; lastColumnRowIndex++) {
            targetRow = row + lastColumnRowIndex;
            if (targetRow >= writer->mHeight) {
                return;
            }
            entryPosition = blocks[1].mRowOffsets[cycleRowIndex];
            writer->mRow = writer->mTop + targetRow;
            if (column + blocks->mColumnCount < 0) {
                writer->mColumn = writer->mLeft;
                WriteEntryRow(writer, &entryPosition, writer->mWidth);
            } else {
                writer->mColumn = writer->mLeft + column + blocks->mColumnCount;
                WriteEntryRow(writer, &entryPosition, writer->mWidth - column - blocks->mColumnCount);
            }
            cycleRowIndex++;
            if (cycleRowIndex == blocks[1].mRowCount) {
                cycleRowIndex = 0;
            }
        }
    }
}

void TileMapView::WriteRectFromBlocks(TileRectWriter *writer) {
    TileEntryBlock blocks[3];
    s32 i;
    s32 j;
    s32 columnCount;
    s32 k;
    s32 entryByte;
    s32 offset = 0;
    s32 row;
    u32 firstEntryByte;
    s32 ascendingColumn;
    s32 column;
    blocks[2].mRowOffsets = NULL;
    blocks[1].mRowOffsets = NULL;
    blocks[0].mRowOffsets = NULL;
    for (i = 0; i < 3; i++) {
        blocks[i].mRowCount = 0;
        blocks[i].mColumnCount = blocks[i].mRowCount;
    }

    k = 0;
    j = 0;
    columnCount = 0;
    offset = 0;
    while (writer->mEntries[offset] != RECT_WRITER_ENTRY_END) {
        entryByte = writer->mEntries[offset];
        if (entryByte == RECT_WRITER_ENTRY_ROW_END) {
            blocks[k].mColumnCount = columnCount;
            blocks[k].mRowCount += 1;
            columnCount = 0;
            offset++;
        } else if ((entryByte & RECT_WRITER_HEADER_FLAG) != 0) {
            if (entryByte == 0x84) {
                k = 1;
            } else if (entryByte == 0x85) {
                k = 2;
            } else {
                k = 0;
            }
            blocks[k].mRowCount = 0;
            blocks[k].mColumnCount = blocks[k].mRowCount;
            columnCount = 0;
            offset++;
        } else {
            columnCount++;
            offset += 3;
        }
    }

    for (i = 0, offset = 0; i < 3; i++, offset += 0x100) {
        if (blocks[i].mRowCount > 0) {
            blocks[i].mRowOffsets = writer->mRowOffsetBuffers[0] + (s64) offset;
        }
    }

    k = 0;
    j = 0;
    columnCount = 0;
    offset = 0;
    while (writer->mEntries[offset] != RECT_WRITER_ENTRY_END) {
        entryByte = writer->mEntries[offset];
        if (entryByte == RECT_WRITER_ENTRY_ROW_END) {
            j++;
            offset++;
            if (j < blocks[k].mRowCount) {
                blocks[k].mRowOffsets[j] = offset;
            }
        } else if ((entryByte & RECT_WRITER_HEADER_FLAG) != 0) {
            if (entryByte == 0x84) {
                k = 1;
            } else if (entryByte == 0x85) {
                k = 2;
            } else {
                k = 0;
            }
            offset++;
            j = 0;
            *blocks[k].mRowOffsets = offset;
        } else {
            offset += 3;
        }
    }

    firstEntryByte = writer->mEntries[0];
    if (writer->mEntries[0] == RECT_WRITER_BLOCK_LAST_ROW_FIRST_COLUMN) {
        ascendingColumn = 0;
        row = writer->mHeight - 1;
        while (row >= 0) {
            WriteBlockAt(writer, ascendingColumn, row, blocks);
            ascendingColumn += blocks[0].mColumnCount;
            row -= blocks[0].mRowCount;
        }

    } else if (writer->mEntries[0] == RECT_WRITER_BLOCK_LAST_ROW_LAST_COLUMN) {
        column = writer->mWidth - blocks[0].mColumnCount;
        row = writer->mHeight - 1;
        while (row >= 0) {
            WriteBlockAt(writer, column, row, blocks);
            column -= blocks[0].mColumnCount;
            row -= blocks[0].mRowCount;
        }

    } else if (firstEntryByte == RECT_WRITER_BLOCK_FIRST_ROW_FIRST_COLUMN) {
        row = 0;
        column = 0;
        while (row < writer->mHeight) {
            WriteBlockAt(writer, column, row, blocks);
            column += blocks[0].mColumnCount;
            row += blocks[0].mRowCount;
        }

    } else if (writer->mEntries[0] == RECT_WRITER_BLOCK_FIRST_ROW_LAST_COLUMN) {
        column = writer->mWidth - blocks[0].mColumnCount;
        row = 0;
        while (row < writer->mHeight) {
            WriteBlockAt(writer, column, row, blocks);
            column -= blocks[0].mColumnCount;
            row += blocks[0].mRowCount;
        }
    }
}

void TileMapView::WriteRectFromRowEntries(TileRectWriter *writer) {
    s32 i;
    s32 entryPosition;
    s32 j;
    s32 repeatEnd;
    s32 entriesEnd;
    u8 *entryCursor;
    u8 *entryPointer;
    s32 trailingRowCount;
    s32 trailingRowStart;
    entryCursor = writer->mEntries;
    j = 0;
    for (;;) {
        if ((entryCursor[(u32) j] & 2) == 2) {
            break;
        }
        entryPointer = entryCursor + j;
        if (*entryPointer == RECT_WRITER_ENTRY_END) {
            break;
        }
        for (;;) {
            if (*entryPointer == RECT_WRITER_ENTRY_ROW_END) {
                break;
            }
            entryPointer += 3;
            j += 3;
        }
        j++;
    }
    entryPointer = entryCursor + j;
    if (*entryPointer != RECT_WRITER_ENTRY_END) {
        repeatEnd = j;
        for (;;) {
            if (*entryPointer == RECT_WRITER_ENTRY_ROW_END) {
                break;
            }
            entryPointer += 3;
            repeatEnd += 3;
        }
        repeatEnd++;
        for (;;) {
            if ((entryCursor[(u32) repeatEnd] & 2) != 2) {
                break;
            }
            entryPointer = entryCursor + repeatEnd;
            if (*entryPointer == RECT_WRITER_ENTRY_END) {
                break;
            }
            for (;;) {
                if (*entryPointer == RECT_WRITER_ENTRY_ROW_END) {
                    break;
                }
                entryPointer += 3;
                repeatEnd += 3;
            }
            repeatEnd++;
        }
        entriesEnd = repeatEnd;
        entryCursor += repeatEnd;
        trailingRowCount = 0;
        for (;;) {
            if (*entryCursor == RECT_WRITER_ENTRY_ROW_END) {
                trailingRowCount++;
            }
            if (*entryCursor == RECT_WRITER_ENTRY_END) {
                break;
            }
            entryCursor++;
            entriesEnd++;
        }
        trailingRowStart = writer->mHeight - trailingRowCount;
        writer->mColumn = writer->mLeft;
        writer->mRow = writer->mTop;
        i = 0;
        entryPosition = 0;
        for (; i < writer->mHeight; i++) {
            if (entryPosition >= j) {
                break;
            }
            WriteEntryRow(writer, &entryPosition, writer->mWidth);
            entryPosition++;
        }
        entryPosition = j;
        for (; i < writer->mHeight; i++) {
            if (i >= trailingRowStart) {
                break;
            }
            WriteEntryRow(writer, &entryPosition, writer->mWidth);
            entryPosition++;
            if (entryPosition >= repeatEnd) {
                entryPosition = j;
            }
        }
        entryPosition = repeatEnd;
        for (; i < writer->mHeight; i++) {
            if (entryPosition >= entriesEnd) {
                break;
            }
            WriteEntryRow(writer, &entryPosition, writer->mWidth);
            entryPosition++;
        }
        return;
    }
    writer->mColumn = writer->mLeft;
    writer->mRow = writer->mTop;
    i = 0;
    entryPosition = 0;
    for (; i < writer->mHeight; i++) {
        WriteEntryRow(writer, &entryPosition, writer->mWidth);
        entryPosition++;
        if (entryPosition >= j) {
            entryPosition = 0;
        }
    }
}

void TileMapView::LoadTileMapFiles(u32 fileIndex) {
    TileRectWriter writer;
    u16 *rectRecords;
    u16 *baseOffsets;
    u16 *extraOffsets;
    u16 *noharaOffsets;
    u8 *baseEntries;
    u8 *extraEntries;
    u8 *noharaEntries;
    u16 i;
    u16 entriesId;
    u32 offsetIndex;
    u16 secondWord;
    s32 isLinkSession;

    rectRecords = (u16 *) AllocFromHeapEx(gMainHeap, 0x4000, -4);
    baseOffsets = (u16 *) AllocFromHeapEx(gMainHeap, 0x400, -4);
    baseEntries = (u8 *) AllocFromHeapEx(gMainHeap, 0x800, -4);
    extraOffsets = (u16 *) AllocFromHeapEx(gMainHeap, 0x800, -4);
    extraEntries = (u8 *) AllocFromHeapEx(gMainHeap, 0x2000, -4);
    isLinkSession = gLinkSessionKind != 0;
    if (isLinkSession == 0) {
        noharaOffsets = (u16 *) AllocFromHeapEx(gMainHeap, 0x800, -4);
        noharaEntries = (u8 *) AllocFromHeapEx(gMainHeap, 0x2000, -4);
    }
    TryLoadIndexedFile(fileIndex, rectRecords);
    ReadFileToBuffer(0xc0010258, baseOffsets);
    ReadFileToBuffer(0xc0000257, baseEntries);
    if (gFileAndHandlerTableIndex != 0xffff &&
        gEntryOffsetsFileIds[gFileAndHandlerTableIndex] != FILE_TABLE_ENTRY_END_FILE_ID) {
        ReadFileToBuffer(gEntryOffsetsFileIds[gFileAndHandlerTableIndex], extraOffsets);
        ReadFileToBuffer(gEntryDataFileIds[gFileAndHandlerTableIndex], extraEntries);
    }
    isLinkSession = gLinkSessionKind != 0;
    if (isLinkSession == 0) {
        ReadFileToBuffer(FILE_BG_UNT_I_S_NOHARA_HD_BIN, noharaOffsets);
        ReadFileToBuffer(FILE_BG_UNT_I_S_NOHARA_BIN, noharaEntries);
    }
    writer.mFlagTableIndex = gFlagTableIndex;
    i = 0;
    while (rectRecords[i] != 0xffff) {
        writer.mEntriesId = rectRecords[i];
        writer.mLeft = rectRecords[i + 1];
        writer.mTop = rectRecords[i + 2];
        entriesId = writer.mEntriesId;
        offsetIndex = ((u32) entriesId << 17) >> 16;
        writer.mWidth = rectRecords[i + 3];
        writer.mHeight = rectRecords[i + 4];
        if (entriesId != 0x1fff) {
            if (entriesId < 0x1000) {
                writer.mEntriesOffset = baseOffsets[offsetIndex];
                secondWord = baseOffsets[(u16) (offsetIndex + 1)];
                writer.mEntries = baseEntries + writer.mEntriesOffset;
            } else if (entriesId >= 0x2000) {
                writer.mEntriesOffset = noharaOffsets[(u16) (offsetIndex & 0x1fff)];
                secondWord = noharaOffsets[(u16) ((u16) (offsetIndex & 0x1fff) + 1)];
                writer.mEntries = noharaEntries + writer.mEntriesOffset;
            } else {
                writer.mEntriesOffset = extraOffsets[(u16) (offsetIndex & 0x1fff)];
                secondWord = extraOffsets[(u16) ((u16) (offsetIndex & 0x1fff) + 1)];
                writer.mEntries = extraEntries + writer.mEntriesOffset;
            }
            writer.mUnk_c04 = secondWord;
            writer.mUnk_c05 = secondWord >> 8;
            if ((*writer.mEntries & RECT_WRITER_HEADER_FLAG) != 0) {
                WriteRectFromBlocks(&writer);
            } else {
                WriteRectFromRowEntries(&writer);
            }
        }
        i = i + 5;
    }
    isLinkSession = gLinkSessionKind != 0;
    if (isLinkSession == 0) {
        FreeToHeapWrapper(gMainHeap, noharaEntries);
        FreeToHeapWrapper(gMainHeap, noharaOffsets);
    }
    FreeToHeapWrapper(gMainHeap, extraEntries);
    FreeToHeapWrapper(gMainHeap, extraOffsets);
    FreeToHeapWrapper(gMainHeap, baseEntries);
    FreeToHeapWrapper(gMainHeap, baseOffsets);
    FreeToHeapWrapper(gMainHeap, rectRecords);
}

void TileMapView::CopyTileRegion(u16 destX, u16 destY, u16 sourceX, u16 sourceY) {
    u16 i;
    u16 j;
    u16 *destCell;
    u16 *sourceCell;
    u32 k;
    u32 unusedValue;

    if (mFilledRight < destX) {
        mFilledRight = destX;
    }
    for (i = 0; i < 0x200; i += 16) {
        for (j = 0; j < 0xc0; j += 16) {
            destCell = GetTilePageCell(this, destX + i, destY + j);
            sourceCell = GetTilePageCell(this, sourceX + i, sourceY + j);
            *destCell = *sourceCell;
        }
    }
}

void TileMapView::InitAttributePageIndices() {
    u16 i;
    u8 pageIndex;

    for (i = 0; i < 0x200; i++) {
        pageIndex = mAttributePageIndices[i];
        if (pageIndex != 0) {
            if (pageIndex >= 0xf1 && pageIndex <= 0xf4) {
                if (pageIndex == 0xf1) {
                    mAttributePageIndices[i] = 2;
                }
                if (pageIndex == 0xf2) {
                    mAttributePageIndices[i] = 3;
                }
                if (pageIndex == 0xf3) {
                    mAttributePageIndices[i] = 4;
                }
                if (pageIndex == 0xf4) {
                    mAttributePageIndices[i] = 5;
                }
            } else {
                mAttributePageIndices[i] = 0;
            }
        } else {
            mAttributePageIndices[i] = 1;
        }
    }
    mNextAttributePageIndex = 6;
}

u32 TileMapView::GetOrCreateAttributePage(u16 xPosition, u16 yPosition) {
    u32 pageIndex = 1;
    u16 nextPageIndex;
    u8 newPageIndex;
    u32 pageTableIndex;
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP)) {
        xPosition &= mWrapMask;
    }
    pageTableIndex = (xPosition >> 8) + (yPosition >> 8 << 5);
    if (xPosition < 0x2000 && yPosition < 0x1000) {
        pageIndex = mAttributePageIndices[(s64) pageTableIndex];
        if (pageIndex != 1 && pageIndex < 6) {
            nextPageIndex = mNextAttributePageIndex;
            newPageIndex = nextPageIndex;
            pageIndex = newPageIndex;
            mAttributePageIndices[pageTableIndex] = newPageIndex;
            if (gAttributePages[newPageIndex] == NULL) {
                gAttributePages[newPageIndex] = (u16 *) AllocBufferFromCurrentHeap(0x200);
            }
            MIi_CpuClear16(0, gAttributePages[newPageIndex], 0x200);
            mNextAttributePageIndex = nextPageIndex + 1;
        }
    }
    return pageIndex;
}

void TileMapView::StoreAttributeColumn(u16 attribute, u16 top, u16 yPosition, u16 xPosition) {
    u16 *page;
    u32 pageIndex;
    s32 columnInPage;

    if (yPosition < top) {
        return;
    }
    columnInPage = (xPosition >> 4) & 15;
    do {
        pageIndex = GetOrCreateAttributePage(xPosition, yPosition);
        if (pageIndex >= 6) {
            page = gAttributePages[pageIndex];
            u16 cellIndex = columnInPage + (yPosition & 0xf0);
            page[cellIndex] &= 0xff80;
            page[cellIndex] |= attribute;
        }
        yPosition -= 16;
    } while (yPosition >= top);
}

// ORs a flag word into the top row cells of the rect; with flag 0x100 a second word goes into the rows above it.
void TileMapView::ApplyAttributeRectTopEdge(AttributeRect *rect) {
    s16 y;
    s16 x;
    u16 *page;
    u32 pageIndex;
    u16 edgeFlags;
    u16 aboveFlags;
    s32 rectFlags;
    s16 columnShift;
    u32 columnInPage;
    u32 i;
    y = rect->mTop;
    x = rect->mLeft;
    edgeFlags = (y & 15) + 0x8000;
    if ((edgeFlags & 15) == 0) {
        edgeFlags = 0x8010;
    }
    rectFlags = rect->mFlags;
    if (rectFlags & 8) {
        edgeFlags |= TILE_ATTRIBUTE_FLAG_BOUND_GATED;
    }
    for (; x < rect->mRight; x += 16) {
        pageIndex = GetOrCreateAttributePage(x, y);
        if (pageIndex >= 6) {
            page = gAttributePages[pageIndex];
            columnShift = (s16) 4;
            columnInPage = x >> columnShift & 15;
            i = columnInPage + (y & 0xf0);
            page[i] |= edgeFlags;
        }
    }

    if (rect->mFlags & ATTRIBUTE_RECT_FLAG_ROWS_ABOVE) {
        aboveFlags = (edgeFlags & 0xff80) + 16;
        y -= 16;
        if (y < rect->mContainingTop) {
            return;
        }
        do {
            for (x = rect->mLeft; x < rect->mRight; x += 16) {
                pageIndex = GetOrCreateAttributePage(x, y);
                if (pageIndex >= 6) {
                    page = gAttributePages[pageIndex];
                    i = page[(x >> 4 & 15) + (y & 0xf0)];
                    page[(x >> 4 & 15) + (y & 0xf0)] = i | aboveFlags;
                }
            }

            y -= 16;
        } while (y >= rect->mContainingTop);
    }
}

// ORs a flag word into the bottom row cells of the rect; with flag 0x200 a second word goes into the rows below it.
void TileMapView::ApplyAttributeRectBottomEdge(AttributeRect *rect) {
    s16 y;
    s16 z;
    u16 edgeFlags;
    u16 edgeCellValue = 0;
    u16 *page;
    u32 pageIndex;
    u32 belowPageIndex;
    u32 unusedValue;
    y = rect->mBottom;
    edgeFlags = (y & 15) + 0x4010;
    if (rect->mFlags & ATTRIBUTE_RECT_FLAG_BOUND_GATED) {
        edgeFlags |= TILE_ATTRIBUTE_FLAG_BOUND_GATED;
    }
    for (z = rect->mLeft; z < rect->mRight; z += 16) {
        pageIndex = GetOrCreateAttributePage(z, y);
        if (pageIndex >= 6) {
            page = gAttributePages[pageIndex];
            edgeCellValue = *((volatile u16 *) (&page[(z >> 4 & 15) + (y & 0xf0)]));
            page[(z >> 4 & 15) + (y & 0xf0)] = edgeCellValue | edgeFlags;
        }
    }

    if (rect->mFlags & ATTRIBUTE_RECT_FLAG_ROWS_BELOW) {
        edgeCellValue = (edgeFlags & 0xff80) + 16;
        y += 16;
        if (y >= rect->mContainingBottom) {
            return;
        }
        do {
            for (z = rect->mLeft; z < rect->mRight; z = (s16) (z + 16)) {
                belowPageIndex = GetOrCreateAttributePage(z, y);
                if (belowPageIndex >= 6) {
                    page = gAttributePages[belowPageIndex];
                    page[(z >> 4 & 15) + (y & 0xf0)] |= edgeCellValue;
                    if (edgeCellValue & 0x80) {
                        edgeCellValue &= ~0x80;
                    }
                }
            }

            y += 16;
        } while (y < rect->mContainingBottom);
    }
}

void TileMapView::ApplyAttributeRect(AttributeRect *rect) {
    u16 cellFlags;
    u16 x;
    u16 y;
    u16 columnInPage;
    u32 pageIndex;
    u16 *page;

    if (rect->mFlags & ATTRIBUTE_RECT_FLAG_TOP_EDGE) {
        ApplyAttributeRectTopEdge(rect);
    }
    if (rect->mFlags & ATTRIBUTE_RECT_FLAG_BOTTOM_EDGE) {
        ApplyAttributeRectBottomEdge(rect);
    }
    cellFlags = TILE_ATTRIBUTE_FLAG_VERTICAL_SCROLL;
    x = rect->mLeft;
    if (rect->mFlags & ATTRIBUTE_RECT_FLAG_BOUND_GATED) {
        cellFlags |= TILE_ATTRIBUTE_FLAG_BOUND_GATED;
    }
    for (; x < (u16) rect->mRight; x += 16) {
        y = rect->mFillTop;
        if (y < (u16) rect->mFillBottom) {
            columnInPage = (x >> 4) & 15;
            do {
                pageIndex = GetOrCreateAttributePage(x, y);
                if (pageIndex >= 6) {
                    page = gAttributePages[pageIndex];
                    page[(u16) (columnInPage + (u16) (y & 0xf0))] |= cellFlags;
                }
                y += 16;
            } while (y < (u16) rect->mFillBottom);
        }
    }
    if (rect->mFlags & ATTRIBUTE_RECT_FLAG_LEFT_COLUMN) {
        rect->mLeft -= 1;
        StoreAttributeColumn((rect->mLeft & 15) + 0x2030, rect->mTop, rect->mBottom, rect->mLeft);
    }
    if (rect->mFlags & ATTRIBUTE_RECT_FLAG_RIGHT_COLUMN) {
        StoreAttributeColumn((rect->mRight & 15) + 0x1020, rect->mTop, rect->mBottom, rect->mRight);
    }
}

u32 TileMapView::GetAttributePageIndex(u16 xPosition, u16 yPosition) {
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP)) {
        xPosition &= mWrapMask;
    }
    return mAttributePageIndices[(xPosition >> 8) + ((yPosition >> 8) << 5)];
}

void TileMapView::SuspendOrResumeMinVerticalTarget(u32 slot) {
    if (gIsAlternateFollowActive[slot] != 0) {
        if (mVerticalFollows[slot].mMinVerticalTarget != 0) {
            mVerticalFollows[slot].mSuspendedMinVerticalTarget = mVerticalFollows[slot].mMinVerticalTarget;
            mVerticalFollows[slot].mMinVerticalTarget = 0;
        }
    } else if (mVerticalFollows[slot].mSuspendedMinVerticalTarget != 0) {
        if (mVerticalFollows[slot].mSuspendedMinVerticalTarget <= gVerticalScrolls[slot].mMainScroll) {
            mVerticalFollows[slot].mMinVerticalTarget = mVerticalFollows[slot].mSuspendedMinVerticalTarget;
            mVerticalFollows[slot].mSuspendedMinVerticalTarget = 0;
        }
    }
}

s32 TileMapView::ComputeValueTowardTarget(s32 current, s32 target, s32 perCall) {
    if (target != current) {
        if (target > current) {
            current += perCall;
            if (target < current) {
                return target;
            }
        } else {
            current -= perCall;
            if (target > current) {
                return target;
            }
        }
    }
    return current;
}

void TileMapView::RefreshPointAttribute(TilePointRecord *pointRecord) {
    u32 pageIndex;

    if (pointRecord->mPointX < pointRecord->mLeft || pointRecord->mPointX >= pointRecord->mRight ||
        pointRecord->mPointY < pointRecord->mTop || pointRecord->mPointY >= pointRecord->mBottom) {
        pointRecord->mAttributeValue = 0;
        pointRecord->mAttributePageIndex = 1;
        return;
    }
    pageIndex = GetAttributePageIndex(pointRecord->mPointX, pointRecord->mPointY);
    pointRecord->mAttributePageIndex = pageIndex;
    pointRecord->mAttributeValue =
        gAttributePages[pageIndex][(u16) (((pointRecord->mPointX >> 4) & 15) + (pointRecord->mPointY & 0xf0))];
}

// Steps the top scroll bound toward its target; loops until reached if the last argument (+1 on one path) is set.
void TileMapView::ApproachTopScrollBound(TilePointRecord *pointRecord, s32 perCall, u32 slot, s32 loopUntilReached) {
    s32 target;
    s32 previousSuspendedTarget;
    s32 steppedBound;

    if ((!(pointRecord->mAttributeValue & TILE_ATTRIBUTE_FLAG_VERTICAL_SCROLL) &&
         !(pointRecord->mAttributeValue & TILE_POINT_RECORD_VERTICAL_BOUND_MASK)) ||
        gPathScrollNextPointIndex[slot] > 1) {
        if (mBoundFlags[slot] & TILE_MAP_VIEW_BOUND_FLAG_TOP_SCROLL) {
            mBoundFlags[slot] &= ~TILE_MAP_VIEW_BOUND_FLAG_TOP_SCROLL;
        }
        target = mScrollLimits[slot].mTopLimit;
        if (target == 0) {
            if (pointRecord->mAttributePageIndex == 0) {
                pointRecord->mTestMask = TILE_POINT_RECORD_TEST_TOP_BOUND;
                StepPointWhileProbeZeroThenOne(pointRecord, 0, 0, -16, 1);
                target = pointRecord->mPointY << 12;
            } else if (pointRecord->mAttributePageIndex == 1) {
                target = gSlotTopBounds[slot];
            } else {
                target = -gSlotRectTopBottomNegatedFixed[slot][0];
            }
        }
    } else {
        target = mScrollLimits[slot].mTopLimit;
        if (target == 0) {
            if (pointRecord->mAttributeValue & TILE_ATTRIBUTE_FLAG_BOUND_GATED) {
                pointRecord->mTestMask |= TILE_ATTRIBUTE_FLAG_BOUND_GATED;
                if (gNegativeYBlockedLatch[slot] != 0) {
                    mBoundFlags[slot] |= TILE_MAP_VIEW_BOUND_FLAG_TOP_SCROLL;
                }
            } else {
                if (mBoundFlags[slot] & TILE_MAP_VIEW_BOUND_FLAG_TOP_SCROLL) {
                    mBoundFlags[slot] &= ~TILE_MAP_VIEW_BOUND_FLAG_TOP_SCROLL;
                }
            }
            if (loopUntilReached != 0) {
                while (ProbeTilePointShape(pointRecord) == 1) {
                    pointRecord->mPointY += 1;
                }
                target = pointRecord->mPointY << 12;
            } else if (ProbeTilePointShape(pointRecord) != 0) {
                target = gSlotTopBounds[slot];
            } else {
                StepPointWhileProbeZeroThenOne(pointRecord, 0, 0, -16, 1);
                target = pointRecord->mPointY << 12;
            }
        }
    }
    if (mVerticalFollows[slot].mBottomFollowY >= pointRecord->mPos.mY || gZoom[slot] != 0x1000) {
        previousSuspendedTarget = mVerticalFollows[slot].mSuspendedMinVerticalTarget;
        SuspendOrResumeMinVerticalTarget(slot);
        if (mVerticalFollows[slot].mSuspendedMinVerticalTarget == 0 && previousSuspendedTarget != 0 &&
            gZoom[slot] == 0x1000) {
            loopUntilReached++;
        }
    }
    if (target < mVerticalFollows[slot].mMinVerticalTarget) {
        target = mVerticalFollows[slot].mMinVerticalTarget;
    }
    if (mVerticalFollows[slot].mSuspendedMinVerticalTarget == 0) {
        if (target != mPrevTopTarget[slot]) {
            if (mPrevTopTarget[slot] < target) {
                gSlotTopBounds[slot] = gViewTop[slot];
            }
            mPrevTopTarget[slot] = target;
        }
    }
    steppedBound = ComputeValueTowardTarget(gSlotTopBounds[slot], target, perCall);
    if (loopUntilReached != 0) {
        while (steppedBound != target) {
            steppedBound = ComputeValueTowardTarget(steppedBound, target, perCall);
        }
    }
    gSlotTopBounds[slot] = steppedBound;
}

// Moves the bottom scroll bound toward its target by the step; loops until reached when the last argument is set.
void TileMapView::ApproachBottomScrollBound(TilePointRecord *pointRecord, s32 perCall, u32 slot, s32 loopUntilReached) {
    s32 target;
    s32 steppedBound;

    if (!(pointRecord->mAttributeValue & TILE_ATTRIBUTE_FLAG_VERTICAL_SCROLL) &&
        !(pointRecord->mAttributeValue & TILE_POINT_RECORD_VERTICAL_BOUND_MASK)) {
        if (mBoundFlags[slot] & TILE_MAP_VIEW_BOUND_FLAG_BOTTOM_SCROLL) {
            mBoundFlags[slot] &= ~TILE_MAP_VIEW_BOUND_FLAG_BOTTOM_SCROLL;
        }
        if (pointRecord->mAttributePageIndex == 0) {
            target = mScrollLimits[slot].mBottomLimit;
            if (target == 0) {
                pointRecord->mTestMask = TILE_POINT_RECORD_TEST_BOTTOM_BOUND;
                StepPointWhileProbeZeroThenOne(pointRecord, 0, 0, 16, -1);
                pointRecord->mPointY += 1;
                target = pointRecord->mPointY << 12;
            }
        } else if (pointRecord->mAttributePageIndex == 1) {
            target = mBottomBound[slot];
        } else {
            pointRecord->mTestMask = TILE_POINT_RECORD_TEST_BOTTOM_BOUND;
            StepPointWhileProbeZeroThenOne(pointRecord, 0, 0, 16, -1);
            pointRecord->mPointY += 1;
            target = pointRecord->mPointY << 12;
        }
    } else {
        if (gPathScrollNextPointIndex[slot] > 1) {
            target = -gSlotRectTopBottomNegatedFixed[slot][1];
        } else {
            target = mScrollLimits[slot].mBottomLimit;
            if (target == 0) {
                if (pointRecord->mAttributeValue & TILE_ATTRIBUTE_FLAG_BOUND_GATED) {
                    pointRecord->mTestMask |= TILE_ATTRIBUTE_FLAG_BOUND_GATED;
                    if (gNegativeYBlockedLatch[slot] != 0) {
                        mBoundFlags[slot] |= TILE_MAP_VIEW_BOUND_FLAG_BOTTOM_SCROLL;
                    }
                } else {
                    if (mBoundFlags[slot] & TILE_MAP_VIEW_BOUND_FLAG_BOTTOM_SCROLL) {
                        mBoundFlags[slot] &= ~TILE_MAP_VIEW_BOUND_FLAG_BOTTOM_SCROLL;
                    }
                }
                if (ProbeTilePointShape(pointRecord) != 0) {
                    target = mBottomBound[slot];
                } else {
                    StepPointWhileProbeZeroThenOne(pointRecord, 0, 0, 16, -1);
                    pointRecord->mPointY += 1;
                    target = pointRecord->mPointY << 12;
                }
            }
        }
    }
    if (target != mPrevBottomTarget[slot]) {
        if (mPrevBottomTarget[slot] > target) {
            mBottomBound[slot] = gViewTop[slot] + gViewHeight[slot];
        }
        mPrevBottomTarget[slot] = target;
    }
    steppedBound = ComputeValueTowardTarget(mBottomBound[slot], target, perCall);
    if (loopUntilReached != 0) {
        while (steppedBound != target) {
            steppedBound = ComputeValueTowardTarget(steppedBound, target, perCall);
        }
    }
    mBottomBound[slot] = steppedBound;
}

void TileMapView::UpdateScrollBounds(s32 xPosition, s32 yPosition, u32 slot, s32 loopUntilReached) {
    TilePointRecord pointRecord;
    s32 scrollReach;
    s32 pointValue;
    s32 steppedBound;
    s32 j;
    s32 k;

    if (gDeathStartedForScroll[slot] != 0) {
        return;
    }
    pointRecord.mTop = -gSlotRectTopBottomNegatedFixed[slot][0] >> 12;
    pointRecord.mBottom = -gSlotRectTopBottomNegatedFixed[slot][1] >> 12;
    pointRecord.mLeft = gSlotRectLeftRightFixed[slot][0] >> 12;
    pointRecord.mRight = gSlotRectLeftRightFixed[slot][1] >> 12;
    pointRecord.mPos.mY = yPosition << 12;
    scrollReach = 0x4000;
    s32 verticalVelocity = GetSlotViewVelocity(slot)->y;
    if (verticalVelocity < 0) {
        scrollReach -= verticalVelocity;
    } else {
        scrollReach += verticalVelocity;
    }
    if (scrollReach >= 0x6000) {
        scrollReach = 0x6000;
    }
    pointValue = yPosition - 1;
    pointRecord.mPointX = xPosition;
    pointRecord.mPointY = pointValue & 0xfff0;
    pointRecord.mTestMask = TILE_POINT_RECORD_TEST_TOP_BOUND;
    RefreshPointAttribute(&pointRecord);
    ApproachTopScrollBound(&pointRecord, scrollReach, slot, loopUntilReached);
    pointRecord.mPointY = pointValue | 15;
    pointRecord.mTestMask = TILE_POINT_RECORD_TEST_BOTTOM_BOUND;
    RefreshPointAttribute(&pointRecord);
    ApproachBottomScrollBound(&pointRecord, scrollReach, slot, loopUntilReached);
    pointValue = 0x4000;
    s32 horizontalVelocity = GetSlotViewVelocity(slot)->x;
    if (horizontalVelocity < 0) {
        pointValue -= horizontalVelocity;
    } else {
        pointValue += horizontalVelocity;
    }
    pointRecord.mPointY = yPosition;
    pointRecord.mTestMask = TILE_POINT_RECORD_TEST_LEFT_BOUND;
    pointRecord.mPointX = xPosition & 0xfff0;
    if (gPathScrollNextPointIndex[slot] > 1) {
        scrollReach = gSlotRectLeftRightFixed[slot][0];
    } else {
        scrollReach = mScrollLimits[slot].mLeftLimit;
        if (scrollReach == 0) {
            if (ProbeTilePointShape(&pointRecord) == 1) {
                if (pointRecord.mAttributeValue != 0) {
                    scrollReach = gSlotLeftBounds[slot];
                } else {
                    scrollReach = gSlotRectLeftRightFixed[slot][0];
                }
            } else {
                StepPointWhileProbeZeroThenOne(&pointRecord, -16, 1, 0, 0);
                scrollReach = pointRecord.mPointX << 12;
            }
        }
    }
    if (scrollReach != mPrevLeftTarget[slot]) {
        if (mPrevLeftTarget[slot] < scrollReach) {
            gSlotLeftBounds[slot] = gViewLeft[slot];
        }
        mPrevLeftTarget[slot] = scrollReach;
    }
    steppedBound = ComputeValueTowardTarget(gSlotLeftBounds[slot], scrollReach, pointValue);
    if (loopUntilReached != 0) {
        while (steppedBound != scrollReach) {
            steppedBound = ComputeValueTowardTarget(steppedBound, scrollReach, pointValue);
        }
    }
    gSlotLeftBounds[slot] = steppedBound;
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP) == 0) {
        if (gScrollEdgeKind[slot] != 2) {
            gLeftScrollBounds[slot] = scrollReach;
        }
    }
    pointRecord.mTestMask = TILE_POINT_RECORD_TEST_RIGHT_BOUND;
    pointRecord.mPointX = xPosition | 15;
    if (gPathScrollNextPointIndex[slot] > 1) {
        scrollReach = gSlotRectLeftRightFixed[slot][1];
    } else {
        if (ProbeTilePointShape(&pointRecord) == 1) {
            if (pointRecord.mAttributeValue != 0 || pointRecord.mAttributePageIndex == 1) {
                scrollReach = gSlotRightBounds[slot];
                mPrevRightTarget[slot] = scrollReach;
            } else {
                scrollReach = gSlotRectLeftRightFixed[slot][1];
            }
        } else {
            StepPointWhileProbeZeroThenOne(&pointRecord, 16, -1, 0, 0);
            pointRecord.mPointX += 1;
            scrollReach = pointRecord.mPointX << 12;
        }
        j = mScrollLimits[slot].mRightLimit;
        if (j != 0 && scrollReach > j) {
            scrollReach = j;
        }
    }
    if (scrollReach != mPrevRightTarget[slot]) {
        if (mPrevRightTarget[slot] > scrollReach) {
            gSlotRightBounds[slot] = gViewLeft[slot] + gViewWidth[slot];
        }
        mPrevRightTarget[slot] = scrollReach;
    }
    steppedBound = ComputeValueTowardTarget(gSlotRightBounds[slot], scrollReach, pointValue);
    if (loopUntilReached != 0 || gHorizontalToTargetActive != 0) {
        while (steppedBound != scrollReach) {
            steppedBound = ComputeValueTowardTarget(steppedBound, scrollReach, pointValue);
        }
    }
    gSlotRightBounds[slot] = steppedBound;
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP) == 0) {
        gRightScrollBounds[slot] = scrollReach - 0x1000;
    }
    j = gSlotLeftBounds[slot];
    k = gSlotRightBounds[slot];
    if (k - j == 0x101000) {
        j += 0x1000;
        gSlotLeftBounds[slot] = j;
    }
    BOOL isLinkSession = gLinkSessionKind != 0;
    if (isLinkSession == 0) {
        if (mBg3Layers[slot].mScreenIndex == 0x1d) {
            gSlotLeftBounds[slot] = j + 0x1000;
        }
    }
    if (gZoomState == 0) {
        gZoomFactorMax[slot] = 0x1000;
        if ((u8) (gExecuteBlockedMask & 4) == 0) {
            if (k - gSlotLeftBounds[slot] >= gViewWidth[slot]) {
                if (mBottomBound[slot] - gSlotTopBounds[slot] >= gViewHeight[slot]) {
                    gZoomFactorMax[slot] = 0x1800;
                }
            }
        }
    }
    SlotPlayer *slotPlayer = GetObjectBySlot(slot);
    if (slotPlayer != NULL) {
        if (slotPlayer->mActionsBlocked != 0) {
            gZoomFactorMax[slot] = 0x1800;
        }
    }
    RefreshZoneOffset(xPosition, yPosition, slot);
}

u8 TileMapView::InsertEmptyAttributeRect(AttributeRect *rect, u32 listIndex, u32 containingRectId) {
    AttributeRect *existingRect;
    AttributeRect *destRect;
    s16 fillBottom;
    u8 i;
    u8 j;

    fillBottom = rect->mFillBottom;

    for (i = 0; i < 16; i++) {
        existingRect = &mAttributeRects[containingRectId][listIndex][i];
        if (existingRect->mFillBottom >= fillBottom) {
            break;
        }
    }
    if (i >= 16) {
        i = 0;
    }
    j = 15;
    while (j != i) {
        destRect = &mAttributeRects[containingRectId][listIndex][j];
        j--;
        existingRect = &mAttributeRects[containingRectId][listIndex][j];
        destRect->mLeft = existingRect->mLeft;
        destRect->mRight = existingRect->mRight;
        destRect->mTop = existingRect->mTop;
        destRect->mBottom = existingRect->mBottom;
        destRect->mFillTop = existingRect->mFillTop;
        destRect->mFillBottom = existingRect->mFillBottom;
        destRect->mContainingTop = existingRect->mContainingTop;
        destRect->mContainingBottom = existingRect->mContainingBottom;
        destRect->mContainingLeft = existingRect->mContainingLeft;
        destRect->mContainingRight = existingRect->mContainingRight;
        destRect->mFlags = existingRect->mFlags;
    }
    existingRect->mLeft = 0;
    existingRect->mRight = 0;
    existingRect->mTop = 0;
    existingRect->mBottom = 0;
    existingRect->mFillTop = 0;
    existingRect->mFillBottom = 0;
    existingRect->mFlags = 0;
    return i;
}

void TileMapView::AddAttributeRect(AttributeRect *rect, s32 containingRectId, u32 partKind, u32 listIndex) {
    AttributeRect *storedRect;
    u8 i;

    switch (partKind) {
        case 0:
        case 3:
            i = InsertEmptyAttributeRect(rect, listIndex, containingRectId);
            storedRect = &mAttributeRects[containingRectId][listIndex][i];
            storedRect->mLeft = rect->mLeft;
            storedRect->mRight = rect->mRight;
            storedRect->mTop = rect->mTop;
            storedRect->mBottom = rect->mBottom;
            storedRect->mFillTop = rect->mFillTop;
            storedRect->mFillBottom = rect->mFillBottom;
            storedRect->mContainingTop = rect->mContainingTop;
            storedRect->mContainingBottom = rect->mContainingBottom;
            storedRect->mContainingLeft = rect->mContainingLeft;
            storedRect->mContainingRight = rect->mContainingRight;
            storedRect->mFlags = rect->mFlags;
            storedRect->mFlags |= ATTRIBUTE_RECT_FLAG_BOTH_PARTS;
            break;
        case 1:
            i = 0;
            do {
                storedRect = &mAttributeRects[containingRectId][listIndex][i];
                if (!(storedRect->mFlags & ATTRIBUTE_RECT_FLAG_LEFT_PART) &&
                    storedRect->mFillBottom == rect->mFillBottom) {
                    break;
                }
                i++;
            } while (i < 16);
            if (i >= 16) {
                i = InsertEmptyAttributeRect(rect, listIndex, containingRectId);
            }
            storedRect = &mAttributeRects[containingRectId][listIndex][i];
            storedRect->mLeft = rect->mLeft;
            storedRect->mTop = rect->mTop;
            storedRect->mBottom = rect->mBottom;
            storedRect->mFillTop = rect->mFillTop;
            storedRect->mFillBottom = rect->mFillBottom;
            storedRect->mContainingTop = rect->mContainingTop;
            storedRect->mContainingBottom = rect->mContainingBottom;
            storedRect->mContainingLeft = rect->mContainingLeft;
            storedRect->mContainingRight = rect->mContainingRight;
            storedRect->mFlags |= rect->mFlags;
            storedRect->mFlags |= ATTRIBUTE_RECT_FLAG_LEFT_PART;
            break;
        case 2:
            i = 0;
            do {
                storedRect = &mAttributeRects[containingRectId][listIndex][i];
                if (!(storedRect->mFlags & ATTRIBUTE_RECT_FLAG_RIGHT_PART) &&
                    storedRect->mFillBottom == rect->mFillBottom) {
                    break;
                }
                i++;
            } while (i < 16);
            if (i >= 16) {
                i = InsertEmptyAttributeRect(rect, listIndex, containingRectId);
            }
            storedRect = &mAttributeRects[containingRectId][listIndex][i];
            storedRect->mRight = rect->mRight + 16;
            storedRect->mTop = rect->mTop;
            storedRect->mBottom = rect->mBottom;
            storedRect->mFillTop = rect->mFillTop;
            storedRect->mFillBottom = rect->mFillBottom;
            storedRect->mContainingTop = rect->mContainingTop;
            storedRect->mContainingBottom = rect->mContainingBottom;
            storedRect->mContainingLeft = rect->mContainingLeft;
            storedRect->mContainingRight = rect->mContainingRight;
            storedRect->mFlags |= rect->mFlags;
            storedRect->mFlags |= ATTRIBUTE_RECT_FLAG_RIGHT_PART;
            break;
    }
}

void TileMapView::ClearAttributeRectsAndLimits() {
    u8 i;
    u8 j;
    u8 k;
    u8 edgeIndex;
    AttributeRect *rect;
    for (i = 0; i < 4; i++) {
        for (k = 0; k < 16; k++) {
            for (j = 0; j < 16; j++) {
                rect = &mAttributeRects[k][i][j];
                rect->mLeft = 0;
                rect->mRight = 0;
                rect->mTop = 0;
                rect->mBottom = 0;
                rect->mFillTop = 0;
                rect->mFillBottom = 0;
                rect->mContainingTop = 0;
                rect->mContainingBottom = 0;
                rect->mContainingLeft = 0;
                rect->mContainingRight = 0;
                rect->mFlags = 0;
            }
        }
    }

    for (j = 0; j < 16; j++) {
        for (edgeIndex = 0; edgeIndex < 4; edgeIndex++) {
            mRegionScrollEdges[j].mLeftEdges[edgeIndex][0] = 0x2000000;
            mRegionScrollEdges[j].mLeftEdges[edgeIndex][1] = 0x2000000;
            mRegionScrollEdges[j].mRightEdges[edgeIndex][0] = 0;
            mRegionScrollEdges[j].mRightEdges[edgeIndex][1] = 0;
        }

        mRegionScrollEdges[j].mLeftEdgeCounts[0] = 0;
        mRegionScrollEdges[j].mLeftEdgeCounts[1] = 0;
        mRegionScrollEdges[j].mRightEdgeCounts[0] = 0;
        mRegionScrollEdges[j].mRightEdgeCounts[1] = 0;
    }
}

void TileMapView::ResetBg1LineScroll(s32 slot, u16 screenIndex) {
    u16 i;
    gBg1LineScrollKinds[slot] = 0;
    if (screenIndex == 0xffff) {
        return;
    }
    gBg1LineScrollKinds[slot] = gBg1LineScrollRowListIndices[screenIndex & 0xff];
    if (gBg1LineScrollKinds[slot] == 0) {
        return;
    }
    if (gFirstBg1LineScrollBuffer == NULL) {
        gFirstBg1LineScrollBuffer = (u16 *) AllocBufferFromCurrentHeap(0x180);
    }
    if (gSecondBg1LineScrollBuffer == NULL) {
        gSecondBg1LineScrollBuffer = (u16 *) AllocBufferFromCurrentHeap(0x180);
    }
    mBg1Wave[slot].mFirstLine = 0;
    if (gBg1LineScrollKinds[slot] == 1) {
        mBg1Wave[slot].mAnglePerCall = 0x100;
        mBg1Wave[slot].mAngle = 0;
        mBg1Wave[slot].mAmplitude = 0x2500;
        mBg1Wave[slot].mAnglePerLine = 0x600;
        mBg1Wave[slot].mEndLine = 0x200;
    }
    for (i = 0; i < 4; i++) {
        mBg1LineOffsets[slot][i] = 0;
    }
}

void TileMapView::ResetBg3LineScroll(s32 slot, u16 screenIndex) {
    u16 i;

    gBg3LineScrollKinds[slot] = 0;
    if (screenIndex == 0xffff) {
        return;
    }
    gBg3LineScrollKinds[slot] = gBg3LineScrollRowListIndices[screenIndex & 0xff];
    if (gBg3LineScrollKinds[slot] == 0) {
        return;
    }
    if (gFirstBg3LineScrollBuffer == NULL) {
        gFirstBg3LineScrollBuffer = (s32 *) AllocBufferFromCurrentHeap(0x300);
    }
    if (gSecondBg3LineScrollBuffer == NULL) {
        gSecondBg3LineScrollBuffer = (s32 *) AllocBufferFromCurrentHeap(0x300);
    }
    mBg3Wave[slot].mFirstLine = 0;
    for (i = 0; i < 4; i++) {
        mBg3LineOffsets[slot][i] = 0;
    }
}

void TileMapView::RefreshLineScrollBuffers(s32 slot) {
    s32 bg3Horizontal;
    u16 bg1HorizontalPixels;
    u16 i;
    u16 bg1Angle;
    u16 bg3Angle;
    u16 bg1WaveStartLine;
    u16 bg3WaveStartLine;
    u8 suspendCount;
    u16 *bg1LineCursor;
    s32 *bg3LineCursor;
    LineScrollRow *bg1Row;
    LineScrollRow *bg3Row;
    s32 y;
    s32 bg3LineOffset;
    u16 bg1Line;
    u16 bg3Line;
    u16 bg1RowAdvanced;
    u16 bg3RowAdvanced;

    if (gBg1LineScrollKinds[slot] == 0) {
        if (gBg3LineScrollKinds[slot] == 0) {
            gLineScrollBufferIndex = 0;
            return;
        }
    }
    suspendCount = 0;
    if (gCurrentGroup == 7) {
        if (gCurrentSubgroup == 0 || gCurrentSubgroup == 5) {
            if (gFlagTableIndex == 1) {
                suspendCount++;
            }
        }
    }
    u8 executeBlocked = gExecuteBlockedMask & 4;
    if (executeBlocked != 0) {
        suspendCount++;
    }
    bg1Angle = mBg1Wave[slot].mAngle;
    bg3Angle = mBg3Wave[slot].mAngle;
    if (suspendCount == 0) {
        bg1Angle = bg1Angle + mBg1Wave[slot].mAnglePerCall;
        bg3Angle = bg3Angle + mBg3Wave[slot].mAnglePerCall;
    }
    mBg1Wave[slot].mAngle = bg1Angle;
    mBg3Wave[slot].mAngle = bg3Angle;
    if (gLineScrollBufferIndex == 1) {
        bg1LineCursor = gFirstBg1LineScrollBuffer;
        bg3LineCursor = gFirstBg3LineScrollBuffer;
    } else {
        bg1LineCursor = gSecondBg1LineScrollBuffer;
        bg3LineCursor = gSecondBg3LineScrollBuffer;
    }
    bg1HorizontalPixels = gHorizontalScrolls[slot].mBg1Scroll >> 12;
    bg1Line = gVerticalScrolls[slot].mBg1Scroll >> 12;
    bg3Horizontal = gHorizontalScrolls[slot].mBg3Scroll >> 4;
    bg3Line = gVerticalScrolls[slot].mBg3Scroll >> 12;
    {
        s32 surfaceHeight = gSurfaceHeights[slot];
        s32 x = gVerticalScrolls[slot].mMainScroll;
        if (x >= -surfaceHeight || gBg1LineScrollKinds[slot] == 6) {
            bg1WaveStartLine = mBg1Wave[slot].mFirstLine;
        } else {
            bg1WaveStartLine = -(surfaceHeight + x) >> 12;
        }
        if (x >= -surfaceHeight || gBg3LineScrollKinds[slot] == 6) {
            bg3WaveStartLine = mBg3Wave[slot].mFirstLine;
        } else {
            bg3WaveStartLine = -(surfaceHeight + x) >> 12;
        }
    }
    u16 bg1RowListIndex = gBg1LineScrollKinds[slot];
    if (bg1RowListIndex != 0) {
        bg1Row = gBg1LineScrollRowLists[bg1RowListIndex - 1];
        if (!(bg1Line & 0x8000)) {
            while (bg1Row->mEndLineOffset + mBg1Wave[slot].mFirstLine < bg1Line) {
                bg1Row++;
            }
        }
    }
    if (gBg3LineScrollKinds[slot] != 0) {
        bg3Row = gBg3LineScrollRowLists[gBg3LineScrollKinds[slot] - 1];
        if (!(bg3Line & 0x8000)) {
            while (bg3Row->mEndLineOffset + mBg3Wave[slot].mFirstLine < bg3Line) {
                bg3Row++;
            }
        }
    }
    bg3RowAdvanced = 0;
    bg1RowAdvanced = 0;
    for (i = 0; i < 0xc0; i++, bg1LineCursor++, bg3LineCursor++) {
        if (gBg1LineScrollKinds[slot] != 0) {
            switch (bg1Row->mMode) {
                case LINE_SCROLL_ROW_MODE_SCALED_SCROLL:
                    *bg1LineCursor = MulFixed12Rounded(gHorizontalScrolls[slot].mBg1Scroll, bg1Row->mScrollRate) >> 12;
                    break;
                case LINE_SCROLL_ROW_MODE_WAVE: {
                    u16 y = bg1Line - (u16) (gVerticalScrolls[slot].mBg1Scroll >> 12);
                    if (bg1WaveStartLine <= y && mBg1Wave[slot].mEndLine > y) {
                        *bg1LineCursor =
                            bg1HorizontalPixels +
                            (u16) (MUL_FIXED12_ROUNDED(mBg1Wave[slot].mAmplitude, FX_SinIdx(bg1Angle)) >> 12);
                    } else {
                        *bg1LineCursor = bg1HorizontalPixels;
                    }
                    bg1Angle = bg1Angle + mBg1Wave[slot].mAnglePerLine;
                    break;
                }
                case LINE_SCROLL_ROW_MODE_ACCUMULATED_FIRST:
                case LINE_SCROLL_ROW_MODE_ACCUMULATED_SECOND:
                case LINE_SCROLL_ROW_MODE_ACCUMULATED_THIRD:
                case LINE_SCROLL_ROW_MODE_ACCUMULATED_FOURTH: {
                    s32 z = bg1Row->mMode - LINE_SCROLL_ROW_MODE_ACCUMULATED_FIRST;
                    y = mBg1LineOffsets[slot][z];
                    if (bg1RowAdvanced == 0 && suspendCount == 0) {
                        y += bg1Row->mScrollRate;
                        mBg1LineOffsets[slot][z] = y;
                        bg1RowAdvanced = bg1RowAdvanced + 1;
                    }
                    *bg1LineCursor = (y + gHorizontalScrolls[slot].mBg1Scroll) >> 12;
                    break;
                }
            }
            bg1Line = bg1Line + 1;
            if (!(bg1Line & 0x8000)) {
                if (bg1Row->mEndLineOffset + mBg1Wave[slot].mFirstLine < bg1Line) {
                    bg1RowAdvanced = 0;
                    bg1Row++;
                }
            }
        }
        if (gBg3LineScrollKinds[slot] != 0) {
            switch (bg3Row->mMode) {
                case LINE_SCROLL_ROW_MODE_SCALED_SCROLL:
                    *bg3LineCursor = MulFixed12Rounded(gHorizontalScrolls[slot].mBg3Scroll, bg3Row->mScrollRate) >> 4;
                    break;
                case LINE_SCROLL_ROW_MODE_WAVE: {
                    u16 y = bg3Line - (u16) (gVerticalScrolls[slot].mBg3Scroll >> 12);
                    if (bg3WaveStartLine <= y && mBg3Wave[slot].mEndLine > y) {
                        *bg3LineCursor =
                            bg3Horizontal + (MUL_FIXED12_ROUNDED(mBg3Wave[slot].mAmplitude, FX_SinIdx(bg3Angle)) >> 4);
                    } else {
                        *bg3LineCursor = bg3Horizontal;
                    }
                    bg3Angle = bg3Angle + mBg3Wave[slot].mAnglePerLine;
                    break;
                }
                case LINE_SCROLL_ROW_MODE_ACCUMULATED_FIRST:
                case LINE_SCROLL_ROW_MODE_ACCUMULATED_SECOND:
                case LINE_SCROLL_ROW_MODE_ACCUMULATED_THIRD:
                case LINE_SCROLL_ROW_MODE_ACCUMULATED_FOURTH: {
                    s32 z = bg3Row->mMode - LINE_SCROLL_ROW_MODE_ACCUMULATED_FIRST;
                    bg3LineOffset = mBg3LineOffsets[slot][z];
                    if (bg3RowAdvanced == 0 && suspendCount == 0) {
                        bg3LineOffset += bg3Row->mScrollRate;
                        mBg3LineOffsets[slot][z] = bg3LineOffset;
                        bg3RowAdvanced = bg3RowAdvanced + 1;
                    }
                    *bg3LineCursor = (bg3LineOffset + gHorizontalScrolls[slot].mBg3Scroll) >> 4;
                    break;
                }
            }
            bg3Line = bg3Line + 1;
            if (!(bg3Line & 0x8000)) {
                if (bg3Row->mEndLineOffset + mBg3Wave[slot].mFirstLine < bg3Line) {
                    bg3RowAdvanced = 0;
                    bg3Row++;
                }
            }
        }
    }
    gLineScrollBufferIndex++;
    if (gLineScrollBufferIndex >= 3) {
        gLineScrollBufferIndex = 1;
    }
}

void TileMapView::ResetBgWaves(s32 slot) {
    mBg1Wave[slot].mAnglePerCall = 0xe0;
    mBg1Wave[slot].mAngle = 0;
    mBg1Wave[slot].mAmplitude = 0x2000;
    mBg1Wave[slot].mAnglePerLine = 0x700;
    mBg1Wave[slot].mFirstLine = 0;
    mBg1Wave[slot].mEndLine = 0x200;
    mBg3Wave[slot].mAnglePerCall = 0xe0;
    mBg3Wave[slot].mAngle = 0;
    mBg3Wave[slot].mAmplitude = 0x2000;
    mBg3Wave[slot].mAnglePerLine = 0x700;
    mBg3Wave[slot].mFirstLine = 0;
    mBg3Wave[slot].mEndLine = 0x200;
    gLineScrollBufferIndex = 1;
}

void TileMapView::MovePlayerToRegionPart(s32 slot) {
    SlotPlayer *player;
    WorldObject *firebar;
    RegionPart *part;
    s32 playerPosX;
    s32 newHorizontalPos;
    u16 fillLeft;
    u8 recordIndex;
    u8 partIndex;

    mLeftFillSourceColumn = 0;
    mRightFillSourceColumn = 0;
    player = GetObjectBySlot(slot);
    recordIndex = gRegionTransitionRecordNumber[slot] - 1;
    partIndex = gRegionPartNumber[slot] - 1;
    part = &mRegionRecords[recordIndex].mParts[partIndex];
    playerPosX = player->mPos.x;
    player->mPos.x = playerPosX & 0xffff;
    player->mPos.x += part->mDestinationPosX;
    newHorizontalPos = player->mPos.x;
    fillLeft = (part->mDestinationPosX >> 12) & 0xfff0;
    mFilledLeft = fillLeft;
    mFilledRight = fillLeft + 0x1d0;
    playerPosX = playerPosX - newHorizontalPos;
    firebar = (WorldObject *) FindNextObjectOfKind(PROCESS_KIND_FIREBAR1, NULL);
    if (firebar != NULL) {
        if (firebar->mPos.x == 0x878000) {
            firebar->mPos.x = firebar->mPos.x - (playerPosX & -0x10000);
        }
    }
    gViewLeft[slot] = gViewLeft[slot] - (playerPosX & -0x10000);
    gRegionTransitionRecordNumber[slot] = 0;
}

void TileMapView::UpdateActiveRegionPart(Vector *playerPos, u8 slot) {
    u16 destinationColumn;
    u8 partMoveCount;
    s32 negatedVerticalPos;
    RegionPartBounds *partBounds;
    s32 clearIndex;
    RegionPartEntry *entry;
    u8 partIndex;
    s32 y;
    u8 recordIndex;

    partMoveCount = 0;
    gRegionMovePending[slot] = partMoveCount;
    u8 partNumber = gRegionPartNumber[slot];
    if (partNumber == 0) {
        return;
    }
    recordIndex = mRegionIndex[slot];
    partIndex = partNumber - 1;
    y = playerPos->y;
    partBounds = &mRegionRecords[recordIndex].mParts[partIndex].mBounds;
    negatedVerticalPos = -y;
    if (partBounds->mNegatedVerticalMin < negatedVerticalPos) {
        if (partBounds->mNegatedVerticalMax > negatedVerticalPos) {
            y = playerPos->x;
            if (partBounds->mHorizontalMin < y) {
                if (partBounds->mHorizontalMax > y) {
                    partMoveCount++;
                }
            }
        }
    }
    if (partMoveCount == 0) {
        if (gRegionTransitionRecordNumber[slot] != 0) {
            if (mRegionRecords[recordIndex].mParts[partIndex].mExtendsLeft != 0) {
                if (partBounds->mHorizontalMin >= playerPos->x) {
                    partMoveCount++;
                }
            } else {
                if (partBounds->mHorizontalMax <= playerPos->x) {
                    partMoveCount++;
                }
            }
        }
        if (partMoveCount != 0) {
            gRegionMovePending[slot] = 1;
        } else {
            mLeftFillSourceColumn = 0;
            mRightFillSourceColumn = 0;
            gRegionTransitionRecordNumber[slot] = 0;
            gRegionPartNumber[slot] = 0;
        }
        clearIndex = 0;
        for (; clearIndex < mRegionRecords[recordIndex].mParts[partIndex].mEntryCount; clearIndex++) {
            mRegionRecords[recordIndex].mParts[partIndex].mEntries[(u8) clearIndex].mIsPassed = 0;
        }
        return;
    }
    if (gRegionTransitionRecordNumber[slot] != 0) {
        return;
    }
    for (partMoveCount = 0; partMoveCount < mRegionRecords[recordIndex].mParts[partIndex].mEntryCount;
         partMoveCount++) {
        entry = &mRegionRecords[recordIndex].mParts[partIndex].mEntries[partMoveCount];
        y = playerPos->x;
        if (entry->mHorizontalMin > y) {
            continue;
        }
        if (entry->mHorizontalMax <= y) {
            continue;
        }
        if (entry->mNegatedVerticalMin < negatedVerticalPos) {
            if (entry->mNegatedVerticalMax > negatedVerticalPos) {
                if (entry->mIsPassed != 0) {
                    continue;
                }
                mRegionRecords[recordIndex].mParts[partIndex].mRowOffsetFromFilledTop =
                    (u16) ((u16) (negatedVerticalPos >> 12) & 0xfff0) - mFilledTop;
                destinationColumn =
                    (u16) (mRegionRecords[recordIndex].mParts[partIndex].mDestinationPosX >> 12) & 0xfff0;
                mRegionRecords[recordIndex].mParts[partIndex].mColumnOffsetFromFilledLeft =
                    destinationColumn - mFilledLeft;
                if (mRegionRecords[recordIndex].mParts[partIndex].mExtendsLeft != 0) {
                    mLeftFillSourceColumn = destinationColumn;
                    mFilledLeft += 0x70;
                } else {
                    mRightFillSourceColumn = destinationColumn;
                    mFilledRight -= 0x60;
                }
                gRegionTransitionRecordNumber[slot] = recordIndex + 1;
                gRegionEntryPassCount[slot] = 0;
                StartSoundId(SE_SYS_INCORRECT, NULL);
                return;
            }
        }
        if (entry->mIsPassed != 0) {
            continue;
        }
        gRegionEntryPassCount[slot]++;
        StartSoundId(SE_SYS_CORRECT, NULL);
        entry->mIsPassed++;
    }
}

void TileMapView::ActivateRegionPartAtPlayer(Vector *playerPos, u8 slot) {
    s32 negatedVerticalPos;
    u8 partIndex;
    u8 partCount;
    u8 recordIndex;
    RegionPartBounds *partBounds;
    u8 *activePartNumberPtr;

    recordIndex = mRegionIndex[slot];
    partCount = mRegionRecords[recordIndex].mPartCount;
    if (partCount == 0) {
        return;
    }
    activePartNumberPtr = &gRegionPartNumber[slot];
    if (*activePartNumberPtr != 0) {
        return;
    }
    negatedVerticalPos = -playerPos->y;
    for (partIndex = 0; partIndex < partCount; partIndex++) {
        partBounds = &mRegionRecords[recordIndex].mParts[partIndex].mBounds;
        if (partBounds->mNegatedVerticalMin < negatedVerticalPos &&
            partBounds->mNegatedVerticalMax > negatedVerticalPos) {
            if (partBounds->mHorizontalMin < playerPos->x && partBounds->mHorizontalMax > playerPos->x) {
                *activePartNumberPtr = partIndex + 1;
                gRegionTransitionRecordNumber[slot] = 0;
                gRegionEntryPassCount[slot] = 0;
                return;
            }
        }
    }
}

void TileMapView::AddRegionPartEntry(RegionPartBounds *bounds, u8 recordIndex, u8 partIndex) {
    u8 entryCount = mRegionRecords[recordIndex].mParts[partIndex].mEntryCount;
    mRegionRecords[recordIndex].mParts[partIndex].mEntries[entryCount].mNegatedVerticalMin =
        bounds->mNegatedVerticalMin;
    mRegionRecords[recordIndex].mParts[partIndex].mEntries[entryCount].mNegatedVerticalMax =
        bounds->mNegatedVerticalMax;
    mRegionRecords[recordIndex].mParts[partIndex].mEntries[entryCount].mHorizontalMin = bounds->mHorizontalMin;
    mRegionRecords[recordIndex].mParts[partIndex].mEntries[entryCount].mHorizontalMax = bounds->mHorizontalMax;
    mRegionRecords[recordIndex].mParts[partIndex].mEntries[entryCount].mIsPassed = 0;
    mRegionRecords[recordIndex].mParts[partIndex].mEntryCount++;
}

void TileMapView::AddRegionPart(RegionPartBounds *bounds, s32 destinationPosX, u8 recordIndex, u8 extendsLeft,
                                u8 partIndex) {
    RegionPartBounds *partBounds = &mRegionRecords[recordIndex].mParts[partIndex].mBounds;
    if (partBounds->mNegatedVerticalMin != 0) {
        return;
    }
    mRegionRecords[recordIndex].mParts[partIndex].mDestinationPosX = destinationPosX;
    partBounds->mNegatedVerticalMin = bounds->mNegatedVerticalMin;
    mRegionRecords[recordIndex].mParts[partIndex].mBounds.mNegatedVerticalMax = bounds->mNegatedVerticalMax;
    mRegionRecords[recordIndex].mParts[partIndex].mBounds.mHorizontalMin = bounds->mHorizontalMin;
    mRegionRecords[recordIndex].mParts[partIndex].mBounds.mHorizontalMax = bounds->mHorizontalMax;
    mRegionRecords[recordIndex].mParts[partIndex].mExtendsLeft = extendsLeft;
    ++mRegionRecords[recordIndex].mPartCount;
    gIsKeyScrollDisabled[gCurrentSlot] = 1;
}

void TileMapView::MoveReactiveObjectsToMirroredScroll(s32 slot) {
    WorldObject *object;
    s32 x;
    u32 y;
    u32 verticalScroll;
    s32 horizontalScroll;
    object = (WorldObject *) FindNextObjectOfCategory(2, NULL);
    if (object == NULL) {
        return;
    }
    horizontalScroll = gHorizontalScrolls[slot].mMainScroll;
    x = horizontalScroll;
    x = object->mPos.x - x;
    object->mPos.x = x + mMirroredScrollX;
    verticalScroll = gVerticalScrolls[slot].mMainScroll;
    y = verticalScroll;
    y = -object->mPos.y - y;
    object->mPos.y = -(y + mMirroredScrollY);
    object = (WorldObject *) FindNextObjectOfCategory(2, object);
    while (object != NULL) {
        x = object->mPos.x - gHorizontalScrolls[slot].mMainScroll;
        object->mPos.x = x + mMirroredScrollX;
        y = (u32) (-object->mPos.y) - gVerticalScrolls[slot].mMainScroll;
        object->mPos.y = -(y + mMirroredScrollY);
        object = (WorldObject *) FindNextObjectOfCategory(2, object);
    }
}

u16 TileMapView::ReplaceTileValue(u16 pixelX, u16 pixelY, u16 tileValue, s32 slotIndex) {
    u16 rightLimit;
    u16 bottomLimit;
    u16 oldValue;
    u16 listIndex;
    u16 foundCount;
    u16 *tilePtr;
    rightLimit = gSlotRectLeftRightFixed[slotIndex][1] >> 12;
    bottomLimit = -gSlotRectTopBottomNegatedFixed[slotIndex][1] >> 12;
    if (mMirrorWidth != 0) {
        pixelX = (u16) ((u16) (rightLimit - 16) - (u16) (pixelX & 0xfff0)) +
                 (u16) (gSlotRectLeftRightFixed[slotIndex][0] >> 12);
        pixelY = (u16) ((u16) (bottomLimit - 16) - (u16) (pixelY & 0xfff0)) +
                 (u16) (-gSlotRectTopBottomNegatedFixed[slotIndex][0] >> 12);
    }
    tilePtr = gTilePages[GetTilePageIndex(pixelX, pixelY)] + ((pixelX & 0xf0) >> 4) + (pixelY & 0xf0);
    if (!IsLinkSessionActive()) {
        listIndex = 0;
        foundCount = 0;
        while (gFlaggedTileValues[listIndex] != 0xffff) {
            listIndex++;
            if (*tilePtr == gFlaggedTileValues[listIndex]) {
                foundCount++;
                break;
            }
        }
        if (foundCount != 0) {
            MarkTileChanged(pixelX, pixelY);
        }
    }
    oldValue = *tilePtr;
    *tilePtr = tileValue;
    rightLimit -= 16;
    pixelX &= 0xfff0;
    pixelX = rightLimit - pixelX;
    rightLimit = pixelX + (u16) (rightLimit + 16);
    bottomLimit -= 16;
    pixelY &= 0xfff0;
    pixelY = bottomLimit - pixelY;
    bottomLimit = pixelY + (u16) (-gSlotRectTopBottomNegatedFixed[slotIndex][0] >> 12);
    tilePtr = gTilePages[GetTilePageIndex(rightLimit, bottomLimit)] + ((rightLimit & 0xf0) >> 4);
    tilePtr[bottomLimit & 0xf0] = tileValue;
    return oldValue;
}

void TileMapView::RequestEndAllOfKind(s32 kind) {
    Process *object;

    object = FindNextObjectOfKind(kind, NULL);
    if (object == NULL) {
        return;
    }
    object->RequestEnd();
    object = FindNextObjectOfKind(kind, object);
    while (object != NULL) {
        object->RequestEnd();
        object = FindNextObjectOfKind(kind, object);
    }
}

void TileMapView::StartMirrorTransitionIfChanged(s32 slotIndex) {
    u8 flagValue;

    flagValue = (gFlags >> 35) & 0x1f;
    if (flagValue == mTrackedFlagValue) {
        return;
    }
    mTrackedFlagValue = flagValue;
    gCourseSceneFlags |= COURSE_SCENE_FLAG_MIRROR_START;
    gMirrorTransitionState = 1;
    mMirrorCenterX = gSlotRectLeftRightFixed[slotIndex][0] +
                     ((gSlotRectLeftRightFixed[slotIndex][1] - gSlotRectLeftRightFixed[slotIndex][0]) >> 1);
    mMirrorCenterY =
        ((gSlotRectTopBottomNegatedFixed[slotIndex][0] - gSlotRectTopBottomNegatedFixed[slotIndex][1]) >> 1) -
        gSlotRectTopBottomNegatedFixed[slotIndex][0];
    mFrozenScrollX = gHorizontalScrolls[slotIndex].mMainScroll;
    mFrozenScrollY = gVerticalScrolls[slotIndex].mMainScroll;
    RequestEndAllOfKind(0xf4);
    RequestEndAllOfKind(0xf6);
    RequestEndAllOfKind(0xf2);
    RequestEndAllOfKind(0xf3);
    RequestEndAllOfKind(0xf5);
    RequestEndAllOfKind(0xf7);
}

void TileMapView::ApproachZeroOffsets(s32 slotIndex) {
    s32 offset;

    offset = ApproachZero(mHorizontalLead[slotIndex], 0x1000);
    mHorizontalLead[slotIndex] = offset;
    if (offset != 0) {
        return;
    }
    offset = ApproachZero(mZoneOffset[slotIndex], 0x1000);
    mZoneOffset[slotIndex] = offset;
    if (offset != 0) {
        return;
    }
    offset = ApproachZero(mKeyScrollOffset[slotIndex], 0x1000);
    mKeyScrollOffset[slotIndex] = offset;
    if (offset == 0) {
        gMirrorTransitionState = 2;
    }
}

void TileMapView::EnterRotationState(s32) {
    gMirrorTransitionState = 3;
}

void TileMapView::AdvanceRotationAndStartSound(s32) {
    Vector soundPosition;
    u16 angle;

    soundPosition.x = mMirrorCenterX;
    soundPosition.y = -mMirrorCenterY;
    soundPosition.z = 0;
    StartSoundIdUnlessRunning(SE_OBJ_BIG_ROCK_ROLL, &soundPosition);
    angle = mRotationAngle + 0x100;
    if (angle & 0x8000) {
        gMirrorTransitionState = 4;
        angle = 0x8000;
    }
    mRotationAngle = angle;
}

void TileMapView::ToggleMirrorAndBuildScreen(s32 slotIndex) {
    Vector rotatedPos;
    ViewTransform *view;
    s32 x;
    s32 y;
    s32 rotatedX;
    s32 rotatedY;
    view = mSlotViews[slotIndex].mViews;
    if (mMirrorWidth != 0) {
        if (mMirrorWidth != 0) {
            mMirrorWidth = 0;
        }
    } else {
        mMirrorWidth = (gSlotRectLeftRightFixed[slotIndex][1] - gSlotRectLeftRightFixed[slotIndex][0]) >> 12;
    }
    x = gHorizontalScrolls[slotIndex].mMainScroll & -0x1000;
    y = gVerticalScrolls[slotIndex].mMainScroll & -0x1000;
    x -= view->mCenterX << 12;
    y -= view->mCenterY << 12;
    rotatedX = MUL_FIXED12_ROUNDED(view->mMatrixTopLeft, x) + MUL_FIXED12_ROUNDED(view->mMatrixTopRight, y) +
               (view->mCenterX << 12);
    rotatedPos.x = rotatedX;
    s32 mirroredOffsetX = gSlotRectLeftRightFixed[slotIndex][0];
    mirroredOffsetX = rotatedX - mirroredOffsetX;
    mMirroredScrollX = gSlotRectLeftRightFixed[slotIndex][1] - mirroredOffsetX;
    rotatedY = MUL_FIXED12_ROUNDED(view->mMatrixBottomLeft, x) + MUL_FIXED12_ROUNDED(view->mMatrixBottomRight, y);
    rotatedY += view->mCenterY << 12;
    rotatedPos.y = rotatedY;
    s32 topNegated = gSlotRectTopBottomNegatedFixed[slotIndex][0];
    s32 bottomNegated = gSlotRectTopBottomNegatedFixed[slotIndex][1];
    topNegated = -topNegated;
    topNegated = rotatedY - topNegated;
    bottomNegated = -bottomNegated;
    mMirroredScrollY = bottomNegated - topNegated;
    u16 rowY;
    s32 endY;
    u16 startY;
    u16 mirroredLeft;
    s32 endRow;
    u16 mirroredTop;
    mMirrorBuffer = (u16 *) AllocBufferFromCurrentHeap(0x2000);
    mirroredTop = (u16) ((u16) (mMirroredScrollY >> 12) & 0xfff0);
    endY = (u16) (mirroredTop + 0x170);
    startY = (u16) (mirroredTop - 0x80);
    mirroredLeft = (u16) (mMirroredScrollX >> 12) + mMirrorWidth;
    endRow = (s16) endY;
    for (rowY = startY; (s16) rowY < endRow; rowY += 16) {
        CopyRowToBg2Screen((u16) (mirroredLeft & 0xfff0) - 0x80, rowY);
    }
    gMirrorTransitionState = 5;
    Vector soundPosition;
    soundPosition.x = mMirrorCenterX;
    soundPosition.y = -mMirrorCenterY;
    soundPosition.z = 0;
    StartSoundId(SE_EMY_BATTAN_FALLDOWN, &soundPosition);
}

void TileMapView::AdvanceMirrorTransition(s32 slotIndex) {
    u8 handlerIndex;

    if (mBg2Screens[slotIndex].mScreenIndex != BG2_SCREEN_INDEX_MIRRORED) {
        return;
    }
    handlerIndex = gMirrorTransitionState;
    if (handlerIndex >= 1) {
        ViewTransform *view = mSlotViews[slotIndex].mViews;
        view->mCenterX = mMirrorCenterX >> 12;
        view->mCenterY = mMirrorCenterY >> 12;
    }
    (this->*gMirrorTransitionStateHandlers[handlerIndex])(slotIndex);
}

TileMapView::TileMapView() {}

BOOL TileMapView::TryPassExecuteGate() {
    if (Process::TryPassExecuteGate() == 0) {
        return FALSE;
    }
    return gTileMapViewEnabled != 0;
}

s32 TileMapView::TryPassDrawGate() {
    if (Process::TryPassDrawGate() == 0) {
        return 0;
    }
    return gTileMapViewVisible != 0;
}

s32 ClampZoom(s32 zoom) {
    if (zoom < 0x800) {
        return 0x800;
    }
    if (zoom > 0x1800) {
        return 0x1800;
    }
    return zoom;
}

void TileMapView::CopyTilePageIndicesLeftToRight() {
    s32 slotIndex;
    u16 endRow;
    u32 leftColumn;
    u32 rightColumn;
    u32 row;
    u16 rowStart;
    u32 targetColumn;
    u32 sourceColumn;
    slotIndex = (u16) gCurrentSlot;
    endRow = ((u32) (GetSlotRectBottom(slotIndex) + 255) << 8 >> 16) + 1;
    if (endRow > 16) {
        endRow = 16;
    }
    leftColumn = (u32) GetSlotRectLeft(slotIndex) << 8 >> 16;
    rightColumn = (u32) (GetSlotRectRight(slotIndex) + 255) << 8 >> 16;
    row = (u32) GetSlotRectTop(slotIndex) << 8 >> 16;
    for (; row < endRow; row = (u16) (row + 1)) {
        rowStart = row << 5;
        sourceColumn = leftColumn;
        targetColumn = rightColumn;
        while (targetColumn < 32) {
            mTilePageIndices[rowStart + targetColumn] = mTilePageIndices[rowStart + sourceColumn];
            sourceColumn = (u16) (sourceColumn + 1);
            targetColumn = (u16) (targetColumn + 1);
        }
    }
}

void TileMapView::LoadTileMap() {
    u16 i;
    u16 *page;
    s32 z;
    BOOL isLinkSession;

    mNextTilePageIndex = 1;
    MIi_CpuClear32(0, mTilePageIndices, 0x200);
    MIi_CpuClear32(0, mAttributePageIndices, 0x200);
    for (i = 0; i < 0x80; i++) {
        gTilePages[i] = NULL;
    }
    page = (u16 *) AllocBufferFromCurrentHeap(0x200);
    MIi_CpuClear16(gTileValueTable[14], page, 0x200);
    gTilePages[0] = page;
    LoadTileMapFiles(gCurrentFlatItemIndex);
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP)) {
        CopyTilePageIndicesLeftToRight();
    }
    z = 0;
    for (i = 0; i < 0x400; i++) {
        gQuadGridCellValues[i] = z;
    }
    isLinkSession = FALSE;
    if (gLinkSessionKind != 0) {
        isLinkSession = TRUE;
    }
    if (isLinkSession) {
        for (i = 0; i < mNextTilePageIndex; i++) {
            page = (u16 *) AllocBufferFromCurrentHeap(0x200);
            gTilePages[i + 0x40] = page;
            MIi_CpuCopy16(gTilePages[i], page, 0x200);
        }
    }
    InitAttributePageIndices();
}

u8 TileMapView::GetTilePageIndex(u16 pixelX, u16 pixelY) {
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP)) {
        pixelX &= mWrapMask;
    }
    if (pixelX < 0x2000 && pixelY < 0x1000) {
        return mTilePageIndices[(pixelX >> 8) + ((pixelY >> 8) << 5)];
    }
    return 0;
}

u16 *TileMapView::GetBg2ScreenEntryPtr(u16 pixelX, u16 pixelY) {
    u16 *entries;

    if (gMirrorTransitionState >= 4) {
        entries = mMirrorBuffer;
    } else {
        entries = BG2_SCR_U16();
    }
    return entries + ((pixelX & 0x1f8) >> 3) + ((pixelY & 0x1f8) << 3);
}

void SetFileAndHandlerTableIndex(u16 index) {
    gFileAndHandlerTableIndex = index;
}

u16 TileMapView::StoreQuadGridValueAndGetTile(u16 tile, u16 pixelX, u16 pixelY) {
    u16 listIndex;
    u16 cellIndexBase;
    u16 cellIndex;
    u16 *tileList;
    u8 tableValue;
    s32 fileAndHandlerTableIndex;
    u32 quadGridValue;

    cellIndexBase = (pixelY & 0x100) << 1;
    cellIndexBase = (pixelX & 0x100) + cellIndexBase;
    cellIndexBase = (pixelY & 0xf0) + cellIndexBase;
    cellIndex = cellIndexBase + ((pixelX & 0xf0) >> 4);
    fileAndHandlerTableIndex = gFileAndHandlerTableIndex;
    quadGridValue = 0;
    if (fileAndHandlerTableIndex == 1 || fileAndHandlerTableIndex == 0x3a || fileAndHandlerTableIndex == 0x2d ||
        fileAndHandlerTableIndex == 0x29 || fileAndHandlerTableIndex == 0x2f || fileAndHandlerTableIndex == 0x31 ||
        fileAndHandlerTableIndex == 0x27) {
        if (tile >= 0x300) {
            if (tile <= 0x30c) {
                quadGridValue = gQuadGridValuesTile300[(u8) (tile - 0x300)];
            }
        }
        if (tile >= 0x311) {
            if (tile <= 0x314) {
                tile = tile - 4;
            }
        }
        if ((tile >= 0x320 && tile <= 0x323) || (tile >= 0x32c && tile <= 0x330)) {
            tile = gTileValueTable[0];
        }
        if (tile >= 0x315 && tile <= 0x31d) {
            quadGridValue = gQuadGridValuesTile315[tile - 0x315];
        }
        if (fileAndHandlerTableIndex == 0x2f) {
            if ((u16) (tile + 0xfe27) <= 1) {
                quadGridValue = gQuadGridValuesTilePairs[tile - 0x1d9];
            }
        }
    }
    if (fileAndHandlerTableIndex == 6 || fileAndHandlerTableIndex == 0x34 || fileAndHandlerTableIndex == 0x35 ||
        fileAndHandlerTableIndex == 0x14 || fileAndHandlerTableIndex == 2) {
        if ((u16) (tile + 0xfed0) <= 1) {
            quadGridValue = gQuadGridValuesTilePairs[tile - 0x130];
        }
    }
    if (tile >= 0x5b0 && tile <= 0x5bb) {
        tableValue = gQuadGridValuesTile5b0[tile - 0x5b0];
        if (tile == 0x5b2) {
            gSFlagPosX = pixelX << 12;
            gSFlagPosY = -(pixelY << 12);
        }
        gQuadGridCellValues[cellIndex] = tableValue;
        return tile;
    }
    if (tile >= 0x5f0 && tile <= 0x5f8) {
        gQuadGridCellValues[cellIndex] = gQuadGridValuesTile5f0[tile - 0x5f0];
        return tile;
    }
    if (quadGridValue == 0) {
        if (tile >= 0x70 && tile < 0x100) {
            tableValue = gQuadGridValuesTile70[tile - 0x70];
            if (tableValue != 0) {
                quadGridValue = tableValue;
            }
        }
    }
    if (quadGridValue == 0) {
        tileList = gQuadGridTileList;
        for (listIndex = 0; tileList[listIndex] != 0xffff; listIndex++) {
            if (tile == tileList[listIndex]) {
                gQuadGridCellValues[cellIndex] = gQuadGridTileListValues[listIndex];
                return tile;
            }
        }
    }
    if (quadGridValue != 0) {
        gQuadGridCellValues[cellIndex] = quadGridValue;
        tile = gTileValueTable[0];
    } else {
        gQuadGridCellValues[cellIndex] = quadGridValue;
    }
    return tile;
}

void TileMapView::CopyColumnToBg2Screen(u16 screenX, u16 pixelY, u16 sourceX) {
    u16 *screenEntries;
    u16 i;
    u16 entryOffset;
    u16 *tileColumn;

    screenEntries = gBg2ScreenEntryTable;
    if (sourceX == 0) {
        sourceX = screenX;
    }
    for (i = 0; i < 0x20; i++) {
        if (pixelY < 0x1000) {
            tileColumn = gTilePages[GetTilePageIndex(sourceX, pixelY)] + ((sourceX & 0xf0) >> 4);
            entryOffset = tileColumn[pixelY & 0xf0];
            entryOffset = StoreQuadGridValueAndGetTile(entryOffset, sourceX, pixelY) << 2;
            MIi_CpuCopy16(screenEntries + entryOffset, GetBg2ScreenEntryPtr(screenX, pixelY), 4);
            MIi_CpuCopy16(screenEntries + (u16) (entryOffset + 2), GetBg2ScreenEntryPtr(screenX, pixelY + 8), 4);
        }
        pixelY += 0x10;
    }
}

void TileMapView::CopyRowToBg2Screen(u16 pixelX, u16 pixelY) {
    u16 wrapMask;
    u16 *screenEntries;
    u16 i;
    u16 entryOffset;
    u16 *tileColumn;

    wrapMask = gWrapMask >> 12;
    pixelX &= wrapMask;
    screenEntries = gBg2ScreenEntryTable;
    for (i = 0; i < 0x20; i++) {
        if (pixelX < 0x2000) {
            tileColumn = gTilePages[GetTilePageIndex(pixelX, pixelY)] + ((pixelX & 0xf0) >> 4);
            entryOffset = *PTR_AT(u16, tileColumn, (pixelY & 0xf0) * 2);
            entryOffset = StoreQuadGridValueAndGetTile(entryOffset, pixelX, pixelY) << 2;
            MIi_CpuCopy16(screenEntries + entryOffset, GetBg2ScreenEntryPtr(pixelX, pixelY), 4);
            MIi_CpuCopy16(screenEntries + (u16) (entryOffset + 2), GetBg2ScreenEntryPtr(pixelX, pixelY + 8), 4);
        }
        pixelX += 0x10;
        pixelX &= wrapMask;
    }
}

u32 TileMapView::ComputeRemappedTileFlags(u32 tileFlags, u32 tile) {
    u8 remapBits;

    remapBits = gGlobalTimerId;
    if (remapBits & 1) {
        if (tileFlags == 0x20000) {
            return 0x100000;
        }
        if (tileFlags == 0x100000) {
            return 0x20000;
        }
        if (tile == 0x24) {
            return 0x20004;
        }
        if (tile == 0x25) {
            return 0x20002;
        }
    }
    if (remapBits & 4) {
        if (tile == 0x1d) {
            return 0x80004;
        }
        if (tile == 0x1e) {
            return 0x80004;
        }
    }
    if (remapBits & 2) {
        if (tile == 0x27) {
            return 0x20002;
        }
        if (tile == 0x28) {
            return 0x20000;
        }
        if (tile == 0x1d) {
            return 0x80000;
        }
        if (tile == 0x1e) {
            return 0x80000;
        }
    }
    return tileFlags;
}

// Maps 0x14000 to 0x15000 and back, and 0x14001 to 0x15001 and back; other values are returned unchanged.
u32 TileMapView::ComputeAlternateTileFlags(u32 tileFlags) {
    if (tileFlags == 0x15000) {
        return 0x14000;
    }
    if (tileFlags == 0x15001) {
        return 0x14001;
    }
    if (tileFlags == 0x14000) {
        return 0x15000;
    }
    if (tileFlags == 0x14001) {
        tileFlags = 0x15001;
    }
    return tileFlags;
}

// Tiles 0x1a0 to 0x1bf listed in gListedTileValues take a gListedTileFlagValues value when their gFlags bit is set.
u32 TileMapView::ComputeTileFlagsForListedTiles(u32 tileFlags, u32 tileOffset) {
    u16 listIndex;
    u8 flagBits;
    u16 tile;
    tile = tileOffset + 0x100;
    flagBits = gFlags >> 13 & 7;
    listIndex = 0;
    tile = tileOffset + 0x100;
    if (tile < 0x1a0) {
        return tileFlags;
    }
    if (tile >= 0x1c0) {
        return tileFlags;
    }
    while (tile != gListedTileValues[listIndex]) {
        listIndex++;
        if (gListedTileValues[listIndex] == 0xffff) {
            return tileFlags;
        }
    }

    switch (listIndex >> 3) {
        case 0:
            if (flagBits & 1) {
                tileFlags = gListedTileFlagValues[listIndex & 7];
            }
            break;

        case 1:
            if (flagBits & 2) {
                tileFlags = gListedTileFlagValues[listIndex & 7];
            }
            break;

        case 2:
            if (flagBits & 4) {
                tileFlags = gListedTileFlagValues[listIndex & 7];
            }
            break;
    }

    return tileFlags;
}

void TileMapView::RefreshTileFlags(u32 tile) {
    u32 tileFlags;
    u16 tableIndex;
    SlotPlayer *object;
    s32 isGiant;

    if (tile < 0x100) {
        tileFlags = gTileFlagsBelow100[tile];
        if (gGlobalTimerId != 0) {
            tileFlags = ComputeRemappedTileFlags(tileFlags, tile);
        }
        if (tile == gTileValueTable[14]) {
            if (((gFlags >> 61) & 1) == 0) {
                tileFlags = 0;
            }
        }
        if (tile >= 0xb0 && tile <= 0xb7) {
            object = GetObjectBySlot(0);
            if (object != NULL) {
                isGiant = object->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
                if (isGiant) {
                    tileFlags = 0;
                }
            }
            if (coop_campaign()) {  // PORT: coop, also when player 2 is the giant
                object = GetObjectBySlot(1);
                if (object != NULL && object->mPower == SLOT_PLAYER_STATE_POWER_GIANT) tileFlags = 0;
            }
        }
    } else {
        if (tile >= 0x600) {
            mTileFlags = 0;
            return;
        }
        tableIndex = tile - 0x100;
        tileFlags = gTileFlagTable[tableIndex];
        if (gFileAndHandlerTableIndex == 0x17) {
            tileFlags = ComputeTileFlagsForListedTiles(tileFlags, tableIndex);
        }
        if (gIsAlternateTileMode != 0) {
            tileFlags = ComputeAlternateTileFlags(tileFlags);
        }
    }
    mTileFlags = tileFlags;
}

// Allocates the tile flag table when it does not exist, clears it, then reads up to two files into it.
void TileMapView::LoadTileFlagTable() {
    BOOL isLinkSession;
    u16 tableIndex;

    if (gTileFlagTable == NULL) {
        gTileFlagTable = (u32 *) AllocBufferFromCurrentHeap(0x1400);
    }
    MIi_CpuClear16(0, gTileFlagTable, 0x1400);
    tableIndex = gFileAndHandlerTableIndex;
    if (tableIndex != 0xffff) {
        if (gTileFlagFileIds[tableIndex] != FILE_TABLE_ENTRY_END_FILE_ID) {
            ReadFileToBuffer(gTileFlagFileIds[tableIndex], gTileFlagTable);
        }
    }
    isLinkSession = gLinkSessionKind != 0;
    if (isLinkSession) {
        return;
    }
    ReadFileToBuffer(FILE_BG_CHK_NOHARASUBUNITCHANGEDATA_BIN, gTileFlagTable + 0x300);
}

s32 TileMapView::GetTileFlagsForSlot(u16 pixelX, u16 pixelY, s32 slotIndex) {
    TileMapView *tileMapView = this;

    if (tileMapView->mBg2Screens[slotIndex].mScreenIndex == BG2_SCREEN_INDEX_MIRRORED) {
        pixelX = pixelX + tileMapView->mMirrorWidth;
    }
    u16 *pageColumn = gTilePages[GetTilePageIndex(pixelX, pixelY)] + ((pixelX & 0xf0) >> 4);
    tileMapView->RefreshTileFlags(pageColumn[pixelY & 0xf0]);
    return tileMapView->mTileFlags;
}

void TileMapView::MarkTileChanged(u16 pixelX, u16 pixelY) {
    u16 changeIndex;
    u16 *changePage;
    BOOL isLinkSession;

    isLinkSession = gLinkSessionKind != 0;
    if (isLinkSession) {
        return;
    }
    changeIndex = ((pixelY & 0xf00) >> 8) << 9;
    changeIndex = changeIndex + (u16) ((pixelY & 0xf0) >> 4);
    changeIndex = changeIndex + (u16) (((pixelX & 0x1f00) >> 8) << 4);
    changePage = gTileChangeFlagTables[gFlagTableIndex];
    changePage[changeIndex] |= gTileColumnBitMasks[(pixelX & 0xf0) >> 4];
}

BOOL TileMapView::IsTileChanged(u16 pixelX, u16 pixelY) {
    u16 changeIndex;
    BOOL isLinkSession;
    u16 *changePage;

    isLinkSession = gLinkSessionKind != 0;
    if (isLinkSession) {
        return FALSE;
    }
    changeIndex = ((pixelY & 0xf00) >> 8) << 9;
    changeIndex = changeIndex + (u16) ((pixelY & 0xf0) >> 4);
    changeIndex = changeIndex + (u16) (((pixelX & 0x1f00) >> 8) << 4);
    changePage = gTileChangeFlagTables[gFlagTableIndex];
    return (changePage[changeIndex] & gTileColumnBitMasks[(pixelX & 0xf0) >> 4]) != 0;
}

void TileMapView::WriteTileValueFromTable(u16 pixelX, u16 pixelY, u16 valueIndex, s32 unusedArg) {
    TileMapView *tileMapView = this;
    u16 *tileCell;
    u16 listIndex;
    u16 newTile;
    u16 matched;
    s32 slotIndex;
    u16 oldTile;
    u8 isWrapEnabled;
    u32 x;
    u16 fillOffset;
    u16 rightExtent;
    u16 leftExtent;
    u8 pendingWriteCount;
    u16 cellIndex;
    u16 y;

    slotIndex = gCurrentSlot;
    if (valueIndex >= 0x8c) {
        return;
    }
    if (valueIndex == 2 && (gGlobalTimerId & 1)) {
        AdvanceRandomAndSetCaller();
        valueIndex = 5;
        if (pixelY >= (u32) (-gSurfaceHeights[slotIndex] << 4) >> 16) {
            valueIndex = 6;
        }
    }
    newTile = gTileValueTable[valueIndex];
    if (tileMapView->mBg2Screens[slotIndex].mScreenIndex == BG2_SCREEN_INDEX_MIRRORED) {
        oldTile = ReplaceTileValue(pixelX, pixelY, newTile, slotIndex);
    } else {
        if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP)) {
            pixelX &= tileMapView->mWrapMask;
        }
        tileCell = gTilePages[tileMapView->GetTilePageIndex(pixelX, pixelY)] + ((pixelX & 0xf0) >> 4) + (pixelY & 0xf0);
        {
            BOOL isLinkSession = gLinkSessionKind != 0;
            if (!isLinkSession) {
                listIndex = 0;
                matched = 0;
                if (gFlaggedTileValues[0] != 0xffff) {
                    do {
                        listIndex++;
                        if (*tileCell == gFlaggedTileValues[listIndex]) {
                            matched++;
                            break;
                        }
                    } while (gFlaggedTileValues[listIndex] != 0xffff);
                }
                if (matched != 0) {
                    tileMapView->MarkTileChanged(pixelX, pixelY);
                }
            }
        }
        oldTile = *tileCell;
        *tileCell = newTile;
    }
    fillOffset = tileMapView->mFillOffset[slotIndex];
    rightExtent = fillOffset + 0x170;
    leftExtent = 0x80 - fillOffset;
    x = (u16) (gHorizontalScrolls[slotIndex].mMainScroll >> 12);
    isWrapEnabled = gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP;
    if (isWrapEnabled) {
        u16 wrappedLeft;
        u16 wrappedRight;

        s32 leftEdge = x - leftExtent;
        s32 rightEdge = x + rightExtent;
        wrappedLeft = leftEdge & tileMapView->mWrapMask;
        wrappedRight = rightEdge & tileMapView->mWrapMask;
        pendingWriteCount = 0;
        if (wrappedLeft < wrappedRight) {
            if (wrappedLeft < pixelX) {
                if (pixelX < wrappedRight) {
                    pendingWriteCount++;
                }
            }
        } else {
            if (wrappedRight >= pixelX || pixelX >= wrappedLeft) {
                pendingWriteCount++;
            }
        }
        if (pendingWriteCount == 0) {
            return;
        }
    } else {
        y = rightExtent + x;
        if ((s16) y < (s16) pixelX) {
            return;
        }
        y = x - leftExtent;
        if ((s16) y > (s16) pixelX) {
            return;
        }
    }
    x = ((u32) gVerticalScrolls[slotIndex].mMainScroll << 4) >> 16;
    if ((s32) (x + 0x170) < pixelY) {
        return;
    }
    if ((s32) (x - 0x80) > pixelY) {
        return;
    }
    if (valueIndex >= 0x15 && valueIndex < 0x81) {
        cellIndex = (pixelY & 0x100) << 1;
        cellIndex = (pixelX & 0x100) + cellIndex;
        cellIndex = (pixelY & 0xf0) + cellIndex;
        cellIndex = cellIndex + ((pixelX & 0xf0) >> 4);
        gQuadGridCellValues[cellIndex] = gQuadGridValuesByTileValueIndex[valueIndex - 0x15];
        return;
    }
    if (oldTile >= 0x70 && oldTile <= 0xff) {
        if (gQuadGridValuesTile70[(u16) (oldTile - 0x70)] != 0) {
            cellIndex = (pixelY & 0x100) << 1;
            cellIndex = (pixelX & 0x100) + cellIndex;
            cellIndex = (pixelY & 0xf0) + cellIndex;
            cellIndex = cellIndex + ((pixelX & 0xf0) >> 4);
            gQuadGridCellValues[cellIndex] = 0;
            return;
        }
    }
    pixelX = pixelX & 0xfff0;
    if (isWrapEnabled) {
        if (gWrapMaskAtLevel2 == 0) {
            pixelX = pixelX & 0xf0;
        }
    }
    pendingWriteCount = gPendingScreenWriteCount;
    if (pendingWriteCount < 0x40) {
        PendingScreenWrite *pendingWrites = tileMapView->mPendingScreenWrites;
        PendingScreenWrite *isLinkSession = &pendingWrites[pendingWriteCount];

        pendingWrites[pendingWriteCount].mFirstScreenEntryPtr =
            tileMapView->GetBg2ScreenEntryPtr(pixelX, (pixelY & 0xfff0));
        isLinkSession->mSecondScreenEntryPtr = tileMapView->GetBg2ScreenEntryPtr(pixelX, (u16) (pixelY & 0xfff0) + 8);
        isLinkSession->mSourceOffset = newTile << 2;
        pendingWriteCount++;
    }
    gPendingScreenWriteCount = pendingWriteCount;
}

void TileMapView::LoadQuadGridResources() {
    LoadTextureParamTable(this);
    NopAlwaysTrueAfterTextureParams(&mQuadGrid);
    LoadIDokanNsbtx();
    InitQuadGrid(&mQuadGrid);
}

void TileMapView::RefreshQuadGridCells(s32 slotIndex) {
    u32 viewLeft;
    u32 viewWidth;
    u32 viewHeight;
    u32 startColumn;
    u32 columnCount;
    u32 rowCount;
    u32 j;
    u32 i;
    u32 column;
    u8 cellValue;
    u32 viewTopValue;
    TextureParams **cellCursor;
    u8 *cellValues;
    u8 wrapBit;
    TextureParams *(*cells)[28];

    gQuadGridFlags[slotIndex] = 0;
    wrapBit = gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP;
    viewLeft = gViewLeft[slotIndex];
    viewTopValue = gViewTop[slotIndex];
    viewWidth = gViewWidth[slotIndex];
    columnCount = viewWidth + (viewLeft & 0xffff);
    viewHeight = gViewHeight[slotIndex];
    rowCount = viewHeight + (viewTopValue & 0xffff);
    startColumn = (viewLeft >> 12) & ~0xf;
    if (wrapBit) {
        if (gWrapMaskAtLevel2 != 0) {
            startColumn &= mWrapMask;
        }
    }
    viewTopValue >>= 12;
    viewTopValue &= ~0xf;
    columnCount = (columnCount + 0xffff) >> 16;
    rowCount = (rowCount + 0xffff) >> 16;
    FillQuadGrid(mQuadGrid.mCells, 0);
    cells = mQuadGrid.mCells;
    cellValues = gQuadGridCellValues;
    for (i = 0; i < rowCount; i++) {
        column = startColumn;
        u32 rowOffset = ((viewTopValue & 0x100) << 1) + (viewTopValue & 0xf0);

        cellCursor = cells[rowCount - i];
        for (j = 0; j < columnCount; j++) {
            cellValue = (cellValues + rowOffset + ((column & 0xf0) >> 4))[column & 0x100];
            if (cellValue >= 0x5e && cellValue <= 0x61) {
                cellValue = (u8) mTileCycleIndex + 0x5e;
                gQuadGridFlags[slotIndex] |= 1;
            }
            if (cellValue >= 0x5a && cellValue <= 0x5d) {
                cellValue = (u8) mTileCycleIndex + 0x5a;
                gQuadGridFlags[slotIndex] |= 1;
            }
            if ((u8) (cellValue + 0x88) <= 1) {
                gQuadGridFlags[slotIndex] |= 2;
            }
            *cellCursor = cellValue != 0 ? &mQuadGrid.mTextureParams[cellValue] : NULL;
            column += 0x10;
            cellCursor++;
        }
        viewTopValue += 0x10;
    }
}

void TileMapView::DrawQuadGrid(s32 slotIndex) {
    Vector position;
    Vector viewCenterOffset;
    ViewTransform *view;
    s32 viewHeight;
    s32 viewTop;
    s32 positionY;
    s32 viewLeft;
    s32 viewLeftLowBits;
    s32 centerYOffset;
    s32 viewBottom;
    s32 x;
    s32 y;
    u32 k;
    u8 gridFlags;
    viewTop = gViewTop[slotIndex];
    viewLeft = gViewLeft[slotIndex];
    position.y = viewTop;
    position.y *= -1;
    viewHeight = gViewHeight[slotIndex];
    position.y -= viewHeight;
    position.x = viewLeft;
    position.y -= 0x10000;
    view = mSlotViews[slotIndex].mViews;
    viewLeftLowBits = viewLeft & 0xffff;
    positionY = position.y;
    x = -positionY;
    viewBottom = viewTop;
    viewBottom += viewHeight;
    positionY = positionY & 0xffff0000;
    y = x - viewBottom;
    position.x &= -0x10000;
    position.y = positionY;
    if (gZoom[slotIndex] != 0x1000) {
        position.x += 0x1000;
        position.y -= 0x1000;
    }
    position.z = 0;
    gridFlags = gQuadGridFlags[slotIndex];
    k = 0x1f;
    if (gridFlags != 0) {
        position.z = 0x140000;
        if ((gridFlags & 1) == 0) {
            k = 0x18;
        }
    }
    viewCenterOffset.x = ((s16) view->mCenterX << 12) - viewLeft;
    viewCenterOffset.x += viewLeftLowBits;
    centerYOffset = ((s16) view->mCenterY << 12) - viewTop;
    viewCenterOffset.y = centerYOffset;
    viewCenterOffset.y = viewHeight - viewCenterOffset.y;
    viewCenterOffset.y += y;
    viewCenterOffset.z = 0;
    CallWrapPositionFunc(&position, NULL, 1);
    FlushAndDrawQuadGrid(&mQuadGrid, &position, &viewCenterOffset, k, mRotationAngle);
}

void TileMapView::FillBg3AndBg2Screens() {
    u16 entryOffset = gTileValueTable[0] << 2;
    u16 fillEntry;

    MIi_CpuClear16(0x1ff, G2_GetBG3ScrPtr(), 0x6000);
    fillEntry = gBg2ScreenEntryTable[entryOffset];
    MIi_CpuClear16(fillEntry, G2_GetBG2ScrPtr(), 0x2000);
}

void TileMapView::ResetBg1Layer(s32 slotIndex) {
    s32 verticalOffset;
    u16 screenIndex;
    u32 backgroundId;
    backgroundId = GetRectBg1BackgroundId(gSlotEntries[slotIndex]->mContainingRectId);
    screenIndex = GetBg1EntryOrFirst(backgroundId)->mScreenIndex;
    verticalOffset = GetBg1EntryOrFirst(backgroundId)->mVerticalOffset;
    if (verticalOffset & 0x8000) {
        verticalOffset |= -0x10000;
    }
    verticalOffset <<= 15;
    if (GetBg1EntryOrFirst(backgroundId)->mVerticalMode & BACKGROUND_ENTRY_VERTICAL_MODE_OFFSET) {
        verticalOffset += 0x20000;
    } else {
        verticalOffset -= 0x20000;
    }
    mBg1Layers[slotIndex].mVerticalOffset = verticalOffset;
    mBg1Layers[slotIndex].mScreenIndex = screenIndex;
    gBg1ScreenIndexBySlot[slotIndex] = screenIndex;
    switch (backgroundId & 3) {
        default:

        case 0:

        case 3:
            mBg1ScreenBlock[slotIndex] = 24;
            break;

        case 1:

        case 4:
            mBg1ScreenBlock[slotIndex] = 28;
            break;

        case 2:

        case 5:
            mBg1ScreenBlock[slotIndex] = 28;
            break;
    }

    backgroundId = mBg1ScreenBlock[slotIndex];
    backgroundId = (u32) backgroundId;
    reg_G2_BG1CNT = reg_G2_BG1CNT & 0x43 | 0xc080 | backgroundId << 8 | 0x2008;
    if (screenIndex == 5 || screenIndex == 0x39) {
        gSurfaceHeights[slotIndex] = 0;
        gPrevSurfaceHeights[slotIndex] = 0;
    }
}

void TileMapView::ResetSlotScreen(s32 slotIndex) {
    u16 screenIndex;
    u16 unusedValue;
    u16 column;
    u32 row;
    u16 scrollColumn;
    u16 i;
    u16 scrollRow;
    s32 z = 0;
    screenIndex = GetBg2EntryOrFirst(GetRectBg2BackgroundId(gSlotEntries[slotIndex]->mContainingRectId))->mScreenIndex;
    mBg2Screens[slotIndex].mScreenIndex = screenIndex;
    column = (gHorizontalScrolls[slotIndex].mMainScroll >> 12) - 0x80;
    if (screenIndex == BACKGROUND_ENTRY_SCREEN_INDEX_MIRROR) {
        column = column + mMirrorWidth;
    }
    column &= 0xfff0;
    row = (u16) ((gVerticalScrolls[slotIndex].mMainScroll >> 12) - 0x80) & 0xfff0;
    for (i = 0; i < 32; i++) {
        CopyColumnToBg2Screen(column, row, z);
        column += 16;
    }

    scrollColumn = gHorizontalScrolls[slotIndex].mMainScroll >> 12;
    scrollRow = gVerticalScrolls[slotIndex].mMainScroll >> 12;
    scrollRow = scrollRow;
    mFilledLeft = scrollColumn - 0x70 & 0xfff0;
    mFilledRight = scrollColumn + 0x170 & 0xfff0;
    mFilledTop = scrollRow - 0x70 & 0xfff0;
    mFilledBottom = scrollRow + 0x170 & 0xfff0;
    BOOL isLinkSession = gLinkSessionKind != 0;
    gLineScrollBufferIndex = 0;
    if (isLinkSession) {
        gBg1LineScrollKinds[slotIndex] = 0;
        gBg3LineScrollKinds[slotIndex] = 0;
    } else {
        if (MI_IsDmaBusy(1) == 1) {
            MI_StopDma(1);
        }
        if (MI_IsDmaBusy(2) == 1) {
            MI_StopDma(2);
        }
        ResetBg1LineScroll(slotIndex, mBg1Layers[slotIndex].mScreenIndex);
        ResetBg3LineScroll(slotIndex, mBg3Layers[slotIndex].mScreenIndex);
    }
    if (gBg1LineScrollKinds[slotIndex] == 0) {
        if (gBg3LineScrollKinds[slotIndex] == 0) {
            return;
        }
    }
    gLineScrollBufferIndex = 1;
}

void TileMapView::ResetBg3Layer(s32 slotIndex) {
    s32 verticalOffset;
    u16 screenIndex;
    u32 backgroundId;
    backgroundId = GetRectBg3BackgroundId(gSlotEntries[slotIndex]->mContainingRectId);
    screenIndex = GetBg3EntryOrFirst(backgroundId)->mScreenIndex;
    verticalOffset = GetBg3EntryOrFirst(backgroundId)->mVerticalOffset;
    if (verticalOffset & 0x8000) {
        verticalOffset |= -0x10000;
    }
    verticalOffset <<= 15;
    if (GetBg3EntryOrFirst(backgroundId)->mVerticalMode & BACKGROUND_ENTRY_VERTICAL_MODE_OFFSET) {
        verticalOffset += 0x20000;
    } else {
        verticalOffset -= 0x20000;
    }
    mBg3Layers[slotIndex].mVerticalOffset = verticalOffset;
    mBg3Layers[slotIndex].mScreenIndex = screenIndex;
    if (screenIndex == 0x3e) {
        gIsKeyScrollDisabled[slotIndex] = 1;
    }
    switch (backgroundId & 3) {
        default:

        case 0:

        case 3:
            mBg3ScreenBlock[slotIndex] = 20;
            break;

        case 1:

        case 4:
            mBg3ScreenBlock[slotIndex] = 28;
            break;

        case 2:

        case 5:
            mBg3ScreenBlock[slotIndex] = 28;
            break;
    }

    backgroundId = mBg3ScreenBlock[slotIndex];
    reg_G2_BG3CNT = backgroundId << 8 | (reg_G2_BG3CNT & 0x43 | 0x8008) | 0x2000;
}

void TileMapView::ApplyPendingScreenChanges() {
    u16 slotIndex = gCurrentSlot;
    TileMapView *tileMapView = this;
    u16 mirroredLeft;
    u16 mirroredTop;
    u16 *screenEntries;
    u16 i;
    PendingScreenWrite *pendingWrite;

    if (gMirrorTransitionState == 5) {
        tileMapView->MoveReactiveObjectsToMirroredScroll(slotIndex);
        mirroredLeft = (u16) ((u16) (tileMapView->mMirroredScrollX >> 12) + tileMapView->mMirrorWidth) & 0xfff0;
        tileMapView->mFilledLeft = mirroredLeft - 0x80;
        tileMapView->mFilledRight = mirroredLeft + 0x170;
        mirroredTop = (u16) (tileMapView->mMirroredScrollY >> 12) & 0xfff0;
        tileMapView->mFilledTop = mirroredTop - 0x80;
        tileMapView->mFilledBottom = mirroredTop + 0x170;
        gHorizontalScrolls[slotIndex].mMainScroll = tileMapView->mMirroredScrollX;
        gVerticalScrolls[slotIndex].mMainScroll = tileMapView->mMirroredScrollY;
        MIi_CpuCopy16(tileMapView->mMirrorBuffer, G2_GetBG2ScrPtr(), 0x2000);
        tileMapView->mRotationAngle = 0;
        tileMapView->mFrozenScrollX = 0;
        tileMapView->mFrozenScrollY = 0;
        gMirrorTransitionState = 0;
        tileMapView->RefreshViewCenter(&gSlotViewCenterPos[slotIndex], slotIndex);
        tileMapView->RefreshViewMatrix(slotIndex);
        tileMapView->RefreshBgScrollPositions(slotIndex);
        tileMapView->RefreshScaledScroll(slotIndex);
        WriteBgScrollRegisters();
        gCourseSceneFlags |= COURSE_SCENE_FLAG_MIRROR_END;
    }
    if (gRegionMovePending[slotIndex] != 0) {
        tileMapView->MovePlayerToRegionPart(slotIndex);
    }
    if (gPaletteCycleMode != 0 && (u8) (gExecuteBlockedMask & 4) == 0 &&
        (gCourseEndFlags & COURSE_END_SLOT_BITS) == 0 && gMenuOpen == 0) {
        (tileMapView->*gTileMapViewHandlers[gPaletteCycleMode - 1])();
    }
    if (gPendingScreenWriteCount != 0) {
        screenEntries = gBg2ScreenEntryTable;
        for (i = 0; i < gPendingScreenWriteCount; i++) {
            pendingWrite = &tileMapView->mPendingScreenWrites[i];
            MIi_CpuCopy16(screenEntries + pendingWrite->mSourceOffset, pendingWrite->mFirstScreenEntryPtr, 4);
            MIi_CpuCopy16(screenEntries + (pendingWrite->mSourceOffset + 2), pendingWrite->mSecondScreenEntryPtr, 4);
        }
        gPendingScreenWriteCount = 0;
    }
}

void TileMapView::AdvanceTileWriteTimers() {
    Vector soundPosition;
    u16 i;
    TileWriteRecord *record;

    for (i = 0; i < 0x40; i++) {
        record = mTileWriteRecords + i;
        if (record->mWriteDelayTimer != 0) {
            record->mWriteDelayTimer--;
            if (record->mWriteDelayTimer == 0) {
                WriteTileValueFromTable(record->mX, record->mY, record->mTileValueIndex, 0);
                soundPosition.x = record->mX << 12;
                soundPosition.y = -(record->mY << 12);
                StartSoundId(SE_OBJ_COIN_SUBSTANT, &soundPosition);
            }
        }
    }
}

void TileMapView::QueueTileWriteWithTimer(u32 tile, u16 pixelX, u16 pixelY) {
    u16 recordIndex;
    TileWriteRecord *record;
    u32 pageIndex;
    u16 *tilePtr;

    recordIndex = mTileWriteRecordIndex + 1;
    if (recordIndex >= 0x40) {
        recordIndex = 0;
    }
    mTileWriteRecordIndex = recordIndex;
    record = mTileWriteRecords + recordIndex;
    record->mX = pixelX;
    record->mY = pixelY;
    if (tile == 0x2a) {
        record->mWriteDelayTimer = 0x1c;
        record->mTileValueIndex = 0x10;
    } else {
        record->mTileValueIndex = 5;
        if (tile == 0x28) {
            record->mWriteDelayTimer = 0x20;
        } else {
            record->mWriteDelayTimer = 0x38;
        }
    }
    pageIndex = GetTilePageIndex(pixelX, pixelY);
    tilePtr = gTilePages[pageIndex] + ((pixelX & 0xf0) >> 4);
    tilePtr += pixelY & 0xf0;
    *tilePtr = gTileValueTable[0];
}

BOOL TileMapView::TryCompleteHandshake() {
    if (GetParticipantByte(0, gTileMapViewReservedByte.mReservedByteIndex) == 0xaa) {
        if (GetParticipantByte(1, gTileMapViewReservedByte.mReservedByteIndex) == 0xaa) {
            SetByte(gTileMapViewReservedByte.mReservedByteIndex, 0);
            return TRUE;
        }
    }
    SetByte(gTileMapViewReservedByte.mReservedByteIndex, 0xaa);
    return FALSE;
}

void TileMapView::RestoreTilePagesFromBackup() {
    u16 i;
    BOOL isLinkSession = gLinkSessionKind != 0;

    gIsTilePageRestoreRequested = 0;
    if (!isLinkSession) {
        return;
    }
    for (i = 0; i < mNextTilePageIndex; i++) {
        MIi_CpuCopy16(gTilePages[i + 0x40], gTilePages[i], 0x200);
    }
    mFilledBottom = mFilledTop;
}

s32 TileMapView::ApproachZero(s32 value, s32 step) {
    if (value > 0) {
        value -= step;
        if (value < 0) {
            value = 0;
        }
    } else {
        value += step;
        if (value > 0) {
            value = 0;
        }
    }
    return value;
}

s32 TileMapView::Approach(s32 value, s32 target, s32 step) {
    if (value > target) {
        value -= step;
        if (value < target) {
            value = target;
        }
    } else {
        value += step;
        if (value > target) {
            value = target;
        }
    }
    return value;
}

void TileMapView::StartScrollCatchUp(s32 slotIndex) {
    if (gScrollCatchUpRequested[slotIndex] == 0) {
        return;
    }
    gScrollCatchUpRequested[slotIndex] = 0;
    mScrollCatchUps[slotIndex].mSavedHorizontalScroll = (gHorizontalScrolls[slotIndex].mMainScroll + 0xfff) & -0x1000;
    mScrollCatchUps[slotIndex].mSavedVerticalScroll = (gVerticalScrolls[slotIndex].mMainScroll + 0xfff) & -0x1000;
    mScrollCatchUps[slotIndex].mHorizontalState = 1;
    mScrollCatchUps[slotIndex].mVerticalState = SCROLL_CATCH_UP_STATE_WAIT_ACTIONS;
}

void TileMapView::SetGraphicsModeAndBgControl() {
    GX_SetGraphicsMode(1, 5, 1);
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x38000000) | 0x08000000;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x07000000;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & 0x43) | 0xf888;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0xb000;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0xb408;
    reg_G2_BG0CNT = reg_G2_BG0CNT & ~0x40;
    reg_G2_BG1CNT = reg_G2_BG1CNT & ~0x40;
    reg_G2_BG2CNT = reg_G2_BG2CNT & ~0x40;
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~0x40;
}

void TileMapView::LoadFilesAndUploadBgPalettes() {
    u8 *buffer;
    u16 i;
    void *block;
    BOOL isLinkSession = gLinkSessionKind != 0;

    buffer = gFileLoadBuffer;
    if (!isLinkSession) {
        LoadCompressedFileInto(FILE_BG_NCL_D_2D_I_S_TIKEI_NOHARA_NCL_BIN, buffer);
        FlushCacheRangeOrAll(buffer, 0x400);
        GX_BeginLoadBGExtPltt();
        GX_LoadBGExtPltt(buffer, 0x4c00, 0x400);
        GX_EndLoadBGExtPltt();
        LoadCompressedFileInto(FILE_BG_NCG_D_2D_I_S_TIKEI_NOHARA_NCG_BIN, buffer + 0xa000);
    }
    isLinkSession = gLinkSessionKind != 0;
    if (!isLinkSession) {
        LoadCompressedFileInto(FILE_BG_NCL_D_2D_A_J_JYOTYU_F_NCL_BIN, buffer);
        FlushCacheRangeOrAll(buffer, 0x200);
        GX_BeginLoadBGExtPltt();
        GX_LoadBGExtPltt(buffer, 0x5e00, 0x200);
        GX_EndLoadBGExtPltt();
    }
    LoadCompressedFileInto(0xc51d0068, buffer);
    gBg2CharSourceBlock = (u8 *) AcquireHeapBlockInActiveSlots(0x1800);
    LoadCompressedFileInto(0xc51f00ce, gBg2CharSourceBlock);
    buffer = gFileLoadBuffer;
    MIi_CpuCopy16(buffer + 0x1e80, gBg2CharSourceBlock + 0x1400, 0x100);
    MIi_CpuCopy16(buffer + 0x1500, gBg2CharSourceBlock + 0x1200, 0x80);
    MIi_CpuCopy16(buffer + 0x1d00, gBg2CharSourceBlock + 0x1280, 0x80);
    MIi_CpuCopy16(buffer + 0x1480, gBg2CharSourceBlock + 0x1300, 0x80);
    MIi_CpuCopy16(buffer + 0x1c80, gBg2CharSourceBlock + 0x1380, 0x80);
    gBg2ScreenEntryTable = (u16 *) AcquireHeapBlockInActiveSlots(0x3000);
    ReadFileToBufferWithLimit(0xc51e022b, gBg2ScreenEntryTable, 0x800);
    isLinkSession = gLinkSessionKind != 0;
    if (!isLinkSession) {
        ReadFileToBufferWithLimit(FILE_BG_PNL_D_2D_PA_I_S_NOHARA_BIN, gBg2ScreenEntryTable + 0x1000, 0x1000);
    }
    isLinkSession = gLinkSessionKind != 0;
    if (!isLinkSession) {
        block = AcquireHeapBlockInActiveSlots(0x4000);
        MIi_CpuClear16(0, block, 0x4000);
        gTileChangeFlagTables[0] = (u16 *) block;
        block = AcquireHeapBlockInActiveSlots(0x4000);
        MIi_CpuClear16(0, block, 0x4000);
        gTileChangeFlagTables[1] = (u16 *) block;
        block = AcquireHeapBlockInActiveSlots(0x4000);
        MIi_CpuClear16(0, block, 0x4000);
        gTileChangeFlagTables[2] = (u16 *) block;
        block = AcquireHeapBlockInActiveSlots(0x4000);
        MIi_CpuClear16(0, block, 0x4000);
        gTileChangeFlagTables[3] = (u16 *) block;
    }
    gScrollCatchUpRequested[0] = 0;
    gScrollCatchUpRequested[1] = 0;
    gFirstBg1LineScrollBuffer = NULL;
    gSecondBg1LineScrollBuffer = NULL;
    gFirstBg3LineScrollBuffer = NULL;
    gSecondBg3LineScrollBuffer = NULL;
    gSavedBg3ScreenBySlot[0] = NULL;
    gSavedBg3ScreenBySlot[1] = NULL;
    for (i = 0; i < 0x80; i++) {
        gTilePages[i] = NULL;
        if (i < 6) {
            gAttributePages[i] = (u16 *) AcquireHeapBlockInActiveSlots(0x200);
            ReadFileToBuffer(gAttributePageFileIds[i], gAttributePages[i]);
        } else {
            gAttributePages[i] = NULL;
        }
    }
    gTileFlagTable = NULL;
    gQuadGridCellValues = (u8 *) AcquireHeapBlockInActiveSlots(0x400);
    gNeverAssignedBuffer = NULL;
    gFirstPaletteTable = NULL;
    gPaletteCycleTable = NULL;
    gSecondPaletteTable = NULL;
}

void TileMapView::RefreshViewCenter(Vector *centerPos, u16 slotIndex) {
    ViewTransform *view = mSlotViews[slotIndex].mViews;
    s32 leftBound;
    s32 horizontalLead;
    s32 rightBound;
    s16 leadPixels;
    s16 leftLimit;
    s32 scaledLeadPixels;
    s16 halfViewWidth;
    s32 bottomBound;
    s32 bottomBoundOverride;

    if (gViewScrollMode != 0) {
        if (gViewScrollMode == 2) {
            view->mCenterX = gFocusCenterX >> 12;
            view->mCenterY = gFocusCenterY >> 12;
            return;
        }
        leftBound = gSlotLeftBounds[slotIndex];
        if (gLeftBoundOverrides[slotIndex] != 0) {
            leftBound = gLeftBoundOverrides[slotIndex];
        }
        rightBound = gSlotRightBounds[slotIndex];
        view->mCenterX = (leftBound + ((rightBound - leftBound) >> 1)) >> 12;
        bottomBound = mBottomBound[slotIndex];
        bottomBoundOverride = gBottomBoundOverrides[slotIndex];
        if (bottomBoundOverride != 0) {
            bottomBound = bottomBoundOverride;
        }
        leftBound = gSlotTopBounds[slotIndex];
        view->mCenterY = (leftBound + ((bottomBound - leftBound) >> 1)) >> 12;
        return;
    }
    {
        view->mCenterX = centerPos->x >> 12;
        view->mCenterY = gVerticalScrolls[slotIndex].mMainScroll >> 12;
        view->mCenterY += 0x60;
        if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP) == 0) {
            leadPixels = (s16) mHorizontalLeadPixels[slotIndex];
            scaledLeadPixels = MUL_FIXED12_ROUNDED(leadPixels << 12, gZoom[slotIndex]) >> 12;
            leftLimit = gSlotRectLeftRightFixed[slotIndex][0] >> 12;
            halfViewWidth = gViewWidth[slotIndex] >> 13;
            leftLimit += halfViewWidth;
            leftLimit -= (s16) scaledLeadPixels;
            if (view->mCenterX < leftLimit) {
                view->mCenterX = leftLimit;
            } else {
                s16 rightLimit = (s16) (gSlotRectLeftRightFixed[slotIndex][1] >> 12) - halfViewWidth;
                rightLimit -= (s16) scaledLeadPixels;
                if (view->mCenterX > rightLimit) {
                    view->mCenterX = rightLimit;
                }
            }
            if ((u8) (gCourseGateFlags & COURSE_START_BANNER_ACTIVE) != 0) {
                leftBound = gSlotLeftBounds[slotIndex];
                horizontalLead = mHorizontalLead[slotIndex];
                s16 minCenterX = (leftBound + 0x80000) >> 12;
                minCenterX -= (s16) (horizontalLead >> 12);
                if (view->mCenterX < minCenterX) {
                    view->mCenterX = minCenterX;
                    centerPos->x = minCenterX << 12;
                } else {
                    s16 maxCenterX =
                        (s16) ((gSlotRightBounds[slotIndex] - 0x80000) >> 12) - (s16) (horizontalLead >> 12);
                    if (view->mCenterX > maxCenterX) {
                        view->mCenterX = maxCenterX;
                        centerPos->x = maxCenterX << 12;
                    }
                }
                rightBound = mBottomBound[slotIndex] - 0x60000;
                bottomBound = -centerPos->y;
                if (bottomBound > rightBound) {
                    view->mCenterY = rightBound >> 12;
                    centerPos->y = -rightBound;
                    mFollowOffsetOverride[slotIndex] = 0;
                    bottomBoundOverride = 0x60000 - (0x20000 - mVerticalFollows[slotIndex].mTopFollowOffset);
                    if (bottomBoundOverride > 0x60000) {
                        mFollowOffsetOverride[slotIndex] = bottomBoundOverride - 0x60000;
                    }
                    bottomBoundOverride = mVerticalFollows[slotIndex].mBottomFollowOffset + 0x80000;
                    if (bottomBoundOverride < 0x60000) {
                        mFollowOffsetOverride[slotIndex] = 0x60000 - bottomBoundOverride;
                    }
                } else {
                    bottomBoundOverride = gSlotTopBounds[slotIndex] + 0x60000;
                    if (bottomBound < bottomBoundOverride) {
                        view->mCenterY = bottomBoundOverride >> 12;
                        centerPos->y = -bottomBoundOverride;
                    }
                }
            }
        }
    }
    {
        ViewTransform *bg3ViewTransform = view + 1;
        bg3ViewTransform->mCenterX = gHorizontalScrolls[slotIndex].mBg3Scroll >> 12;
        bg3ViewTransform->mCenterX += 0x80;
        bg3ViewTransform->mCenterY = gVerticalScrolls[slotIndex].mBg3Scroll >> 12;
        bg3ViewTransform->mCenterY += 0x60;
    }
}

void TileMapView::RefreshViewMatrix(s32 slotIndex) {
    ViewTransform *view;
    ViewTransform *bg3View;
    BoundsRect *slotBounds;

    view = mSlotViews[slotIndex].mViews;
    if (mRotationAngle != 0) {
        view[0].mMatrixTopLeft = FX_SinCosTable_[((mRotationAngle >> 4) << 1) + 1];
        view[0].mMatrixTopRight = FX_SinCosTable_[(mRotationAngle >> 4) << 1];
        view[0].mMatrixBottomLeft = -view[0].mMatrixTopRight;
        view[0].mMatrixBottomRight = view[0].mMatrixTopLeft;
    } else {
        view[0].mMatrixTopLeft = gZoom[slotIndex];
        view[0].mMatrixTopRight = 0;
        view[0].mMatrixBottomLeft = 0;
        view[0].mMatrixBottomRight = gZoom[slotIndex];
    }
    s32 zoom = gZoom[slotIndex];
    slotBounds = gSlotZoomBoundsRect + slotIndex;
    gSlotZoomBoundsRect[slotIndex].mOffsetX = zoom;
    slotBounds->mHalfHeight = zoom;
    if (gFileAndHandlerTableIndex == 30) {
        bg3View = &view[1];
        bg3View->mCenterX = (s16) (view[0].mCenterX - ((s16) (gHorizontalScrolls[slotIndex].mMainScroll >> 12))) +
                            (gHorizontalScrolls[slotIndex].mBg3Scroll >> 12);
        bg3View->mMatrixTopLeft = view[0].mMatrixTopLeft;
        bg3View->mMatrixTopRight = view[0].mMatrixTopRight;
        bg3View->mMatrixBottomLeft = view[0].mMatrixBottomLeft;
        bg3View->mMatrixBottomRight = view[0].mMatrixBottomRight;
    }
}

void TileMapView::RefreshViewSize(s32 slotIndex) {
    s32 zoom;

    zoom = gZoom[slotIndex];
    gViewWidth[slotIndex] = MUL_FIXED12_ROUNDED(zoom, 0x100000);
    gViewHeight[slotIndex] = MUL_FIXED12_ROUNDED(zoom, 0xc0000);
}

void TileMapView::RefreshScaledScroll(s32 slotIndex) {
    Vector unusedVector;
    s32 viewLeft;
    u16 wrapMask;
    s32 y;
    s32 scaledTop;
    s32 x;
    ViewTransform *view;
    s32 scaledLeft;
    s32 zoom;
    u8 scrollEdgeKind;
    s32 centerY;

    view = mSlotViews[slotIndex].mViews;
    x = gHorizontalScrolls[slotIndex].mMainScroll >> 12;
    y = view[0].mCenterX;
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP)) {
        if (gWrapMaskAtLevel2 != 0) {
            wrapMask = mWrapMask;
            x &= wrapMask;
            y &= (s16) wrapMask;
            if ((s16) x >= y) {
                y = (s16) (y + (s16) (wrapMask + 1));
            }
        } else {
            y &= (s16) mWrapMask;
        }
    }
    zoom = gZoom[slotIndex];
    s32 shakenLeft;
    s32 k = (x - y) << 12;
    scaledLeft = MUL_FIXED12_ROUNDED(k, zoom) + (y << 12);
    gViewLeftBeforeShake[slotIndex] = scaledLeft;
    shakenLeft = scaledLeft + gSlotShakeOffsetsX[slotIndex];
    gViewLeft[slotIndex] = shakenLeft;
    centerY = view[0].mCenterY;
    scaledTop =
        MUL_FIXED12_ROUNDED(zoom, ((gVerticalScrolls[slotIndex].mMainScroll >> 12) - centerY) << 12) + (centerY << 12);
    gViewTopBeforeShake[slotIndex] = scaledTop;
    centerY = scaledTop + gSlotShakeOffsetsY[slotIndex];
    gViewTop[slotIndex] = centerY;
    if (zoom == 0x1000) {
        if (!(u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP)) {
            if (-gSlotRectTopBottomNegatedFixed[slotIndex][1] < centerY + 0xc0000) {
                gViewTop[slotIndex] = -0xc0000 - gSlotRectTopBottomNegatedFixed[slotIndex][1];
            }
            viewLeft = gViewLeft[slotIndex];
            if (gSlotRectLeftRightFixed[slotIndex][0] > viewLeft) {
                gViewLeft[slotIndex] = gSlotRectLeftRightFixed[slotIndex][0];
            }
            if (gSlotRectLeftRightFixed[slotIndex][1] < viewLeft + 0x100000) {
                gViewLeft[slotIndex] = gSlotRectLeftRightFixed[slotIndex][1] - 0x100000;
            }
        } else if (mWrapMask < TILE_MAP_VIEW_WRAP_MASK_LIMIT) {
            if (gSlotRectLeftRightFixed[slotIndex][0] > gViewLeft[slotIndex]) {
                gViewLeft[slotIndex] = gSlotRectLeftRightFixed[slotIndex][0];
            }
        }
    }
    viewLeft = FX_Div(0x1000, zoom);
    gInverseZoom[slotIndex] = viewLeft;
    gInverseZoomSquared[slotIndex] = FX_Div(viewLeft, gZoom[slotIndex]);
    if ((u8) (gCourseGateFlags & COURSE_START_BANNER_ACTIVE)) {
        return;
    }
    scrollEdgeKind = gScrollEdgeKind[slotIndex];
    if (scrollEdgeKind != 0 && gDeathStartedForScroll[slotIndex] == 0) {
        if (scrollEdgeKind == 1) {
            viewLeft = scaledLeft + gViewWidth[slotIndex];
            if (gScrollEdgeX[slotIndex] > viewLeft) {
                scaledLeft = (viewLeft - 1) & -0x1000;
                gRightScrollBounds[slotIndex] = scaledLeft;
                gUnreadRightScrollBoundCopy[slotIndex] = scaledLeft;
            }
        } else if (scrollEdgeKind == 2) {
            if (mHorizontalLimited[slotIndex] == 0) {
                if (mKeyScrollOffset[slotIndex] != 0) {
                    if (mKeyScrollOffset[slotIndex] > 0) {
                        if (gLeftBoundOverrides[slotIndex] + mKeyScrollOffset[slotIndex] < scaledLeft) {
                            scaledLeft = (scaledLeft + 0xfff) & -0x1000;
                            gLeftScrollBounds[slotIndex] = scaledLeft;
                            gLeftBoundOverrides[slotIndex] = scaledLeft;
                        }
                    }
                } else if (gScrollEdgeX[slotIndex] < scaledLeft) {
                    scaledLeft = (scaledLeft + 0xfff) & -0x1000;
                    gLeftScrollBounds[slotIndex] = scaledLeft;
                    gLeftBoundOverrides[slotIndex] = scaledLeft;
                }
            }
        }
        if (scrollEdgeKind & 4) {
            viewLeft = scaledTop + gViewHeight[slotIndex];
            centerY = gScrollEdgeY[slotIndex];
            if (centerY < 0x10000000) {
                viewLeft += 0x20000;
            } else if (mPrevScale[slotIndex] > gZoom[slotIndex]) {
                return;
            }
            if (centerY > viewLeft) {
                if (gBottomBoundOverrides[slotIndex] != 0) {
                    viewLeft &= ~0xfff;
                    if (gBottomBoundOverrides[slotIndex] > viewLeft) {
                        gBottomBoundOverrides[slotIndex] = viewLeft;
                    }
                } else {
                    gBottomBoundOverrides[slotIndex] = viewLeft & -0x1000;
                }
            }
        }
    }
}

void TileMapView::StartShake() {
    TileMapViewShake *shake = &mShake;

    mShake.mTargetAmplitude = 0;
    shake->mAmplitude = 0x1800;
    shake->mDecayFraction = 0x60;
    shake->mMaxDecayPerCall = 0x1800;
    shake->mMinDecayPerCall = 0x60;
}

void TileMapView::RefreshShakeOffset(PlaneVector *offset) {
    TileMapViewShake *shake;
    u32 directionIndex;

    offset->mX = 0;
    offset->mY = 0;
    if (mShake.mAmplitude == 0) {
        return;
    }
    shake = &mShake;
    directionIndex = ((AdvanceRandomAndSetCaller() & 0x7fff) << 3) >> 15;
    if (ApproachTargetValueByFraction(&shake->mAmplitude, mShake.mTargetAmplitude, shake->mDecayFraction,
                                      shake->mMaxDecayPerCall, shake->mMinDecayPerCall) == 0) {
        return;
    }
    if (shake->mTargetAmplitude != 0) {
        return;
    }
    offset->mX = shake->mAmplitude * gViewShakeDirections[directionIndex][0];
    offset->mY = shake->mAmplitude * gViewShakeDirections[directionIndex][1];
}

void TileMapView::RefreshBgScrollPositions(s32 slotIndex) {
    PlaneVector scrollPosition;
    PlaneVector shakeOffset;
    s32 zoom;
    s32 x;

    gBgScrollModeBits = 0xa4;
    RefreshShakeOffset(&shakeOffset);
    ViewTransform *view = mSlotViews[slotIndex].mViews;
    zoom = gZoom[slotIndex];
    shakeOffset.mX += gSlotShakeOffsetsX[slotIndex];
    shakeOffset.mY += gSlotShakeOffsetsY[slotIndex];
    x = shakeOffset.mX + gHorizontalScrolls[slotIndex].mMainScroll;
    scrollPosition.mX = x;
    scrollPosition.mY = shakeOffset.mY + gVerticalScrolls[slotIndex].mMainScroll;
    if (zoom == 0x1000) {
        if (!(u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP)) {
            if (gSlotRectLeftRightFixed[slotIndex][0] > x) {
                scrollPosition.mX = gSlotRectLeftRightFixed[slotIndex][0];
                shakeOffset.mX = 0;
            }
            if (gSlotRectLeftRightFixed[slotIndex][1] < x + 0x100000) {
                scrollPosition.mX = gSlotRectLeftRightFixed[slotIndex][1] - 0x100000;
                shakeOffset.mX = 0;
            }
        } else if (mWrapMask < TILE_MAP_VIEW_WRAP_MASK_LIMIT) {
            if (gSlotRectLeftRightFixed[slotIndex][0] > x) {
                scrollPosition.mX = gSlotRectLeftRightFixed[slotIndex][0];
                shakeOffset.mX = 0;
            }
        }
        if (-gSlotRectTopBottomNegatedFixed[slotIndex][1] < scrollPosition.mY + 0xc0000) {
            scrollPosition.mY = -0xc0000 - gSlotRectTopBottomNegatedFixed[slotIndex][1];
            shakeOffset.mY = 0;
        }
    }
    gBgAffineMatrices[2] = &view[0].mMatrixTopLeft;
    SetBgAffineCenter(2, view->mCenterX, view->mCenterY);
    gBgScrollBaseX[2] = scrollPosition.mX;
    gBgScrollBaseY[2] = scrollPosition.mY;
    shakeOffset.mX >>= 1;
    shakeOffset.mY >>= 1;
    if (gBg1LineScrollKinds[slotIndex] == 0) {
        zoom = gHorizontalScrolls[slotIndex].mBg1Scroll;
    } else {
        zoom = *(gLineScrollBufferIndex == 1 ? gFirstBg1LineScrollBuffer : gSecondBg1LineScrollBuffer) << 12;
    }
    scrollPosition.mX = shakeOffset.mX + zoom;
    scrollPosition.mY = shakeOffset.mY + gVerticalScrolls[slotIndex].mBg1Scroll;
    gBgScrollBaseX[1] = scrollPosition.mX;
    gBgScrollBaseY[1] = scrollPosition.mY;
    if (gBg3LineScrollKinds[slotIndex] == 0) {
        zoom = gHorizontalScrolls[slotIndex].mBg3Scroll;
    } else {
        zoom = *(gLineScrollBufferIndex == 1 ? gFirstBg3LineScrollBuffer : gSecondBg3LineScrollBuffer) << 4;
    }
    ViewTransform *bg3View = &view[1];
    gBgAffineMatrices[3] = &bg3View->mMatrixTopLeft;
    SetBgAffineCenter(3, bg3View->mCenterX, bg3View->mCenterY);
    scrollPosition.mX = shakeOffset.mX + zoom;
    scrollPosition.mY = shakeOffset.mY + gVerticalScrolls[slotIndex].mBg3Scroll;
    gBgScrollBaseX[3] = scrollPosition.mX;
    gBgScrollBaseY[3] = scrollPosition.mY;
}

void TileMapView::ApplyRectsAndRefreshSlots() {
    Vector centerPos;
    u8 i;
    u8 j;
    u8 k;
    AttributeRect *rect;
    Vector *slotCenterPos;

    for (i = 0; i < 16; i++) {
        for (j = 3; (j & 0x80) == 0; j--) {
            for (k = 0; k < 16; k++) {
                rect = &mAttributeRects[i][j][k];
                if ((rect->mFlags & ATTRIBUTE_RECT_FLAG_BOTH_PARTS) == ATTRIBUTE_RECT_FLAG_BOTH_PARTS) {
                    ApplyAttributeRect(rect);
                    rect->mLeft = 0;
                    rect->mRight = 0;
                    rect->mTop = 0;
                    rect->mBottom = 0;
                    rect->mFillTop = 0;
                    rect->mFillBottom = 0;
                    rect->mFlags = 0;
                }
            }
        }
    }
    for (i = 0; i < (s32) GetParticipantCount(); i++) {
        if (GetObjectBySlot(i) != NULL) {
            slotCenterPos = &gSlotViewCenterPos[i];
            centerPos.x = slotCenterPos->x;
            centerPos.y = slotCenterPos->y;
            centerPos.z = slotCenterPos->z;
            UpdateScrollBounds((s16) (centerPos.x >> 12), (s16) - (centerPos.y >> 12), i, 0);
            RefreshViewCenter(&centerPos, i);
            RefreshViewMatrix(i);
            RefreshViewSize(i);
            UpdateSlotScroll(&centerPos, &gSlotViewVelocity[i], i);
        }
        if (i == (u8) gCurrentSlot) {
            if (gLineScrollBufferIndex != 0) {
                RefreshLineScrollBuffers(i);
                RefreshLineScrollBuffers(i);
            }
            RefreshBgScrollPositions(i);
        }
    }
}

BOOL IsScreenIndexListed(TileMapView *tileMapView, s32 screenIndex) {
    u16 index;

    index = 0;
    while (gListedScreenIndices[index] != 0x4c) {
        if (screenIndex == gListedScreenIndices[index]) {
            return TRUE;
        }
        index++;
    }
    return FALSE;
}

void TileMapView::StoreScrollLimit(s32 limit, u32 limitKind) {
    s32 fixedLimit;
    s32 slotIndex;
    s32 rectEdge;

    for (slotIndex = 0; slotIndex < 2; slotIndex++) {  // PORT: coop, was slotIndex = gCurrentSlot
    if (!(coop_limit_slots(gCurrentSlot) & 1 << slotIndex)) continue;
    fixedLimit = limit << 12;
    switch (limitKind) {
        case SCROLL_LIMIT_KIND_RIGHT:
            rectEdge = gSlotRectLeftRightFixed[slotIndex][1];
            if (fixedLimit > rectEdge) {
                fixedLimit = rectEdge;
            }
            mScrollLimits[slotIndex].mRightLimit = fixedLimit;
            break;
        case SCROLL_LIMIT_KIND_LEFT:
            rectEdge = gSlotRectLeftRightFixed[slotIndex][0];
            if (fixedLimit < rectEdge) {
                fixedLimit = rectEdge;
            }
            mScrollLimits[slotIndex].mLeftLimit = fixedLimit;
            break;
        case SCROLL_LIMIT_KIND_BOTTOM:
            rectEdge = gSlotRectTopBottomNegatedFixed[slotIndex][1];
            if (fixedLimit > rectEdge) {
                fixedLimit = rectEdge;
            }
            mScrollLimits[slotIndex].mBottomLimit = fixedLimit;
            break;
        case SCROLL_LIMIT_KIND_TOP:
            rectEdge = gSlotRectTopBottomNegatedFixed[slotIndex][0];
            if (fixedLimit < rectEdge) {
                fixedLimit = rectEdge;
            }
            mScrollLimits[slotIndex].mTopLimit = fixedLimit;
            break;
    }
    }
}

BOOL TileMapView::UpdateStuckWatch() {
    TileMapView *tileMapView;
    u8 unchangedCount;
    s32 slotIndex;
    s32 boundOverride;

    tileMapView = this;
    unchangedCount = 0;
    slotIndex = gCurrentSlot;
    if (gFileAndHandlerTableIndex == 0x2f) {
        return FALSE;
    }
    if (gStuckWatchMode == 1) {
        boundOverride = gLeftBoundOverrides[slotIndex];
        if (boundOverride == tileMapView->mLastLeftBoundOverrides[slotIndex]) {
            unchangedCount++;
        } else {
            tileMapView->mLastLeftBoundOverrides[slotIndex] = boundOverride;
            tileMapView->mTimeRemainingAtLastChange[slotIndex] = (gTimeRemaining + 0xfff) >> 12;
        }
    }
    if (gStuckWatchMode == 2) {
        boundOverride = gBottomBoundOverrides[slotIndex];
        if (boundOverride == tileMapView->mLastBottomBoundOverrides[slotIndex]) {
            unchangedCount++;
        } else {
            tileMapView->mLastBottomBoundOverrides[slotIndex] = boundOverride;
            tileMapView->mTimeRemainingAtLastChange[slotIndex] = (gTimeRemaining + 0xfff) >> 12;
        }
    }
    if (unchangedCount != 0) {
        if (tileMapView->mTimeRemainingAtLastChange[slotIndex] - ((gTimeRemaining + 0xfff) >> 12) >= 0x28) {
            tileMapView->mLastLeftBoundOverrides[slotIndex] = 0;
            tileMapView->mLastBottomBoundOverrides[slotIndex] = 0;
            tileMapView->mTimeRemainingAtLastChange[slotIndex] = (gTimeRemaining + 0xfff) >> 12;
            return TRUE;
        }
    }
    return FALSE;
}
