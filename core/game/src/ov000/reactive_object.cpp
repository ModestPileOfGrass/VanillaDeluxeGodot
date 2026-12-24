#include "coop.h"  // PORT: coop
#include "ov000/reactive_object.h"
#include "deluxe.h"  // PORT
#include "fixed12.h"
#include "main/sound_requests.h"
#include "main/slot_players.h"
#include "types.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "geometry_clear_fog_and_matrix_stack.h"
#include "registers.h"
#include "ov011/slot_player_state.h"
#include "main/smoothed_value.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "ov011/common.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/course_tables_rect_entries.h"
#include "autoload_3/slot_and_material_texture_state.h"
#include "main/display_and_geometry_init.h"
#include "main/connection_callback_queue.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/screen_transition.h"
#include "main/view_bounds_checks.h"
#include "main/kind_overlays.h"
#include "main/rect_records.h"
#include "main/course_table.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov000/tile_contact_tile_pairs.h"
#include "ov000/tile_contact.h"
#include "ov000/tile_contact_find.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov010/common.h"
#include "ov010/countdown_timer.h"
#include "itcm/tile_contact_itcm.h"
#include "ov010/model_projectile.h"
#include "ov010/transient.h"
#include "ov010/bumping_block.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "ov000/world_object.h"
#include "ov000/course_scene.h"
#include "angle.h"
#include "main/sound_ids.h"

const u16 gPlayerContactBitBySlot[2] = {1, 2};
const s16 gSlideVelocityXHighByFacing[2] = {0x3000, -0x3000};
const u16 gSecondContactBitBySlot[2] = {0x10, 0x20};
const u8 gFlipDepthFilterByIndex[4] = {0, 1, 0, 0};
const s16 gStrikerSlideVelocityXByFacing[2] = {0x4000, -0x4000};
const s16 gSlideVelocityXLowByFacing[2] = {0x2800, -0x2800};
const s32 gDefeatedFlightVelocityXByFacing[2] = {0x5000, -0x5000};
const s32 gStrikeCompareOffsetXByFacing[2] = {0x2000, -0x2000};
const s32 gFlipDepthPosZByIndex[2] = {0x80000, -0x100000};
const s8 gOffsetTransientIds[8] = {0xa, 0xb, 0xc, 0xd, 0xe, 0, 0, 0};
const s32 gLimitedSlideEndVelocityXByFacing[2] = {0x600, -0x600};
const s8 gStompChainTransientIds[12] = {3, 4, 5, 6, 7, 8, 8, 8, 8, 9, 0, 0};
const s32 gThrowSpeedByKind[3] = {0, 0x100, 0x2000};
const s8 gScoreTransientIdsUnlessTwoSlots[12] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 0};
const s8 gScoreTransientIds[12] = {4, 4, 5, 6, 7, 8, 8, 8, 8, 8, 0, 0};
const TileBoundsRecord gTileContactTopBounds = {0x300001, -12288, 0x2000, {0}};
const u16 gBreakVariantsKind2[8] = {6, 1, 2, 5, 5, 0, 0, 0};
const u8 gStateDrawFlags[16] = {0,    0x10, 0x20, 0x20, 0x10, 0x20, 0x30, 0x30,
                                0x20, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30};
const s32 gScoreOffsetYByRequestedPower[6] = {0x18000, 0x28000, 0x28000, 0x78000, 0x12000, 0x28000};
const u8 gInitFogTable[32] = {0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60,
                              0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60,
                              0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60};
const u16 gStrikeTileValuesKind1[16] = {0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e, 0x3f, 0x40,
                                        0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48};
const u16 gBreakTileValuesKind2[16] = {0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e, 0x3f, 0x40,
                                       0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48};
const s32 gStompChainScores[10] = {0x320, 0x3e8, 0x7d0, 0xfa0, 0x1f40, 0, 0, 0, 0, 0xa};
const s32 gScoresAtPositionUnlessTwoSlots[10] = {0x64, 0xc8, 0x190, 0x320, 0x3e8, 0x7d0, 0xfa0, 0x1f40, 0, 0xa};
const s32 gStompReachLimits[2][5] = {{0x2000, 0x7000, 0xa000, 0xe000, 0x4000},
                                     {0x8000, 0x7000, 0xa000, 0xe000, 0x4000}};
const s32 gScoresAtPosition[10] = {0x3e8, 0x3e8, 0x7d0, 0xfa0, 0x1f40, 0, 0, 0, 0, 0};
const s32 gStrikeObjectCodesKind1[16] = {0xf, 0, 1, 7, 2, 4, 0xa, 0x1f, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf};
const s32 gContentObjectCodes[16] = {2, 0, 1, 7, 9, 0x19, 0xb, 5, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf};
const u16 gStrikeTileValuesKind0[56] = {
    1,    2,    3,    4,    5,    6,    7,    8,    9,    9,    0xb,  0xc,  0xd,  0xe,  0xf,  0x10, 0x11, 0x12, 0x13,
    0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x19, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26,
    0x27, 0x28, 0x29, 0x29, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38};
const s32 gStrikeObjectCodesKind0[54] = {0,   1,   0x1b, 7,    0xd, 0x19, 0x1a, 2,   0xa, 0x15, 0x18, 0x11, 0x1e, 5,
                                         0xf, 0xf, 0,    0x1d, 0xf, 0xf,  0xf,  0xf, 0xf, 0xf,  0xf,  0xf,  0xf,  0xf,
                                         0xf, 0xf, 0xf,  0xf,  0xf, 0xf,  0xf,  0xf, 0xf, 0xf,  0xf,  0xf,  0xf,  0xf,
                                         0xf, 0xf, 0xf,  0xf,  0xf, 0xf,  0,    1,   7,   2,    0xa,  0x18};
const u16 gProcessKindsByKindIndex[326] = {PROCESS_KIND_SLOT_PLAYER,
                                           PROCESS_KIND_SLOT_PLAYER,
                                           PROCESS_KIND_SLOT_PLAYER,
                                           PROCESS_KIND_SLOT_PLAYER,
                                           PROCESS_KIND_SLOT_PLAYER,
                                           PROCESS_KIND_SLOT_PLAYER,
                                           PROCESS_KIND_SLOT_PLAYER,
                                           PROCESS_KIND_SLOT_PLAYER,
                                           PROCESS_KIND_SLOT_PLAYER,
                                           PROCESS_KIND_SLOT_PLAYER,
                                           0x145,
                                           0x145,
                                           0x145,
                                           0x145,
                                           0x145,
                                           0x145,
                                           0x145,
                                           0x145,
                                           0x145,
                                           0x145,
                                           0x16,
                                           0xef,
                                           0x45,
                                           0x17,
                                           0x18,
                                           0x19,
                                           0x1a,
                                           PROCESS_KIND_KILLER_CANNON,
                                           PROCESS_KIND_BOMBHEI,
                                           PROCESS_KIND_PEACH_AND_SIGN,
                                           PROCESS_KIND_CHOROTANK,
                                           PROCESS_KIND_PUKUPUKU,
                                           PROCESS_KIND_GOAL_FLAG,
                                           PROCESS_KIND_JUMP_STEP,
                                           0x97,
                                           0x74,
                                           PROCESS_KIND_DOSSUN,
                                           PROCESS_KIND_TOGEZO,
                                           PROCESS_KIND_BALLOON_TERESA,
                                           0x72,
                                           0x27,
                                           PROCESS_KIND_TILE_CLEAR_SWITCH,
                                           0x2c,
                                           PROCESS_KIND_WANWAN,
                                           0x2e,
                                           0x10c,
                                           0x68,
                                           0x81,
                                           PROCESS_KIND_FIRST_WATER_CURRENT,
                                           PROCESS_KIND_SECOND_WATER_CURRENT,
                                           PROCESS_KIND_THIRD_WATER_CURRENT,
                                           0x35,
                                           0x36,
                                           PROCESS_KIND_KARON,
                                           0x39,
                                           0x3a,
                                           PROCESS_KIND_FIREBAR1,
                                           PROCESS_KIND_COIN,
                                           PROCESS_KIND_KOOPA_NEW_FIRST,
                                           PROCESS_KIND_THROWING_BROS,
                                           0x145,
                                           0x145,
                                           PROCESS_KIND_KOOPA_NEW_THIRD,
                                           PROCESS_KIND_KOOPA_NEW_SECOND,
                                           0x49,
                                           0x87,
                                           0xf4,
                                           PROCESS_KIND_HOJIRO,
                                           0xa1,
                                           0xa2,
                                           0xa4,
                                           0xa5,
                                           0xa6,
                                           PROCESS_KIND_W_RIFT,
                                           0xaa,
                                           0xab,
                                           0xac,
                                           0xad,
                                           PROCESS_KIND_RIDER_STARTED_QUAD,
                                           0xaf,
                                           0xb1,
                                           0x145,
                                           0xb3,
                                           PROCESS_KIND_CONTENT_BLOCK,
                                           0x31,
                                           0x2f,
                                           0xb4,
                                           0x145,
                                           0xf5,
                                           0x5b,
                                           0x6f,
                                           0xb6,
                                           0x4b,
                                           0x4d,
                                           0x5a,
                                           0xfe,
                                           0x12d,
                                           0x145,
                                           PROCESS_KIND_ATTRIBUTE_RECT_MARKER,
                                           0xb7,
                                           0x10f,
                                           0x14,
                                           PROCESS_KIND_IRON_BALL,
                                           0x4f,
                                           0xe1,
                                           PROCESS_KIND_WATERLAND_UZU,
                                           0x50,
                                           PROCESS_KIND_BLOCK,
                                           0xf6,
                                           PROCESS_KIND_BILIKYU,
                                           0xf7,
                                           0xe3,
                                           0x145,
                                           0x70,
                                           0xea,
                                           PROCESS_KIND_BIG_IRON_BALL,
                                           0x51,
                                           0x105,
                                           0xeb,
                                           0xe4,
                                           0x63,
                                           0x145,
                                           0x64,
                                           PROCESS_KIND_SMALL_PAKKUN,
                                           PROCESS_KIND_LARGE_PAKKUN,
                                           0xe5,
                                           0xe6,
                                           0xba,
                                           0x10d,
                                           PROCESS_KIND_POSITION_MARKER,
                                           PROCESS_KIND_SURFACE_JUMPER,
                                           PROCESS_KIND_CHECKPOINT_FLAG_OFFSET_X,
                                           0x9f,
                                           0x145,
                                           0x145,
                                           0x145,
                                           0x62,
                                           0x145,
                                           0x145,
                                           0x145,
                                           PROCESS_KIND_KOOPA_KEY,
                                           0xe7,
                                           0xe8,
                                           0xfb,
                                           0xfc,
                                           0xfd,
                                           0xbb,
                                           0xbc,
                                           0x53,
                                           PROCESS_KIND_KOOPA_TROOPA,
                                           PROCESS_KIND_PARATROOPA,
                                           0x145,
                                           0x56,
                                           0x145,
                                           0x145,
                                           0x57,
                                           0x145,
                                           PROCESS_KIND_FIRE_BROS,
                                           PROCESS_KIND_BOOMERANG_BROS,
                                           0x145,
                                           0x145,
                                           0x145,
                                           0xbd,
                                           0x145,
                                           0x89,
                                           0x8a,
                                           0x8b,
                                           0x8c,
                                           0x8d,
                                           0xff,
                                           0x145,
                                           0x100,
                                           0x145,
                                           0xc4,
                                           0xc3,
                                           0xe9,
                                           0x145,
                                           0x145,
                                           0x145,
                                           0x145,
                                           PROCESS_KIND_NET_NOKONOKO,
                                           0x145,
                                           0x145,
                                           0x3b,
                                           0x145,
                                           0x3c,
                                           0x54,
                                           0xc6,
                                           0x145,
                                           0xca,
                                           0x145,
                                           0xfa,
                                           0x5c,
                                           0x38,
                                           0x26,
                                           PROCESS_KIND_ATTRIBUTE_EDGE_MARKER_LEFT,
                                           PROCESS_KIND_ATTRIBUTE_EDGE_MARKER_RIGHT,
                                           0xce,
                                           PROCESS_KIND_EDGE_ROW_MARKER_LEFT,
                                           PROCESS_KIND_EDGE_ROW_MARKER_RIGHT,
                                           0x145,
                                           0x145,
                                           0x145,
                                           0x69,
                                           0x6a,
                                           0x6b,
                                           0xcf,
                                           0x1d,
                                           0x145,
                                           0x46,
                                           PROCESS_KIND_FIRST_PICKUP_COIN,
                                           0x8f,
                                           0x90,
                                           PROCESS_KIND_GESSO,
                                           0x145,
                                           0x145,
                                           0x145,
                                           0x145,
                                           0x114,
                                           0x93,
                                           PROCESS_KIND_KOOPA_JR,
                                           0x145,
                                           0x55,
                                           0x2f,
                                           PROCESS_KIND_KAITEN_AMI,
                                           0x145,
                                           PROCESS_KIND_GASAGOSO,
                                           0x76,
                                           0x101,
                                           0x77,
                                           0x145,
                                           0x116,
                                           0x102,
                                           0xb8,
                                           0x117,
                                           0x43,
                                           0xb5,
                                           0x78,
                                           0xbe,
                                           0xbf,
                                           0x145,
                                           0x106,
                                           0xc1,
                                           PROCESS_KIND_CEILING_TOGEZO,
                                           0xc2,
                                           0xcc,
                                           0xd0,
                                           0x3d,
                                           0x2a,
                                           0xd1,
                                           PROCESS_KIND_CROW,
                                           PROCESS_KIND_MORAY_BIG,
                                           0xf9,
                                           0x145,
                                           PROCESS_KIND_HANABI,
                                           0x118,
                                           0xd2,
                                           0x1e,
                                           0x96,
                                           PROCESS_KIND_POISON_SURFACE,
                                           0xdc,
                                           0xdd,
                                           0xde,
                                           0xdf,
                                           PROCESS_KIND_VIEW_TOP_OBJECT_CREATOR,
                                           0x98,
                                           0x99,
                                           0x145,
                                           0x7c,
                                           0xe0,
                                           0xd3,
                                           0x9a,
                                           0xd4,
                                           0x9b,
                                           0xc8,
                                           0x103,
                                           0x115,
                                           0x7d,
                                           0xc7,
                                           0xd5,
                                           0x11a,
                                           0x7e,
                                           0xc5,
                                           0x9d,
                                           0x7f,
                                           0x3f,
                                           0x8e,
                                           0x40,
                                           0x145,
                                           0x52,
                                           0x104,
                                           0xf3,
                                           0x107,
                                           0x11b,
                                           PROCESS_KIND_EDGE_ROW_MARKER_RIGHT_GATED,
                                           0x80,
                                           0xa3,
                                           0xa7,
                                           PROCESS_KIND_DAMAGING_EDGE_MOVER,
                                           0xd6,
                                           0xd7,
                                           0x86,
                                           PROCESS_KIND_CHILD_BLOCK,
                                           0x82,
                                           0xd8,
                                           PROCESS_KIND_REGION_PART_MARKER,
                                           0x11e,
                                           0xd9,
                                           0xda,
                                           0xdb,
                                           0x11f,
                                           0x123,
                                           PROCESS_KIND_PLAIN_RIDE_HEIGHT_MUSHROOM,
                                           0x124,
                                           0x125,
                                           0x120,
                                           0x121,
                                           0x122,
                                           0x126,
                                           0x127,
                                           0x128,
                                           0x129,
                                           0x12a,
                                           0xc9,
                                           0x12b,
                                           0x12c};
s8 gSignByDirection[4] = {1, -1, 0, 0};
s16 gFacingAngleY[2] = {0x2000, -0x2000};
s16 gRotateYawPerCallHighByFacing[2] = {0xc00, -0xc00};
u8 gDepthFilterByIndex[4] = {0, 1, 0, 0};
s16 gRotateYawPerCallByFacing[2] = {0x400, -0x400};
s16 gSideVelocityX[2] = {0x1000, -0x1000};
s32 gDepthPosZByIndex[2] = {0x80000, -0x100000};
u16 gEntryKindsSkippingRectTest[14] = {0x64,  0x62,  0xc6,  0xc7,  0xc3,  0xc4,  0xda,
                                       0x114, 0x118, 0x125, 0x126, 0x131, 0x132, 0xffff};
u16 gObjectKindWords[326] = {
    0,     0,     0,     0,     0,     0,     0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
    0,     0,     0,     0,     0,     0x30f, 0,     0x101, 0x101, 0x101, 0x101, 0x104, 0x104, 0x901, 0x80f, 0x400,
    0x10f, 0,     0,     0x204, 0x300, 0x104, 0x603, 0x901, 0x103, 0x20f, 0x202, 0x202, 0,     0,     0x609, 0x60f,
    0x206, 0x206, 0x206, 0x206, 0x303, 0x300, 0x704, 0x104, 0x300, 0,     0x20f, 0x102, 0,     0,     0x20f, 0x20f,
    0x301, 0x70f, 0,     0x305, 0,     0,     0x507, 0,     0,     0x704, 0x704, 0x406, 0x108, 0x406, 0x306, 0x106,
    0x90f, 0x90f, 0x507, 0,     0,     0,     0x507, 0,     0,     0x501, 0x201, 0x10f, 0x405, 0x10f, 0x600, 0,
    0x400, 0x507, 0,     0x107, 0,     0,     0x609, 0x604, 0x106, 0x206, 0,     0,     0,     0x303, 0,     0x206,
    0x507, 0x504, 0x607, 0x609, 0x401, 0,     0x607, 0x306, 0x605, 0x503, 0x605, 0x605, 0x605, 0x407, 0x306, 0x306,
    0x406, 0x901, 0x904, 0,     0,     0,     0x207, 0,     0x200, 0,     0,     0,     0x901, 0x207, 0x307, 0,
    0,     0,     0x307, 0x207, 0,     0,     0,     0,     0,     0,     0x603, 0,     0,     0x102, 0x102, 0,
    0,     0,     0x506, 0,     0,     0,     0,     0,     0,     0,     0,     0,     0,     0x208, 0x506, 0x407,
    0x107, 0x107, 0x107, 0x107, 0x301, 0,     0,     0x103, 0,     0x400, 0,     0x306, 0x708, 0,     0x10f, 0x307,
    0,     0x300, 0x300, 0,     0,     0,     0,     0,     0x804, 0x608, 0,     0x506, 0x200, 0x503, 0x606, 0x203,
    0,     0x102, 0x90f, 0x400, 0x400, 0x400, 0x601, 0x601, 0x601, 0,     0,     0x303, 0x700, 0x601, 0,     0x507,
    0x507, 0,     0x505, 0x505, 0,     0x40f, 0,     0,     0x307, 0x207, 0,     0,     0x507, 0x308, 0x506, 0x506,
    0,     0x104, 0x506, 0x104, 0x506, 0x402, 0x107, 0x305, 0x603, 0x306, 0x701, 0x405, 0x104, 0,     0x500, 0,
    0x309, 0x400, 0x302, 0,     0x509, 0x509, 0x509, 0x509, 0,     0x603, 0x603, 0x506, 0x508, 0x409, 0,     0x701,
    0x109, 0x705, 0x109, 0x403, 0,     0x209, 0x309, 0x209, 0,     0x205, 0x107, 0x302, 0x603, 0x505, 0,     0x100,
    0,     0x608, 0,     0,     0x309, 0,     0,     0x50f, 0,     0,     0x90f, 0x408, 0x309, 0x809, 0x809, 0x607,
    0x509, 0,     0,     0x509, 0x509, 0x509, 0,     0,     0x804, 0,     0,     0,     0,     0,     0,     0,
    0,     0,     0,     0x502, 0,     0};
ObjectKindRow gKindIndexRows[326] = {{0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, -8, 0, 0},
                                     {8, 0x10, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {8, 0x10, 8, 8, -4, -7, 0, -32, 1, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, 0, 1, 0},
                                     {0x10, 0x20, 2, 2, 0, 0, 0, -16, 0x5220, 0},
                                     {0x10, 0, 2, 2, 0, 0, 0, 0x10, 0x5220, 0},
                                     {0, 0x10, 2, 2, 0, 0, 0x10, 0, 0x5220, 0},
                                     {0x20, 0x10, 2, 2, 0, 0, -16, 0, 0x5220, 0},
                                     {8, 0x10, 1, 8, 0, -7, 0, -64, 0x6000, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, 0, 1, 0},
                                     {0x10, 0x10, 0x20, 0, -16, 0, 0, 0, 0, 0},
                                     {8, 0x10, 7, 7, -3, -6, 0, -48, 0x210, 0},
                                     {8, 0x10, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {0, 0, 4, 0x60, 0, -48, 0, -768, 0x6000, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, 0, 0x6000, 0},
                                     {8, 0x10, 3, 3, -1, -2, 0, -24, 0, 0},
                                     {8, 0x10, 0x40, 0x40, -16, -16, 0, 0, 0, 0},
                                     {0x10, 0x20, 2, 0x10, 0, 0, 0, -16, 0x4020, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, 0, 0x9205, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, 0, 0x220, 0},
                                     {8, 0x10, 0x20, 0, -16, 0, 0, 0, 0, 0},
                                     {8, 0x10, 3, 3, -1, -1, 0, -8, 0x81, 0},
                                     {8, 0x10, 0x60, 1, -48, 0, 0, -8, 0x6000, 0},
                                     {0, 0, 2, 3, -1, -3, 0, -24, 0, 0},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {8, 8, 0, 0, 0, 0, 0, 0, 0x2000, 0},
                                     {8, 8, 1, 1, 0, 0, 0, 0, 0x2000, 0},
                                     {8, 0x10, 3, 3, -1, -1, 0, -8, 0x2080, 0},
                                     {0x10, 0, 2, 8, 0, -6, 0, -32, 0x6000, 0},
                                     {0x10, 0x20, 2, 8, 0, 0, 0, 0x20, 0x6000, 0},
                                     {0x20, 0x10, 8, 2, 0, 0, 0x20, 0, 0x6000, 0},
                                     {0, 0x10, 8, 2, -6, 0, -32, 0, 0x6000, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, 0, 0x8001, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, -8, 0x4009, 0},
                                     {8, 0x10, 2, 2, 0, 0, 0, 0, 0x6220, 0},
                                     {0, 0, 1, 1, 0, 0, 0, 0, 0x6000, 4},
                                     {8, 0x10, 0x1f, 0x1f, -15, -15, 0, -8, 0x63f0, 0},
                                     {0, 0, 2, 2, 0, 0, 0, -8, 0x6000, 0},
                                     {8, 0x10, 8, 8, 0, 0, 0, -64, 0, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, 0, 1, 0},
                                     {0, 0, 1, 1, 0, 0, 0, 0, 0, 4},
                                     {0, 0, 2, 2, 0, 0, 0, 0, 0x6000, 0},
                                     {8, 0x10, 8, 8, 0, 0, 0, -64, 0, 0},
                                     {8, 0x10, 8, 8, 0, 0, 0, -64, 0, 0},
                                     {8, 0x10, 2, 2, 0, 0, 0, 0, 0x4000, 0},
                                     {0, 0, 0x20, 1, -16, 0, 0, 0, 0x21c0, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, -8, 0x6000, 0},
                                     {8, 0x10, 8, 8, -4, -4, 0, -64, 0, 0},
                                     {0, 8, 8, 1, 0, 0, 0x40, 0, 0x2000, 0},
                                     {0, 8, 0x28, 0x40, -16, -32, 0x40, 0, 0x2000, 0},
                                     {8, 8, 9, 9, -4, -4, 0, 0, 0x2000, 0},
                                     {0, 0, 8, 8, 0, -4, 0x40, 0, 0x2000, 0},
                                     {0, 0, 0x28, 0x40, -16, -32, 0x40, 0, 0x2000, 0},
                                     {0x60, 0, 0xe, 0x17, -1, -16, 0, -72, 0x2000, 0},
                                     {0x20, 0x20, 6, 4, -1, 0, 0, -32, 0x2000, 0},
                                     {0x80, 0, 0x10, 0x10, 0, -8, 0, 0, 0x2000, 0},
                                     {0, 0, 0x13, 0x11, -2, -1, 0x78, 0x78, 0x2000, 0},
                                     {8, 8, 9, 1, -4, 0, 0, 0, 0x2000, 0},
                                     {0, 8, 0x10, 1, -8, 0, 0, 0, 0x2000, 0},
                                     {8, 8, 9, 7, -4, -3, 0, 0, 0x2000, 0},
                                     {0, 0, 4, 0x28, 0, -20, 0x20, 8, 0x2000, 0},
                                     {8, 0, 9, 4, -4, -2, 0, 0, 0x2000, 0},
                                     {8, 8, 5, 5, -2, -2, 0, 0, 0x2000, 0},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0x6000, 0},
                                     {0, 0, 0x10, 0x10, 0, 0, 0x80, 0x80, 0x2000, 0},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0x6000, 0},
                                     {8, 8, 5, 5, -2, -2, 0, 0, 0x2000, 0},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {8, 0x10, 2, 2, 0, 0, 0, -16, 0x6000, 0},
                                     {8, 0x10, 2, 2, -1, 0, 0, -16, 0x220, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, -16, 0, 1},
                                     {0x20, 0x10, 0x10, 0xf, -6, -7, 0, 0, 0x2000, 0},
                                     {0x10, 0x10, 2, 2, 0, 0, 0, 0, 0, 0},
                                     {8, 0x10, 4, 8, -2, -4, 0, -64, 0x6000, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, -8, 0, 0},
                                     {8, 0x10, 4, 4, 0, 0, 0x18, -16, 0x6000, 0},
                                     {8, 0x14, 6, 8, -3, -7, 0, -64, 0x6000, 0},
                                     {0x20, 0x20, 4, 4, 0, 0, 0, 0, 0x2000, 0},
                                     {0, 0x10, 0x10, 0x10, 0, -1, 0x80, 0x80, 0x2020, 8},
                                     {8, 8, 7, 5, -3, -2, 0, 0, 0x2000, 0},
                                     {0, 0x10, 0x10, 0x10, 0, -1, 0x80, 0x80, 0x2020, 8},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0x6000, 4},
                                     {0x10, 0x20, 2, 3, 0, 0, 0, -16, 0x4620, 0},
                                     {0, 0, 0x12, 0x12, -9, -9, 0, 0, 0x2000, 0},
                                     {8, 0x10, 0x11, 0xc, -8, -11, 0, -96, 0x2000, 0},
                                     {8, 0x10, 0x11, 0x14, -8, -19, 0, -160, 0x2000, 0},
                                     {8, 0x10, 0, 0, 0, 0, 0, 0, 0x6000, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, -8, 0x6000, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, -8, 0x6000, 0},
                                     {8, 8, 3, 3, -1, -1, 0, 0, 0x620, 0},
                                     {8, 0x10, 2, 2, 0, 0, 0, -16, 0x6000, 0},
                                     {0, 0, 0x12, 4, -9, -2, 0, 0, 0x2000, 0},
                                     {0x20, 0x10, 4, 1, 0, 0, 0, -8, 0x2000, 0},
                                     {8, 0x10, 4, 0xc, -1, 0, 0, 0, 0, 0},
                                     {8, 8, 1, 1, 0, 0, 0, 0, 0x47ff, 0},
                                     {8, 0x10, 5, 6, -2, -4, 0, -36, 0x4620, 0},
                                     {8, 0x10, 3, 3, -1, -2, 0, -24, 0, 0},
                                     {8, 0x10, 3, 2, -1, -1, 0, -16, 0x6000, 0},
                                     {8, 8, 7, 7, -3, -3, 0, 0, 0x47ff, 0},
                                     {0, 0, 0x20, 0x10, -16, 0, 0, 0x80, 0x2000, 0},
                                     {0x10, 0x20, 6, 6, -2, -2, 0, -16, 0x1220, 0},
                                     {8, 0, 5, 4, -2, -4, 0, -32, 0, 0},
                                     {8, 0x10, 0xc, 0xc, -5, -5, 0, -32, 0x1220, 0},
                                     {0x10, 0x20, 6, 6, -2, -2, 0, -16, 0x1220, 0},
                                     {8, 0x10, 0xc, 0xc, -5, -5, 0, -32, 0x1220, 0},
                                     {0, 0, 4, 8, -2, -8, 0, -64, 0x2000, 0},
                                     {0, 0, 0x18, 0x10, -12, -13, 0, -80, 0x2000, 0},
                                     {0, 0, 0x12, 0x10, -9, -8, 0, 0, 0x2000, 0},
                                     {8, 0x10, 3, 3, 0, 0, 0, -16, 0x6000, 0},
                                     {0, 0, 8, 0, 0, 0, 0, 0, 0, 4},
                                     {8, -16, 0, 0, 0, 0, 0, 0, 0x2100, 0},
                                     {0, 0, 1, 1, 0, 0, 8, 8, 0, 0},
                                     {0, 0, 1, 0x21, 0, -16, 8, 8, 0, 0},
                                     {0, 0, 0xc, 2, -6, -1, 0, 0, 0x2000, 0},
                                     {0, 0, 2, 4, -1, 0, 0, 0x20, 0x2000, 0},
                                     {0x10, 0x20, 2, 2, 0, 0, 0, 0, 0, 0},
                                     {8, 0x10, 1, 8, 0, -7, 0, -64, 0x1000, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, 0, 0x6000, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, 0, 0x6000, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, 0, 0x6000, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, 0, 0x6000, 0},
                                     {0, 0, 0x20, 0x20, -16, -16, 0, 0, 0x2000, 0},
                                     {0, 0, 0x10, 0x10, 0, -8, 0x78, 0, 0x2000, 0},
                                     {8, 8, 1, 1, 0, 0, 0, 0, 0x6000, 0},
                                     {8, 8, 1, 1, 0, 0, 0, 0, 0x6000, 0},
                                     {8, 8, 1, 1, 0, 0, 0, 0, 0x6000, 0},
                                     {0x10, 4, 2, 2, 0, -1, 0, 0, 0x2000, 0},
                                     {0, 4, 0x10, 2, -8, -1, 0, 0, 0x2000, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, -8, 5, 0},
                                     {8, 0x10, 1, 2, 0, -1, 0, -16, 0x8005, 0},
                                     {8, 0x10, 1, 2, 0, -1, 0, -16, 0x8005, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, 0, 0x2000, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, 0, 0x6000, 0},
                                     {0, 0, 1, 1, 0, 0, 0, 0, 0x6000, 0},
                                     {0x20, 0, 4, 8, 0, 0, 0, 0x40, 0xff0, 0},
                                     {0, 0, 8, 8, 0, 0, 0x40, 0x40, 0x6000, 0},
                                     {0x20, 8, 4, 8, 0, 0, 0, 0x40, 0x2000, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, 0, 1, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, 0, 1, 0},
                                     {0x20, 0x40, 0x14, 4, -8, 0, 0, -32, 0x2000, 0},
                                     {0x20, 0x40, 0x14, 0xc, -8, -8, 0, -96, 0x2000, 0},
                                     {0x20, 0x40, 4, 0xc, 0, -8, 0, -96, 0x2000, 0},
                                     {0x10, 0xc, 0x20, 0x20, -15, -8, 0, -256, 0x2000, 0},
                                     {0, 0, 1, 1, 0, 0, 0, 0, 0x6010, 4},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0x6000, 4},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0x6000, 4},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0x6000, 4},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0x6000, 4},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0x6000, 4},
                                     {8, 0x10, 4, 4, 0, 0, 0x18, 0x10, 0x6000, 0},
                                     {8, 0x10, 4, 4, 0, 0, 0x18, 0x10, 0x6000, 0},
                                     {8, 0x10, 4, 4, 0, 0, 0x18, 0x10, 0x6000, 0},
                                     {8, 0x10, 4, 4, 0, 0, 0x18, 0x10, 0x6000, 0},
                                     {0, 0, 0x10, 0x10, -8, -8, 0, 0, 0x2000, 0},
                                     {0x10, 0xc, 0x20, 0x20, -15, -8, 0, -256, 0x2000, 0},
                                     {8, 0x10, 6, 4, -3, -4, 0, -32, 0x2000, 0},
                                     {0, 8, 3, 1, 0, 0, 0x18, 0, 0x4000, 0},
                                     {0, 8, 3, 1, 0, 0, 0x18, 0, 0x4000, 0},
                                     {8, 0, 1, 3, 0, 0, 0, 0x18, 0x4000, 0},
                                     {8, 0, 1, 3, 0, 0, 0, 0x18, 0x4000, 0},
                                     {8, 0x10, 1, 2, 0, 0, 0, -16, 0x801, 0},
                                     {0, 0, 6, 8, -3, 0, 0, 0x40, 0, 0},
                                     {8, 8, 5, 5, -2, -4, 0, -40, 0, 0},
                                     {0, 0, 1, 1, 0, 0, 0, 0, 0x6000, 4},
                                     {0, 0, 1, 1, 0, 0, 0, 0, 0x6000, 4},
                                     {0, 0, 1, 1, 0, 0, 0, 0, 0x6000, 4},
                                     {8, 0x10, 1, 1, 0, 0, 0, -8, 5, 0},
                                     {0x38, 8, 9, 3, -1, -1, 0, 0, 0x2000, 0},
                                     {0, 8, 0x10, 0x10, 0, 0, 0x80, 0x78, 0x2000, 0},
                                     {0x10, 0x10, 0x26, 0x26, -18, -20, 0, -32, 0x2000, 0},
                                     {8, 0x10, 2, 3, -1, -2, 0, 0, 0, 0},
                                     {8, 8, 1, 1, 0, 0, 0, 0, 0x6000, 0},
                                     {0, 0, 1, 1, 0, 0, 8, 8, 0x6000, 0},
                                     {8, 0x10, 2, 2, 0, 0, 0, -12, 0x4009, 0},
                                     {0x20, 0x40, 4, 8, 0, 0, 0, -32, 0x4020, 0},
                                     {0, 0x10, 0x10, 0x10, 0, -1, 0x80, 0x80, 0x2020, 8},
                                     {0, 0x10, 0x10, 0x10, 0, -1, 0x80, 0x80, 0x2020, 8},
                                     {0, 0, 0x10, 0x10, 0, 0, 0x80, 0x80, 0x2000, 0},
                                     {0, 0x10, 0x18, 0x18, 0, -1, 0xc0, 0xc0, 0x2020, 8},
                                     {0, 0x10, 0x18, 0x18, 0, -1, 0xc0, 0xc0, 0x2020, 8},
                                     {0, 0, 0x1a, 1, -9, 0, 0x40, 8, 0x2010, 0},
                                     {0x10, 0x10, 0x10, 8, -7, -7, 0, -64, 0x2000, 0},
                                     {0x10, 0x20, 2, 2, 0, 0, 0, -16, 0x6000, 2},
                                     {0x10, 0xc, 0x10, 0x10, -7, 0, 0, -128, 0x2000, 0},
                                     {8, 0xe, 7, 0x13, -3, -9, 0, -2, 0x220, 0},
                                     {8, 8, 1, 1, 0, 0, 0, 0, 0, 4},
                                     {0, 0x10, 0x10, 3, 0, -2, 0x80, -24, 0x2000, 0},
                                     {8, 0x10, 4, 4, 0, 0, 0, 0, 0, 0},
                                     {0x10, 0x20, 4, 4, 0, 0, 0, -16, 0x6000, 0},
                                     {8, 0x10, 3, 3, 0, 0, 0, -24, 1, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, 0, 0x10, 2},
                                     {8, 8, 2, 2, -1, -1, 0, 0, 0x220, 0},
                                     {8, 8, 7, 7, -3, -3, 0, 0, 0x220, 0},
                                     {8, 8, 7, 7, -3, -3, 0, 0, 0x220, 0},
                                     {0x10, 0x10, 2, 4, 0, -1, 0, 0, 0x2000, 0},
                                     {0x18, 0x10, 3, 4, 0, -1, 0, 0, 0x2000, 0},
                                     {0x20, 0x10, 4, 4, 0, -1, 0, 0, 0x2000, 0},
                                     {0x20, 0x20, 4, 4, 0, 0, 0, 0, 0x2000, 0},
                                     {0, 0x10, 0x10, 0x10, 0, -1, 0x80, 0x80, 0x67f2, 0},
                                     {8, 0x10, 2, 2, 0, 0, 0, -8, 0x1220, 0},
                                     {8, 0x10, 2, 0, 0, 0, 0, 0, 0x80, 0},
                                     {0x10, 0x10, 2, 4, 0, -1, 0, 0, 0x2000, 0},
                                     {0, 8, 1, 1, 0, 0, 0, -4, 1, 0},
                                     {0x10, 0x10, 2, 2, 0, 0, 0, 0, 0, 0},
                                     {0x60, 0x20, 0xc, 4, 0, 0, 0, 0, 0, 0},
                                     {8, 0x10, 3, 3, -1, -2, 0, -16, 0, 0},
                                     {8, 8, 1, 1, 0, 0, 0, 0, 0x6000, 0},
                                     {8, 0x10, 4, 4, -3, -4, 0, -32, 0, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, 0, 0x6000, 0},
                                     {0, 0x10, 1, 1, 0, 0, 0, 0, 0x20c0, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, 0, 0, 4},
                                     {8, 0, 3, 3, 0, 0, 0, 0, 0x67f2, 4},
                                     {8, 8, 1, 1, 0, 0, 0, 0, 0x6000, 0},
                                     {0, 0, 0x20, 0x20, -15, -12, 0, 0x40, 0x2000, 0},
                                     {8, 0, 3, 3, 0, 0, 0, 0, 0x67f2, 4},
                                     {0, 0, 4, 4, 0, 0, 0, -16, 0x6000, 0},
                                     {8, 8, 7, 7, -3, -3, 0, 0, 0x2000, 0},
                                     {8, 0x10, 2, 4, 0, 0, 0, -32, 0, 0},
                                     {0x10, 0xc, 0x10, 0x18, -7, -8, 0, -192, 0x2000, 0},
                                     {8, 0x20, 0x12, 0x1b, -9, -9, 0, -216, 0x67f0, 0},
                                     {0, 0, 0x10, 0x40, -8, 0, 0, 0x10, 0, 0},
                                     {8, 0x10, 1, 8, 0, -7, 0, -64, 0, 0},
                                     {8, 0, 0x10, 0x11, -8, -8, 0, -136, 0x2000, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, 0, 0x8000, 0},
                                     {8, 0xc, 9, 0x11, -4, -8, 0, -136, 0x2000, 0},
                                     {0x10, 0x10, 0x26, 0x21, -18, -16, 0, -8, 0x2000, 0},
                                     {8, 0x10, 0x10, 0x40, -8, 0, 0, 0x10, 0, 0},
                                     {0, 0, 1, 1, 0, 0, 0, 0, 0x6000, 4},
                                     {0, 0, 0xb, 0xb, -6, -6, 0, 0, 0x220, 0},
                                     {8, 0x10, 7, 8, -3, 0, 0, 0x38, 0x2000, 0},
                                     {8, 8, 3, 3, -1, -1, 0, 0, 0, 0},
                                     {0, 0x20, 2, 2, 0, 0, 0, 0, 0x4000, 0},
                                     {8, 0x10, 4, 8, -2, -7, 0, -64, 0x6000, 0},
                                     {0x30, 8, 6, 6, 0, -3, 0, 0, 0x2000, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, -8, 1, 0},
                                     {8, 0, 3, 3, 0, 0, 0, 0, 0x67f2, 4},
                                     {0, 8, 8, 0, -4, 0, 0, 0, 0, 0},
                                     {8, 0x10, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {0x10, 0x10, 2, 2, 0, 0, 0, 0, 0x224, 0},
                                     {8, 0, 3, 3, 0, 0, 0, 0, 0x67f2, 4},
                                     {0x20, 0x10, 4, 0x1c, -1, -16, 0, -224, 0x27f0, 0},
                                     {0x20, 0, 4, 0x1c, -1, -16, 0, 0xe0, 0x27f0, 0},
                                     {0, 0x20, 0x1c, 4, -27, 0, 0xe0, 0, 0x27f0, 0},
                                     {0x10, 0x20, 0x1c, 4, 0, 0, -224, 0, 0x27f0, 0},
                                     {0, 0, 1, 1, 0, 0, 0, 0, 0x6000, 4},
                                     {0x10, 0x10, 2, 2, 0, 0, 0, -16, 0, 0},
                                     {8, 8, 1, 1, 0, 0, 0, -8, 0x47f0, 0},
                                     {8, 0xc, 0xa, 9, -5, 0, 0, -72, 0x2000, 0},
                                     {0, 0, 4, 4, -2, -2, 0, 0, 0x6000, 0},
                                     {0, 0x10, 0x6c, 0xa, -107, -9, 0, 0, 0, 0},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, 0, 0, 4},
                                     {8, 8, 4, 0, -2, 0, 0, 0, 0x3f0, 0},
                                     {0x10, 0x20, 3, 3, -1, -1, 0, -24, 0, 0},
                                     {0x80, 0x10, 0x12, 3, -1, 0, 0, 0, 0x2000, 0},
                                     {8, 0x10, 4, 8, -1, -7, 0, -64, 0x6000, 0},
                                     {0, 0, 1, 1, 0, 0, 0, 0, 0x67f2, 4},
                                     {0x10, 0x10, 3, 3, -2, -2, 8, 8, 0, 0},
                                     {0, 0, 0x10, 0x10, 0, 0, 0x80, 0x80, 0x2000, 0},
                                     {8, 8, 0x10, 0x10, -8, -8, 0, 0, 0, 0},
                                     {0, 0, 0x10, 0x10, 0, -1, 0x80, 0x80, 0x2020, 8},
                                     {0, 0, 0x20, 0, -16, 0, 0, 0, 0x2000, 0},
                                     {0, 0, 0x10, 0x10, -8, -8, 0, 0, 0x2000, 0},
                                     {8, 0x10, 1, 1, 0, 0, 0, 0, 0, 4},
                                     {8, 0x10, 1, 1, 0, 0, 0, -8, 1, 4},
                                     {0, 0, 1, 1, 0, 0, 0, 0, 0x6000, 4},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0x6000, 4},
                                     {0, 0, 0, 0, 0, 0, 0, 0, 0x6000, 0},
                                     {8, 0x10, 4, 4, 0, 0, 0, 0, 0x2000, 0},
                                     {8, 0x10, 1, 4, 0, 0, 0, -32, 0x6000, 0},
                                     {8, 0x10, 3, 2, -1, -1, 0, -16, 0x6000, 0},
                                     {8, 0x10, 2, 2, 0, 0, 0, -16, 0x6000, 0},
                                     {0x10, 0x10, 2, 3, 0, -2, 0, -24, 0x67f0, 0},
                                     {0, 0x10, 0x18, 0x18, 0, -1, 0xc0, 0xc0, 0x2020, 8},
                                     {0, 0x10, 0x18, 0x18, 0, -1, 0xc0, 0xc0, 0x2020, 8},
                                     {0, 8, 0x80, 0x80, 0, 0, 0, 0x40, 0x2080, 0},
                                     {0, 8, 0x30, 0x40, -16, -32, 0x80, 0, 0x2000, 0},
                                     {0, 0, 0x30, 0x40, -16, -32, 0x80, 0, 0x2000, 0},
                                     {0, 0, 0x1e, 0x1e, -7, -7, 0x80, 0x80, 0x27f0, 0},
                                     {0, 0, 2, 1, 0, 0, 0x10, 8, 0x2000, 0},
                                     {0, 0, 8, 1, 0, 0, 0, 0, 0x2000, 0},
                                     {8, 0x10, 0, 0, 0, 0, 0, 0, 0x2000, 4},
                                     {0, 0, 1, 1, 0, 0, 0, -8, 0x2000, 0},
                                     {8, 8, 7, 7, -3, -3, 0, 0, 0x47f0, 0},
                                     {0x20, 0x10, 4, 0x1c, -1, -16, 0, -224, 0x27f0, 0},
                                     {0, 8, 0x10, 0x10, 0, -1, 0x80, 0x80, 0x2020, 8},
                                     {0, 8, 0x10, 0x10, 0, -1, 0x80, 0x80, 0x2020, 8},
                                     {0x20, 0, 4, 0x1c, -1, -16, 0, 0xe0, 0x27f0, 0},
                                     {0, 0x20, 0x1c, 4, -27, 0, 0xe0, 0, 0x27f0, 0},
                                     {0x10, 0x20, 0x1c, 4, 0, 0, -224, 0, 0x27f0, 0},
                                     {8, 0, 4, 4, 0, 0, 0x80, 0x40, 0x67f2, 4},
                                     {8, 0, 4, 4, 0, 0, 0x40, 0x40, 0x67f2, 4},
                                     {8, 0x20, 0x12, 0x1b, -9, -9, 0, -216, 0x67f0, 0},
                                     {8, 0, 4, 4, 0, 0, 0x40, 0x40, 0x67f2, 4},
                                     {8, 0, 4, 4, 0, 0, 0x40, 0x40, 0x67f2, 4},
                                     {8, 0, 4, 4, 0, 0, 0x40, 0x40, 0x67f2, 4},
                                     {8, 0, 4, 4, 0, 0, 0x40, 0x40, 0x67f2, 4},
                                     {8, 0, 4, 4, 0, 0, 0x40, 0x40, 0x67f2, 4},
                                     {8, 0, 4, 4, 0, 0, 0x40, 0x40, 0x67f2, 4},
                                     {8, 0, 4, 4, 0, 0, 0x40, 0x40, 0x67f2, 4},
                                     {8, 0, 4, 4, 0, 0, 0x40, 0x40, 0x67f2, 4},
                                     {8, 0, 4, 4, 0, 0, 0x40, 0x40, 0x67f2, 4},
                                     {8, 0, 4, 4, 0, 0, 0x40, 0x40, 0x67f2, 4},
                                     {0x110, 0x10, 0x22, 2, 0, 0, 0, 0, 0x2000, 0},
                                     {8, 0, 4, 4, 0, 0, 0x40, 0x40, 0x67f2, 4},
                                     {8, 0, 4, 4, 0, 0, 0x40, 0x40, 0x67f2, 4}};
u8 gIsKaitenWakuTriggered;
s8 gSharedSlotIndex;
u8 gPostStompTimer;
u8 gNextTargetOffsetIndex;
u8 gBombMenboAndWYouganActiveCount;
u8 gSmallShotCount;
u8 gIsEntryObjectsSkipped;
u8 gIsExecuteHoldActive;
u8 gNudgeKindBits;
u16 gUnreadClearedAtCourseInit;
CreationFlagHandles gCreationFlagHandles;
u32 gUnreadIndexFlags;
u32 gNudgeRectMask;
s32 gHorizontalLimit;
s32 gIsGroundPoundSoundSuppressed;
u32 gGlobalReactionFlags;
u8 *gLastEntryFlagsPointer;
u64 gCreationFlagMask;
u8 gRedCoinCounts[8];
s32 gPrevEntryEdgeY[2];
s32 gPrevEntryViewTop[2];
s32 gPrevEntryViewLeft[2];
s32 gPrevEntryEdgeX[2];
u32 gKnockUpRectMasks[2];
u16 gUnreadClearedTableAtCourseInit[24];
TileStrikeEntry gTileStrikeEntries[10] = {};
u8 gEntryFlagTable[0x100];
CoinPosition gCoinPositions[32] = {};
u16 gEntryTimerTable[0x100];

BOOL ReactiveObject::AdvanceNormalState() {
    return TRUE;
}

BOOL ReactiveObject::AdvanceUnusedState() {
    return TRUE;
}

BOOL ReactiveObject::AdvanceDefeatedFlightState() {
    if (mSpinByFacing != 0) {
        if (mFacing != FACING_RIGHT) {
            mRotation.mAngleX -= 0x300;
        } else {
            mRotation.mAngleX += 0x300;
        }
    } else {
        mRotation.mAngleX += 0x300;
    }
    AdvanceVelocityY();
    AdvancePositionByAngle();
    RefreshFallSlowdownAndAddRipple(-0x300);
    AdvanceVisualsAfterMove();
    RequestEndIfOutOfBounds((u32) ((mFlags & REACTIVE_FLAG_NO_BOUNDS_END) << 15) >> 16);
    return TRUE;
}

BOOL ReactiveObject::AdvanceSoundStartedFlightState() {
    if (mSpinByFacing != 0) {
        u16 angleX = mRotation.mAngleX;
        mRotation.mAngleX = mFacing != FACING_RIGHT ? (u16) (angleX - 0xc00) : (u16) (angleX + 0xc00);
    } else {
        mRotation.mAngleX += 0xc00;
    }
    AdvancePosByVelocity();
    AdvanceVelocityY();
    AdvanceVisualsAfterMove();
    RequestEndIfOutOfBounds((u32) ((mFlags & REACTIVE_FLAG_NO_BOUNDS_END) << 15) >> 16);
    return TRUE;
}

BOOL ReactiveObject::ClearContactHandler() {
    mCollider.mParams.mContactCallback = NULL;
}

void ReactiveObject::FlipFacingAndRestoreContactHandler() {
    mFacing ^= 1;
    mVelocity.x = -mVelocity.x;
    mCollider.mParams.mContactCallback = (ColliderContactFn) ResolveEnemyOrPlayerContact;
}

void ReactiveObject::EnterState4AndClearContactHandler() {
    if (mBehaviorState != BEHAVIOR_STATE_NORMAL) {
        return;
    }
    mBehaviorState = BEHAVIOR_STATE_FLIP_CARRIED;
    ClearContactHandler();
}

void ReactiveObject::EnterNormalStateAndFlipDepthFacing() {
    mBehaviorState = BEHAVIOR_STATE_NORMAL;
    mDepthIndex ^= 1;
    mCollider.mDepthFilter = gFlipDepthFilterByIndex[mDepthIndex];
    mPos.z = gFlipDepthPosZByIndex[mDepthIndex];
    FlipFacingAndRestoreContactHandler();
}

BOOL ReactiveObject::AdvanceFlipCarriedState() {
    return TRUE;
}

void ReactiveObject::StartBeingCarried() {
    SlotPlayer *owner = GetObjectBySlot(mOwnerSlot);
    BOOL isHalfTurnAngle = owner->mRotationAngle == ANGLE_HALF_TURN;
    if (isHalfTurnAngle) {
        mDepthIndex = 0;
    } else {
        mDepthIndex = 1;
    }
    mCollider.mDepthFilter = gDepthFilterByIndex[mDepthIndex];
    mMainTileContact.mDepthFilter = gDepthFilterByIndex[mDepthIndex];
    mCollider.mParams.mCategoryMask |= COLLIDER_CATEGORY_MASK_CARRIED;
    mCollider.mParams.mSecondCategory = COLLIDER_SECOND_CATEGORY_CARRIED_SLIDING;
    mCollider.mParams.mContactCallback = ResolveCarriedContact;
}

void ReactiveObject::StopBeingCarried() {
    if (mOwnerSlot == -1) {
        return;
    }
    TryUnlinkObject(GetObjectBySlot(mOwnerSlot), this);
    mCollider.mParams.mCategoryMask &= ~COLLIDER_CATEGORY_MASK_CARRIED;
    mCollider.mParams.mSecondCategory = 0;
    mCollider.mParams.mContactCallback = (ColliderContactFn) ResolveEnemyOrPlayerContact;
    mOwnerSlot = -1;
    mMainLineAttachment.SetLine(NULL);
    mMainTileContact.mContactFlags = 0;
    mFlags &= 0xfffe;
}

BOOL ReactiveObject::TryStartBeingCarriedBy(SlotPlayer *player) {
    if (!player->TryCarryObject(this)) {
        return FALSE;
    }
    mOwnerSlot = player->mOwnerSlot;
    mBehaviorState = BEHAVIOR_STATE_BEING_CARRIED;
    StartBeingCarried();
    return TRUE;
}

BOOL ReactiveObject::RefreshSideContactAndIsCenterSolid() {
    s32 facingSign = gSignByDirection[mFacing];
    mMainTileContact.RefreshSideContactFlags(&facingSign, 0);
    if (mFlags & REACTIVE_FLAG_CHECK_CENTER_SOLID) {
        Vector centerPos(mPos);
        Vec3 *centerPtr = (Vec3 *) ((s32 *) &centerPos + 1);
        VEC_Add(centerPtr, &mCenterOffset, centerPtr);
        if (IsSolidAtWrappedPosition(centerPos.x, centerPos.y)) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOL ReactiveObject::AdvanceBeingCarriedState() {
    if (mOwnerSlot == -1) {
        return TRUE;
    }
    SlotPlayer *owner = GetObjectBySlot(mOwnerSlot);
    TryFollowCarrier(0x4000, -0x2000, 0);
    if (mThrowRequestBits & 1) {
        StopBeingCarried();
        Vector *ownerVelocity = &owner->mVelocity;
        if (mThrowRequestBits & REACTIVE_THROW_REQUEST_SLIDE_AFTER) {
            mFacing = mThrowFacing;
            mRotation.mAngleY = gFacingAngleY[mFacing];
            s32 x;
            u8 facing;
            s32 halfOwnerVelocityX = ownerVelocity->x >> 1;
            if (mKindNumber == PROCESS_KIND_BOMBHEI || mKindNumber == PROCESS_KIND_JUMP_STEP) {
                facing = mFacing;
                x = gSlideVelocityXHighByFacing[facing];
            } else {
                facing = mFacing;
                x = gSlideVelocityXLowByFacing[facing];
            }
            if (facing == (u8) ((u32) (owner->mVelocity.x & 0x80000000) >> 31)) {
                x += halfOwnerVelocityX;
            }
            s32 targetVelocityX = mTargetVelocity.x;
            if (x < targetVelocityX) {
                s32 cappedVelocityX = (x > targetVelocityX) ? (targetVelocityX) : (x);
                x = cappedVelocityX;
            } else if (x > targetVelocityX) {
                s32 raisedVelocityX = (x < targetVelocityX) ? (targetVelocityX) : (x);
                x = raisedVelocityX;
            }
            s32 y = mThrowVelocityY;
            mVelocity.x = x;
            mVelocity.y = y;
            mVelocity.z = 0;
            if (RefreshSideContactAndIsCenterSolid()) {
                mCollider.RemoveFromColliderList();
                StartSoundId(SE_EMY_KAME_KERU, &mPos);
                AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, owner->mOwnerSlot);
                StartDefeatedFlight(0, 0x3000, -0x300, 0);
                AdvanceVisualsAfterMove();
                return TRUE;
            }
            if (!(mMainTileContact.mContactFlags & TILE_CONTACT_SIDE_RIGHT_MASK << mFacing)) {
                mPos.x += gSignByDirection[mFacing] * 0x6000;
            }
            mVerticalAcceleration = -0x300;
            mSlidesAfterThrow = 1;
        } else {
            mFacing = mThrowFacing;
            mRotation.mAngleY = gFacingAngleY[mFacing];
            s32 x;
            if (mKindNumber == PROCESS_KIND_BOMBHEI) {
                x = gSignByDirection[mFacing] * 0x600;
            } else {
                x = gSignByDirection[mFacing] * gThrowSpeedByKind[mThrowKind];
            }
            mVelocity.x = x;
            mVelocity.y = 0;
            mVelocity.z = 0;
            if (RefreshSideContactAndIsCenterSolid()) {
                mCollider.RemoveFromColliderList();
                StartSoundId(SE_EMY_KAME_KERU, &mPos);
                AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, owner->mOwnerSlot);
                StartDefeatedFlight(0, 0x3000, -0x300, 0);
                AdvanceVisualsAfterMove();
                return TRUE;
            }
            if (!(mMainTileContact.mContactFlags & TILE_CONTACT_SIDE_RIGHT_MASK << mFacing)) {
                mPos.x += gSignByDirection[mFacing] * 0x6000;
            }
            mPos.y += 0x2000;
            mVerticalAcceleration = -0x300;
            mSlidesAfterThrow = 0;
        }
        if (IsPushedIntoSurface()) {
            AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, owner->mOwnerSlot);
            BurstAndRequestEnd();
            return TRUE;
        }
        mTargetVelocity.x = gSignByDirection[mFacing] * 0x6000;
        mTargetVelocity.y = -0x4000;
        mTargetVelocity.z = 0;
        mThrowRequestBits &= ~REACTIVE_THROW_REQUEST_SLIDE_AFTER;
        mThrowRequestBits &= ~1;
        if (mThrowKind == REACTIVE_OBJECT_THROW_KIND_IN_PLACE) {
            mBehaviorState = BEHAVIOR_STATE_THROWN_IN_PLACE;
        } else if (mThrowKind == REACTIVE_OBJECT_THROW_KIND_KEEP_SPEED) {
            mBehaviorState = BEHAVIOR_STATE_THROWN_REVERSE_KEEP_SPEED;
        } else {
            mBehaviorState = BEHAVIOR_STATE_THROWN_REVERSE_HALF_SPEED;
        }
        mOwnerSlot = owner->mOwnerSlot;
        StartBeingThrown();
    }
    RefreshFallSlowdownAndAddRipple(-0x300);
    AdvanceVisualsAfterMove();
    return TRUE;
}

void ReactiveObject::StartBeingThrown() {
    mSlotContactBlockRemaining[mOwnerSlot] = 12;
    mCollider.mParams.mCategoryMask |= COLLIDER_CATEGORY_MASK_THROWN_OR_SLIDING;
    if (mSlidesAfterThrow != 0) {
        mCollider.mParams.mSecondCategory = COLLIDER_SECOND_CATEGORY_CARRIED_SLIDING;
        mCollider.mParams.mContactCallback = (ColliderContactFn) ResolveSlideOrThrownContact;
    }
}

void ReactiveObject::StopBeingThrown() {
    mCollider.mParams.mCategoryMask &= ~COLLIDER_CATEGORY_MASK_THROWN_OR_SLIDING;
    mCollider.mParams.mSecondCategory = 0;
    mCollider.mParams.mContactCallback = (ColliderContactFn) ResolveEnemyOrPlayerContact;
    mSpeedPerCall = 0;
    mTargetVelocity.x = 0;
    mFlags &= 0xfffe;
}

BOOL ReactiveObject::AdvanceThrownInPlaceState() {
    AdvanceVisualsAfterMove();
    return TRUE;
}

BOOL ReactiveObject::AdvanceThrownReverseKeepSpeedState() {
    BOOL hasLinkSessionKind = gLinkSessionKind != 0;
    if (hasLinkSessionKind) {
        Vector centerPos = ComputeVectorSum(mPos, mCenterOffset);
        if (IsSolidAtWrappedPosition(centerPos.x, centerPos.y)) {
            BurstAndRequestEnd();
            return TRUE;
        }
    }
    AdvanceVelocityY();
    AdvancePositionByAngle();
    RefreshSurfaceVelocity();
    mMainTileContact.RefreshContactFlags(mMainTileContact.mContactFlags);
    RefreshSideContactsByMove();
    if (IsPushedIntoSurface()) {
        AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
        BurstAndRequestEnd();
        return TRUE;
    }
    u32 contactFlags = mMainTileContact.mContactFlags;
    if (contactFlags & TILE_CONTACT_TOP_MASK) {
        if (mSlidesAfterThrow == 1 && (mFlags & REACTIVE_FLAG_CHECK_CENTER_SOLID)) {
            mBehaviorState = BEHAVIOR_STATE_SLIDE;
            AdvanceVisualsAfterMove();
            StopBeingThrown();
            StartSlide();
            return TRUE;
        }
        DecayVelocityOnGround(0x300, 0x800, 0x800);
        if (mVelocity.y == 0) {
            mBehaviorState = BEHAVIOR_STATE_NORMAL;
            mVelocity.x = 0;
            StopBeingThrown();
            mOwnerSlot = -1;
            AdvanceVisualsAfterMove();
            return TRUE;
        }
    } else if (contactFlags & TILE_CONTACT_UNDERSIDE_MASK) {
        mVelocity.y = -0xd00;
    }
    u8 facing = mFacing;
    if (mMainTileContact.mContactFlags & (TILE_CONTACT_SIDE_RIGHT_MASK << facing)) {
        mFacing = facing ^ 1;
        mVelocity.x = -mVelocity.x;
        mTargetVelocity.x = -mTargetVelocity.x;
        StartSoundId(SE_OBJ_KOURA, &mPos);
    }
    RefreshFallSlowdownAndAddRipple(-0x300);
    AdvanceVisualsAfterMove();
    RequestEndIfOutOfBounds((u32) ((mFlags & REACTIVE_FLAG_NO_BOUNDS_END) << 15) >> 16);
    return TRUE;
}

BOOL ReactiveObject::AdvanceThrownReverseHalfSpeedState() {
    AdvanceVelocityY();
    AdvancePositionByAngle();
    RefreshSurfaceVelocity();
    mMainTileContact.RefreshContactFlags(mMainTileContact.mContactFlags);
    RefreshSideContactsByMove();
    if (IsPushedIntoSurface()) {
        AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
        BurstAndRequestEnd();
        return TRUE;
    }
    u32 contactFlags = mMainTileContact.mContactFlags;
    if (contactFlags & TILE_CONTACT_TOP_MASK) {
        DecayVelocityOnGround(0x300, 0x800, 0x800);
        if (mVelocity.y == 0) {
            mBehaviorState = BEHAVIOR_STATE_NORMAL;
            mVelocity.x = 0;
            StopBeingThrown();
            mOwnerSlot = -1;
        }
    } else if (contactFlags & TILE_CONTACT_UNDERSIDE_MASK) {
        mVelocity.y = -0xd00;
    }
    if (mMainTileContact.mContactFlags & (TILE_CONTACT_SIDE_RIGHT_MASK << mFacing)) {
        s32 speedX = mVelocity.x;
        s32 speedMagnitude = speedX < 0 ? -speedX : speedX;
        mVelocity.x = -speedX;
        speedMagnitude >>= 1;
        if (speedMagnitude < 0x1000) {
            speedMagnitude = 0x1000;
        }
        if (mVelocity.x < 0) {
            mVelocity.x = -speedMagnitude;
        } else {
            mVelocity.x = speedMagnitude;
        }
    }
    RefreshFallSlowdownAndAddRipple(-0x300);
    AdvanceVisualsAfterMove();
    return TRUE;
}

void ReactiveObject::StartSlideFromStriker(SlotPlayer *striker) {
    SlotPlayer *strikerPlayer = striker;
    mOwnerSlot = striker->mOwnerSlot;
    if (strikerPlayer->mStompChainCount < SLOT_PLAYER_STATE_STOMP_CHAIN_LIMIT) {
        strikerPlayer->mStompChainCount++;
    }
    strikerPlayer->mStompJumpKind++;
    strikerPlayer->mStompJumpKind = strikerPlayer->mStompJumpKind % 4;
    if (strikerPlayer->mStompChainCount > SLOT_PLAYER_STATE_STOMP_CHAIN_CLAMP) {
        strikerPlayer->mStompChainCount = SLOT_PLAYER_STATE_STOMP_CHAIN_CLAMP;
    }
    AddScoreAtOffsetUnlessTwoSlots(strikerPlayer->mStompChainCount, 0, 0x18000, mOwnerSlot);
    {
        Vector emitterPos;
        s32 contactMidY = (mOwnContactPoint.mY + mOtherContactPoint.mY) >> 1;
        s32 contactMidX = (mOwnContactPoint.mX + mOtherContactPoint.mX) >> 1;
        emitterPos.x = contactMidX;
        emitterPos.y = contactMidY;
        emitterPos.z = 0x200000;
        CreateEmitterAt(0xd2, &emitterPos);
        CreateEmitterAt(0xd3, &emitterPos);
    }
    mFacing = IsLeftOfOther(striker);
    s32 strikerVelocityX = striker->mVelocity.x;
    s32 slideVelocityX = gSlideVelocityXLowByFacing[mFacing];
    if (mFacing == (u8) ((u32) (strikerVelocityX & 0x80000000) >> 31)) {
        slideVelocityX += strikerVelocityX >> 1;
    }
    mVelocity.x = slideVelocityX;
    StartSoundId(SE_EMY_KAME_KERU, &mPos);
    StartSlide();
    mBehaviorState = BEHAVIOR_STATE_SLIDE;
}

void ReactiveObject::StartSlide() {
    SlotPlayer *owner = GetObjectBySlot(mOwnerSlot);
    u32 probeY;
    mCollider.mDepthFilter = owner->mCollider.mDepthFilter;
    mMainTileContact.mDepthFilter = owner->mCollider.mDepthFilter;
    if (!(owner->mContactFlags & 1) && owner->mVelocity.y < 0) {
        PlaneVector probePos;
        s32 directionSign = gSignByDirection[(u8) ((u32) (mVelocity.x & 0x80000000) >> 31)];
        probeY = mPos.y + mCenterOffset.y;
        probePos.mX = mPos.x + mCenterOffset.x + directionSign * 0x10000;
        probePos.mY = probeY;
        if (IsSolidAtWrappedPosition(probePos.mX, probePos.mY)) {
            u32 centerXLowBits = mPos.x + mCenterOffset.x & 0xffff;
            if (centerXLowBits > 0x400 && centerXLowBits <= 0x8000) {
                s32 absVelocityX = mVelocity.x;
                if (absVelocityX < 0) {
                    absVelocityX = -absVelocityX;
                }
                if (absVelocityX < 0x2c00) {
                    mIsLimitedSlide = 1;
                }
            }
        }
    }
    if (mIsLimitedSlide != 0) {
        mSlideTravel = 0;
        mVelocity.x = gSlideVelocityXHighByFacing[mFacing];
        mSlotContactBlockRemaining[mOwnerSlot] = 5;
    } else {
        mSlotContactBlockRemaining[mOwnerSlot] = 16;
    }
    mCollider.mParams.mCategoryMask |= COLLIDER_CATEGORY_MASK_THROWN_OR_SLIDING;
    mCollider.mParams.mSecondCategory = COLLIDER_SECOND_CATEGORY_CARRIED_SLIDING;
    mCollider.mParams.mContactCallback = (ColliderContactFn) ResolveSlideOrThrownContact;
    mSpeedPerCall = 0x100;
    mVerticalAcceleration = -0x300;
    mTargetVelocity.x = mVelocity.x;
    mTargetVelocity.y = -0x4000;
    mTargetVelocity.z = 0;
}

void ReactiveObject::StopSlide() {
    if (mIsLimitedSlide != 0) {
        mVelocity.x = gLimitedSlideEndVelocityXByFacing[mFacing];
    } else {
        mChainCount = 0;
    }
    mCollider.mParams.mCategoryMask &= ~COLLIDER_CATEGORY_MASK_THROWN_OR_SLIDING;
    mCollider.mParams.mSecondCategory = 0;
    mCollider.mParams.mContactCallback = (ColliderContactFn) ResolveEnemyOrPlayerContact;
    mIsLimitedSlide = 0;
    mSpeedPerCall = 0;
    mTargetVelocity.x = 0;
    mTargetVelocity.y = -0x4000;
    mTargetVelocity.z = 0;
    mFlags &= 0xfffe;
    mBehaviorState = BEHAVIOR_STATE_NORMAL;
}

BOOL ReactiveObject::AdvanceSlideState() {
    SlotPlayer *owner = GetObjectBySlot(mOwnerSlot);
    mMainLineAttachment.mAttachFlags &= ~8;
    BOOL hasLinkSessionKind = gLinkSessionKind != 0;
    if (hasLinkSessionKind) {
        Vector centerPos = ComputeVectorSum(mPos, mCenterOffset);
        if (IsSolidAtWrappedPosition(centerPos.x, centerPos.y)) {
            BurstAndRequestEnd();
            return TRUE;
        }
    }
    AdvancePositionByAngle();
    RefreshSideContactsByMove();
    RefreshSurfaceVelocity();
    mMainTileContact.RefreshContactFlags(mMainTileContact.mContactFlags);
    if (IsPushedIntoSurface()) {
        AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
        BurstAndRequestEnd();
        return TRUE;
    }
    if (mIsLimitedSlide != 0) {
        mSlideTravel += mVelocity.x;
        s32 absSlideTravel = mSlideTravel;
        if (absSlideTravel < 0) {
            absSlideTravel = -absSlideTravel;
        }
        if (absSlideTravel > 0xc000) {
            mIsLimitedSlide = 0;
        } else if (owner->mContactFlags & 1) {
            mIsLimitedSlide = 0;
            mSlotContactBlockRemaining[mOwnerSlot] = 5;
        }
    }
    u32 contactFlags = mMainTileContact.mContactFlags;
    if (contactFlags & TILE_CONTACT_TOP_MASK) {
        mVelocity.y = -0xa00;
    } else if (contactFlags & TILE_CONTACT_UNDERSIDE_MASK) {
        mVelocity.y = -0xa00;
    }
    if (mMainTileContact.mContactFlags & (TILE_CONTACT_SIDE_RIGHT_MASK << mFacing)) {
        mFacing ^= 1;
        mVelocity.x = -mVelocity.x;
        mTargetVelocity.x = -mTargetVelocity.x;
        mVelocity.y -= 0xd00;
        StartSoundId(SE_OBJ_KOURA, &mPos);
    }
    RefreshFallSlowdownAndAddRipple(-0x300);
    if (mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) {
        ApproachTargetVelocityX();
    }
    AdvanceVelocityY();
    mRotation.mAngleY += gRotateYawPerCallByFacing[mFacing];
    AdvanceVisualsAfterMove();
    RequestEndIfOutOfBounds((u32) ((mFlags & REACTIVE_FLAG_NO_BOUNDS_END) << 15) >> 16);
    return TRUE;
}

s32 ReactiveObject::AdvanceOnExecute() {
    // PORT: returns, because the original leaves the result of the last call in r0.
    UpdateScalePulse();
    if (mBehaviorState == BEHAVIOR_STATE_NORMAL) {
        return AdvanceNormalState();
    } else if (mBehaviorState == BEHAVIOR_STATE_UNUSED) {
        return AdvanceUnusedState();
    } else if (mBehaviorState == BEHAVIOR_STATE_DEFEATED_FLIGHT) {
        return AdvanceDefeatedFlightState();
    } else if (mBehaviorState == BEHAVIOR_STATE_SOUND_STARTED_FLIGHT) {
        return AdvanceSoundStartedFlightState();
    } else if (mBehaviorState == BEHAVIOR_STATE_FLIP_CARRIED) {
        return AdvanceFlipCarriedState();
    } else if (mBehaviorState == BEHAVIOR_STATE_BEING_CARRIED) {
        return AdvanceBeingCarriedState();
    } else if (mBehaviorState == BEHAVIOR_STATE_THROWN_IN_PLACE) {
        return AdvanceThrownInPlaceState();
    } else if (mBehaviorState == BEHAVIOR_STATE_THROWN_REVERSE_KEEP_SPEED) {
        return AdvanceThrownReverseKeepSpeedState();
    } else if (mBehaviorState == BEHAVIOR_STATE_THROWN_REVERSE_HALF_SPEED) {
        return AdvanceThrownReverseHalfSpeedState();
    } else if (mBehaviorState == BEHAVIOR_STATE_SLIDE) {
        return AdvanceSlideState();
    } else {
        mBehaviorState = BEHAVIOR_STATE_NORMAL;
        return AdvanceNormalState();
    }
}

void CreateTimedBumpAndAddScore(s32 posX, s32 posY, u8 valueAtBit4, u32 unreadValue, u8 bumpKind, s8 slotIndex,
                                u16 breakVariant) {
    Vector bumpPos;
    bumpPos.x = posX;
    bumpPos.y = posY;
    bumpPos.z = 0;
    u32 startValues = (valueAtBit4 << 4) | (unreadValue << 8) | (((u32) bumpKind << 24) & 0x3000000) |
                      ((slotIndex & 3) << 16) | (breakVariant << 20);
    CreateWithStartValues(PROCESS_KIND_TIMED_BUMP, startValues, &bumpPos, NULL, NULL, NULL);
    if ((slotIndex & 3) != 3) {
        AddScore(slotIndex, 10);
    }
    StartSoundId(SE_OBJ_BLOCK_BREAK, &bumpPos);
}

void AddBreakTransientAndScore(s32 posX, s32 posY, u32 initValueLowBits, s32 unusedValue, u8 unusedBumpKind,
                               s8 slotIndex, u16 breakVariant) {
    Vector transientPos;
    transientPos.x = posX;
    transientPos.y = posY;
    transientPos.z = 0;
    transientPos.x += 0x8000;
    transientPos.y -= 0x10000;
    u32 initValue = initValueLowBits | (breakVariant << 8);
    if (slotIndex >= 0) {
        AddScore(slotIndex, 10);
    }
    if (slotIndex < 0) {
        slotIndex = 0;
    }
    AddTransientToPool(0x16, &transientPos, 0, 0, slotIndex, initValue);
    StartSoundId(SE_OBJ_BLOCK_BREAK, &transientPos);
}

u32 AddStrikeAtTile(s32 strikeX, s32 strikeY) {
    u8 i;
    u32 result;

    for (i = 0; i < 10; i++) {
        if (gTileStrikeEntries[i].mObjectId != 0 && strikeX == gTileStrikeEntries[i].mPosX &&
            strikeY == gTileStrikeEntries[i].mPosY) {
            CountdownTimer *timerObject = (CountdownTimer *) FindObjectById(gTileStrikeEntries[i].mObjectId);
            result = 0;
            if (timerObject != NULL) {
                if (timerObject->mTimer == 0) {
                    result = (gTileStrikeEntries[i].mCallCount & 0xff) | 0x8000;
                    timerObject->RequestEnd();
                }
            } else {
                result = 0x8000;
            }
            if (result == 0x8000) {
                gTileStrikeEntries[i].mObjectId = 0;
            }
            gTileStrikeEntries[i].mCallCount++;
            return result;
        }
    }
    Vector startPos;
    startPos.x = 0;
    startPos.y = 0;
    startPos.z = 0;
    for (i = 0; i < 10; i++) {
        if (gTileStrikeEntries[i].mObjectId == 0) {
            gTileStrikeEntries[i].mObjectId =
                CreateWithStartValues(PROCESS_KIND_COUNTDOWN_TIMER, 0, &startPos, NULL, NULL, NULL)->mId;
            gTileStrikeEntries[i].mPosX = strikeX;
            gTileStrikeEntries[i].mPosY = strikeY;
            gTileStrikeEntries[i].mCallCount = 1;
            return 0;
        }
    }
    return 0;
}

BOOL SlotPlayerState::ComputeStrikeSideFlag(s32 strikeX, s32 slotObjectX, s32 compareCode, u8 branchCode,
                                            u8 comparesPosition) {
    BOOL result;
    if (gWrapLevel == 1) {
        slotObjectX &= gWrapMask;
        strikeX &= gWrapMask;
    }
    result = FALSE;
    if (branchCode == 2) {
        if (compareCode == 1) {
            result = TRUE;
        } else if (compareCode == 3) {
            if (strikeX < slotObjectX) {
                result = TRUE;
            }
        }
    } else if (comparesPosition == 0) {
        return result;
    } else if (mPower == 0 && compareCode == 2) {
        if (strikeX < slotObjectX + gStrikeCompareOffsetXByFacing[mFacing]) {
            result = TRUE;
        }
    } else if (strikeX < slotObjectX) {
        result = TRUE;
    }
    return result;
}

static inline s32 IsOwnerSlotInvincible(SlotPlayerState *object) {
    if (gInvincibleTimers[object->mOwnerSlot] != 0) {
        return 1;
    }
    return 0;
}

BOOL ResolveTileStrike(u32 posX, s32 posY, u32 tileCode, s32 tableKind, u8 valueAtBit18, u8 skipsEarlyBreak, s8 slot,
                       u8 valueAtBit24) {
    u32 unwrappedPosX = posX;
    u32 strikeSideFlag;
    u32 strikeResultBits;
    u32 movementKindBits;
    u32 strikeKeptFlag;
    u32 bitsAt18;
    u32 bitsAt24;
    u32 originalTileCode;
    SlotPlayer *slotObject;
    Vector *slotObjectPos;
    BumpingBlock *createdObject;
    u16 tileValue;
    posX &= gWrapMask;
    if (slot == -1) {
        if (tableKind == 1 || tableKind == 2) {
            WriteTileAndBreakBlock(posX, posY, tileCode, tableKind, valueAtBit18, slot, valueAtBit24);
        }
        return FALSE;
    }
    Vector tilePos;
    strikeResultBits = 0;
    movementKindBits = strikeResultBits;
    strikeKeptFlag = strikeResultBits;
    bitsAt24 = (valueAtBit24 << 24) & 0x3000000;
    bitsAt18 = valueAtBit18 << 18;
    originalTileCode = tileCode;
    slotObject = GetObjectBySlot(slot);
    slotObjectPos = &slotObject->mPos;
    strikeSideFlag =
        slotObject->ComputeStrikeSideFlag(unwrappedPosX + 0x8000, slotObjectPos->x, valueAtBit18, valueAtBit24, 0);
    if (tableKind == 1) {
        tileValue = gStrikeTileValuesKind1[tileCode & 0x3f];
        tileCode = gStrikeObjectCodesKind1[tileCode & 0x3f];
        if ((tileCode == 15 || tileCode == 31) && skipsEarlyBreak == 0) {
            gTileMapView->WriteTileValueFromTable(posX >> 12, -(posY >> 12), 0, 0x39);
            if (tileCode == 15) {
                CreateTimedBumpAndAddScore(posX, posY, valueAtBit18, 0, valueAtBit24, slot, 0);
            } else {
                AddBreakTransientAndScore(posX, posY, valueAtBit18, 0, valueAtBit24, slot, 0);
            }
            return FALSE;
        }
        if (tileCode == 4) {
            strikeResultBits = AddStrikeAtTile(posX, posY);
            strikeKeptFlag = 1;
            if (strikeResultBits != 0) {
                if ((u8) strikeResultBits >= 10) {
                    strikeKeptFlag = 0;
                    tileCode = 8;
                }
                strikeResultBits = 0x8000;
            }
        }
    } else if (tableKind == 2) {
        gTileMapView->WriteTileValueFromTable(posX >> 12, -(posY >> 12), 0, 0);
        CreateTimedBumpAndAddScore(posX, posY, valueAtBit18, 1, valueAtBit24, slot, 0);
        return FALSE;
    } else {
        switch ((s32) tileCode & 0x3f) {
            case 16:
            case 17:
                movementKindBits = 0x100;
                tileCode &= 0x3f;
                tileValue = gStrikeTileValuesKind0[tileCode];
                tileCode = gStrikeObjectCodesKind0[tileCode];
                strikeSideFlag = slotObject->ComputeStrikeSideFlag((s32) unwrappedPosX + 0x8000, slotObjectPos->x,
                                                                   valueAtBit18, valueAtBit24, 1);
                break;
            default:
                tileValue = gStrikeTileValuesKind0[tileCode & 0x3f];
                tileCode = gStrikeObjectCodesKind0[tileCode & 0x3f];
                if (tileCode == 27) {
                    tileCode = IsOwnerSlotInvincible(slotObject) ? 1 : 2;
                }
                break;
        }
    }
    if (slotObject->mPower == SLOT_PLAYER_STATE_POWER_TINY && strikeKeptFlag == 0) {
        gTileMapView->WriteTileValueFromTable(posX >> 12, -(posY >> 12), 0x13, tileValue);
    } else {
        gTileMapView->WriteTileValueFromTable(posX >> 12, -(posY >> 12), 0, 0);
    }
    tilePos.x = posX;
    tilePos.y = posY;
    tilePos.z = 0;
    createdObject = CreateWithStartValuesAs<BumpingBlock>(PROCESS_KIND_CONTENT_BLOCK,
                                                          ((originalTileCode >= 0x30) ? 0x800000 : 0) |
                                                              ((tileCode & 31) | strikeSideFlag << 31 |
                                                               (tableKind & 7) << 5 | movementKindBits |
                                                               strikeResultBits | slot << 16 | bitsAt24 | bitsAt18),
                                                          &tilePos, NULL, NULL, NULL);
    if (createdObject != NULL) {
        createdObject->mStrikeTileValue = tileValue;
    }
    if (tileCode == 3 || tileCode == 15) {
        return FALSE;
    }
    return TRUE;
}

BOOL WriteTileAndBreakBlock(u32 posX, s32 posY, u32 tileCode, s32 tableKind, u8 valueAtBit4, s8 slotIndex,
                            u8 bumpKind) {
    u16 tileValue = 0;
    u16 breakVariant = 0;
    s32 k = 0;

    posX &= gWrapMask;
    if (slotIndex == -1) {
        slotIndex = 3;
    }
    if (tableKind == 1) {
        tileCode &= 0x3f;
        tileValue = gStrikeTileValuesKind1[tileCode];
    } else if (tableKind == 0) {
        tileValue = gStrikeTileValuesKind0[tileCode & 0x3f];
        breakVariant = 3;
    } else if (tableKind == 2) {
        u32 i = tileCode & 0x3f;
        tileValue = gBreakTileValuesKind2[i];
        breakVariant = gBreakVariantsKind2[i];
        if (i == 4) {
            k = 1;
        }
    }
    if (k == 0) {
        gTileMapView->WriteTileValueFromTable(posX >> 12, -(posY >> 12), 0, tileValue);
    } else {
        gTileMapView->WriteTileValueFromTable(posX >> 12, -(posY >> 12), 15, tileValue);
    }
    if (valueAtBit4 != 2) {
        AddBreakTransientAndScore(posX, posY, valueAtBit4, 1, bumpKind, slotIndex, breakVariant);
    } else {
        CreateTimedBumpAndAddScore(posX, posY, valueAtBit4, 1, bumpKind, slotIndex, breakVariant);
    }
    return TRUE;
}

void ClearTileCreateCoin(u32 posX, u32 posY, s32 slotIndex) {
    posX &= gWrapMask;
    if (slotIndex == -1) {
        slotIndex = 3;
    }
    posY &= -0x1000;
    gTileMapView->WriteTileValueFromTable((posX & -0x1000) >> 12, -((s32) posY >> 12), 0, 0);
    Vector coinPos;
    coinPos.x = posX & -0x1000;
    coinPos.y = posY;
    coinPos.z = 0;
    CreateWithStartValues(PROCESS_KIND_COIN, (((u8) slotIndex & 0xf) << 12) | 9, &coinPos, NULL, NULL, NULL);
}

Process *ReactiveObject::CreateContentObjectBySlotSide(Vector *position, u32 contentIndex, u32 slot, u32 startValues,
                                                       u8 flagValue, u8 hasFixedDepth) {
    Process *createdObject;
    s32 k;
    Vector *slotPositionPtr = &GetObjectBySlot(slot)->mPos;
    Vector slotPositionCopy = *slotPositionPtr;
    s32 deltaX;
    deltaX = slotPositionCopy.x - position->x;
    k = flagValue != 0 && deltaX > 0;
    u32 contentObjectCode = gContentObjectCodes[contentIndex];
    startValues = startValues | contentObjectCode | k << 31 | slot << 16;
    if (hasFixedDepth != 0) {
        startValues |= 0x1000;
    }
    createdObject = CreateWithStartValues(PROCESS_KIND_CONTENT_OBJECT, startValues, position, NULL, NULL, NULL);
    if (contentObjectCode == 2) {
        StartSoundId(SE_OBJ_GET_COIN, &mPos);
    } else if (contentObjectCode == 5) {
        StartSoundId(SE_OBJ_HUGE_KINO_APP, position);
    } else {
        StartSoundId(SE_OBJ_GOOD_ITEM_APPEAR, position);
    }
    return createdObject;
}

Process *ReactiveObject::CreateContentObjectWithSound(Vector *position, u32 contentIndex, u32 slot, u32 startValues,
                                                      u8 valueAtBit31) {
    Process *createdObject;
    u32 contentObjectCode = gContentObjectCodes[contentIndex];
    startValues = startValues | contentObjectCode | (valueAtBit31 << 31) | (slot << 16) | 0x1000;
    createdObject = CreateWithStartValues(PROCESS_KIND_CONTENT_OBJECT, startValues, position, NULL, NULL, NULL);
    if (contentObjectCode == 2) {
        StartSoundId(SE_OBJ_GET_COIN, &mPos);
    } else if (contentObjectCode == 5) {
        StartSoundId(SE_OBJ_HUGE_KINO_APP, position);
    } else {
        StartSoundId(SE_OBJ_GOOD_ITEM_APPEAR, position);
    }
    return createdObject;
}

void CreateFallingBlockOrPlatform(u32 posX, s32 posY, s32 tileCode) {
    u32 x = posX & gWrapMask;
    Vector spawnPos;
    spawnPos.x = x;
    spawnPos.y = posY;
    spawnPos.z = 0;
    if (tileCode == 0) {
        gTileMapView->WriteTileValueFromTable(x >> 12, -(posY >> 12), 0, 0);
        CreateWithStartValues(PROCESS_KIND_FALLING_BLOCK, 0, &spawnPos, NULL, NULL, NULL);
    } else {
        if (tileCode == 2) {
            spawnPos.x = x - 0x10000;
            spawnPos.y = posY;
        }
        gTileMapView->WriteTileValueFromTable((u32) spawnPos.x >> 12, -(spawnPos.y >> 12), 0, 0);
        gTileMapView->WriteTileValueFromTable((u32) (spawnPos.x + 0x10000) >> 12, -(spawnPos.y >> 12), 0, 0);
        CreateWithStartValues(PROCESS_KIND_FALLING_PLATFORM, 0, &spawnPos, NULL, NULL, NULL);
    }
}

void ReactiveObject::AddTransientAtOffsetToPool(s32 offsetX, s32 offsetY, u32 transientIndex) {
    Vector transientPos;
    transientPos.x = 0;
    transientPos.y = 0;
    transientPos.z = 0;
    transientPos.x = offsetX + mPos.x;
    transientPos.y = offsetY + mPos.y;
    AddTransientForSlotToPool(gOffsetTransientIds[transientIndex], &transientPos, -1);
}

static inline BOOL IsLinkSessionActive(void) {
    return gLinkSessionKind != 0;
}

void SlotPlayerState::RemoveCoinsCreateSecondPickupCoin(BOOL isLaunched, BOOL removesUpToThree) {
    u32 removedCoinCount;
    u8 ownerSlot;
    s32 collectedCoinCount;
    s32 remainingCoinCount;
    s32 facingBit;
    if (!IsLinkSessionActive()) {
        return;
    }
    ownerSlot = mOwnerSlot;
    removedCoinCount = 1;
    collectedCoinCount = GetCollectedCoinCount(ownerSlot);
    if (collectedCoinCount == 0) {
        return;
    }
    if (removesUpToThree != 0) {
        if (collectedCoinCount >= 3) {
            remainingCoinCount = collectedCoinCount - 3;
            removedCoinCount = 3;
        } else {
            removedCoinCount = collectedCoinCount;
            remainingCoinCount = 0;
        }
    } else {
        remainingCoinCount = collectedCoinCount - 1;
    }
    SetCollectedCoinCount(ownerSlot, remainingCoinCount);
    Vector coinPos;
    coinPos.x = mPos.x;
    coinPos.x &= gWrapMask;
    coinPos.y = mPos.y;
    coinPos.z = 0x80000;
    if (mPower == SLOT_PLAYER_STATE_POWER_TINY || mPower == 0) {
        coinPos.y -= 0x10000;
    }
    facingBit = (s64) mFacing << 31;
    CreateWithStartValues(PROCESS_KIND_SECOND_PICKUP_COIN,
                          facingBit | 2 | ((isLaunched != 0) ? (16) : (0)) | ownerSlot << 8 | removedCoinCount << 12,
                          &coinPos, NULL, NULL, NULL);
}

void CreateRandomViewTopObjectCreator(void) {
    u8 randomIndex;
    u16 courseTableValue;

    if (IsLinkSessionActive()) {
        return;
    }
    courseTableValue = gCourseTables[0].mRecord->mViewTopObjectCreatorMode;
    if (courseTableValue == 0) {
        randomIndex = ((AdvanceRandomAndSetCaller() & 0x7fff) * 3) >> 15;
        if (randomIndex == 2) {
            return;
        }
    } else if (courseTableValue == 1) {
        randomIndex = ((AdvanceRandomAndSetCaller() & 0x7fff) * 2) >> 15;
        if (randomIndex == 1) {
            return;
        }
    } else {
        return;
    }
    Vector creatorPos = GetCurrentSlotObject()->mPos;
    CreateWithStartValues(PROCESS_KIND_VIEW_TOP_OBJECT_CREATOR, ((randomIndex & 3) << 24) | 0x10000000, &creatorPos,
                          NULL, NULL, NULL);
}

ReactiveObject::ReactiveObject() {
    mGroup = WORLD_OBJECT_GROUP_REACTIVE_OBJECT;
    mGroupMask = (1 << mGroup) | 0x80;
    mGroupMask |= 0x20;
    mUnk_2d0 = 0;
    mUnk_3e7 = -1;
    mPendingReactions = 0x107;
    mVerticalAcceleration = -0x300;
    mTargetVelocity.x = 0;
    mTargetVelocity.y = -0x4000;
    mTargetVelocity.z = 0;
    mEntryFlagsPointer = NULL;
    mScalePulse = 0x1000;
    mEndBoundsSize.mX = 0;
    mEndBoundsSize.mY = 0;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0;
    mViewBoundsSize.mX = 0;
    mViewBoundsSize.mY = 0;
    mSurfaceVelocity.x = 0;
    mSurfaceVelocity.y = 0;
    mSurfaceVelocity.z = 0;
    mUnk_2ca = 0;
    mSlotContactBlockRemaining[0] = 0;
    mSlotContactBlockRemaining[1] = 0;
    mReflectTimer = 0;
    mSpinByFacing = 0;
    mUnk_3ea = 0;
    mDefeated = 0;
    mUnk_3eb = 0;
    mUnk_358 = 0;
    mStompReachIndex = 0;
    mUnk_2c4 = 0;
    mStompSoundId = 110;
    mContainingRectId = GetContainingRectId(&mPos);
    mUnk_3ed = 0;
    mIsExecuteHoldLatched = 0;
    mOwnerSlot = -1;
    mUnk_3df = 0;
    mHasFallSlowdownEnded = 0;
    mScoreKind = 0;
    mRippleAmplitudeIndex = 1;
    mIsLimitedSlide = 0;
}

BOOL ReactiveObject::TryPassExecuteGate() {
    u32 secondKnockUpBits;
    u32 endOnEventBit;
    u32 pendingReactions;
    u32 topContact;
    u32 globalReactionFlags;
    u32 firstKnockUpBits;
    u32 nudgeKindBits;

    if (!ColliderObject::TryPassExecuteGate() ||
        ((gIsExecuteHoldActive | mIsExecuteHoldLatched) && mIsExecuteHoldSkipped == 0)) {
        return FALSE;
    }
    if (deluxe_frozen(this)) return FALSE;  // PORT: Deluxe mode
    topContact = mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK;
    pendingReactions = mPendingReactions;
    firstKnockUpBits = pendingReactions & 10;
    if (topContact == 0) {
        firstKnockUpBits &= ~6;
    }
    secondKnockUpBits = pendingReactions & 20;
    endOnEventBit = pendingReactions & PENDING_REACTION_END_ON_EVENT;
    globalReactionFlags = gGlobalReactionFlags;
    if (((globalReactionFlags & firstKnockUpBits) && ((1 << mContainingRectId) & gKnockUpRectMasks[0])) ||
        ((globalReactionFlags & secondKnockUpBits) && ((1 << mContainingRectId) & gKnockUpRectMasks[1]))) {
        StartKnockedUpward();
    } else if ((globalReactionFlags & 0x100) && mDefeated == 0) {
        if (globalReactionFlags & endOnEventBit) {
            mPendingReactions &= ~PENDING_REACTION_END_ON_EVENT;
            RequestEndOnEvent(GetObjectBySlot(gSharedSlotIndex));
        } else {
            if (mHazardTimer != 0) {
                mHazardTimer--;
            }
            if (mFirstTimer != 0) {
                mFirstTimer--;
            }
            if (mSecondTimer != 0) {
                mSecondTimer--;
            }
            if (gPostStompTimer != 0) {
                gPostStompTimer--;
            }
            if (mSlotContactBlockRemaining[0] != 0) {
                mSlotContactBlockRemaining[0]--;
            }
            if (mSlotContactBlockRemaining[1] != 0) {
                mSlotContactBlockRemaining[1]--;
            }
            mIsExecuteHoldLatched = 1;
        }
    } else if (pendingReactions & PENDING_REACTION_ENEMY_CONTACT) {
        mPendingReactions &= ~PENDING_REACTION_ENEMY_CONTACT;
        ReactToEnemyContact();
    } else if (pendingReactions & PENDING_REACTION_PROJECTILE) {
        mPendingReactions &= ~PENDING_REACTION_PROJECTILE;
        if (deluxe_freeze(this)) return FALSE;  // PORT: Deluxe mode
        ReactToProjectile();
    } else if (pendingReactions & PENDING_REACTION_HAZARD) {
        mPendingReactions &= ~PENDING_REACTION_HAZARD;
        ReactToHazard();
    } else if (pendingReactions & PENDING_REACTION_PLAYER_ATTACK) {
        mPendingReactions &= ~PENDING_REACTION_PLAYER_ATTACK;
        ReactToPlayerAttack();
    } else if (pendingReactions & PENDING_REACTION_MOVING_PLAYER) {
        mPendingReactions &= ~PENDING_REACTION_MOVING_PLAYER;
        ReactToMovingPlayer();
    } else if (pendingReactions & PENDING_REACTION_GIANT_CONTACT) {
        mPendingReactions &= ~PENDING_REACTION_GIANT_CONTACT;
        ReactToGiantContact();
    } else if (pendingReactions & PENDING_REACTION_STOMP) {
        mPendingReactions &= ~PENDING_REACTION_STOMP;
        ReactToStomp();
    } else if (pendingReactions & PENDING_REACTION_GROUND_POUND_DIVE) {
        mPendingReactions &= ~PENDING_REACTION_GROUND_POUND_DIVE;
        ReactToGroundPoundDive();
    } else if (pendingReactions & PENDING_REACTION_BLUE_SHELL_SLIDE) {
        mPendingReactions &= ~PENDING_REACTION_BLUE_SHELL_SLIDE;
        ReactToBlueShellSlide();
    } else if (pendingReactions & PENDING_REACTION_SPIN_JUMP_CONTACT) {
        mPendingReactions &= ~PENDING_REACTION_SPIN_JUMP_CONTACT;
        ReactToSpinJumpContact();
    } else if (pendingReactions & PENDING_REACTION_NET_ATTACK_CONTACT) {
        mPendingReactions &= ~PENDING_REACTION_NET_ATTACK_CONTACT;
        ReactToNetAttackContact();
    } else {
        if (topContact != 0 && (gNudgeRectMask & (1 << mContainingRectId))) {
            nudgeKindBits = gNudgeKindBits;
            if ((u8) (nudgeKindBits & REACTIVE_OBJECT_NUDGE_KIND_LIGHT)) {
                NudgeUpLight();
            } else if ((u8) (nudgeKindBits & REACTIVE_OBJECT_NUDGE_KIND_HEAVY)) {
                NudgeUpHeavy();
            }
        }
        if (mHazardTimer != 0) {
            mHazardTimer--;
        }
        if (mFirstTimer != 0) {
            mFirstTimer--;
        }
        if (mSecondTimer != 0) {
            mSecondTimer--;
        }
        if (mSlotContactBlockRemaining[0] != 0) {
            mSlotContactBlockRemaining[0]--;
        }
        if (mSlotContactBlockRemaining[1] != 0) {
            mSlotContactBlockRemaining[1]--;
        }
    }
    return mEndRequested == 0;
}

void ReactiveObject::ProcessExecuteResult(s32 result) {
    if ((u8) (gExecuteBlockedMask & 0xa6) == 0) {
        mPushedSideBits = 0;
    }
    ColliderObject::ProcessExecuteResult(result);
}

s32 ReactiveObject::TryPassDrawGate() {
    if (this->WorldObject::TryPassDrawGate() == 0) {
        return FALSE;
    }
    return IsOutsideView() == 0;
}

void ClearCoinPositions(void) {
    u16 i;
    for (i = 0; i < 32; i++) {
        gCoinPositions[i].mPosX = 0;
        gCoinPositions[i].mPosY = 0;
        gCoinPositions[i].mSortKey = 0;
    }
}

void ClearCoinPositionsWrapper(void) {
    ClearCoinPositions();
}

void ReactiveObject::AdvanceVisualsAfterMove() {}

s32 ReactiveObject::ReactToHazard() {
    mCollider.RemoveFromColliderList();
    mTargetVelocity.y = -0x4000;
    StartSoundId(SE_EMY_KAME_KERU, &mPos);
    mFacing = mHazardSide;
    StartDefeatedFlight(gSideVelocityX[mFacing], 0x3000, -0x300, 0);
}

void ReactiveObject::ReactToEnemyContact() {
    mFacing = mContactSide;
    mCollider.RemoveFromColliderList();
    mTargetVelocity.y = -0x4000;
    StartDefeatedFlight(gSideVelocityX[mFacing], 0x3000, -0x300, 0);
}

void ReactiveObject::ReactToProjectile() {
    mFacing = mContactSide;
    mCollider.RemoveFromColliderList();
    CreateCoinAtCenter();
    if (mScoreKind == 0) {
        AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
    } else if (mScoreKind == 1) {
        AddScoreAtOffsetUnlessTwoSlots(4, 0, 0x18000, mOwnerSlot);
    }
    StartSoundId(SE_EMY_KAME_KERU, &mPos);
    mTargetVelocity.y = -0x4000;
    StartDefeatedFlight(gSideVelocityX[mFacing], 0x3000, -0x300, 0);
}

BOOL ReactiveObject::TryRequestPlayerAttack(WorldObject *other) {
    if (mFlags & REACTIVE_FLAG_BLOCK_PLAYER_ATTACK) {
        return FALSE;
    }
    s32 difference = (mPos.x + mCenterOffset.x) - (other->mPos.x + other->mCenterOffset.x);
    mOwnerSlot = other->mOwnerSlot;
    mContactSide = (u32) (difference & 0x80000000) >> 31;
    mPendingReactions |= PENDING_REACTION_PLAYER_ATTACK;
    return TRUE;
}

BOOL ReactiveObject::TryRequestMovingPlayer(SlotPlayer *other) {
    if (mFlags & REACTIVE_FLAG_BLOCK_MOVING_PLAYER) {
        return FALSE;
    }
    s32 difference = (mPos.x + mCenterOffset.x) - (other->mPos.x + other->mCenterOffset.x);
    mOwnerSlot = other->mOwnerSlot;
    mContactSide = (u32) (difference & 0x80000000) >> 31;
    mPendingReactions |= PENDING_REACTION_MOVING_PLAYER;
    return TRUE;
}

BOOL ReactiveObject::TryRequestNetAttackContact(SlotPlayer *other) {
    if (!(mFlags & 0x800)) {
        return FALSE;
    }
    s32 difference = (mPos.x + mCenterOffset.x) - (other->mPos.x + other->mCenterOffset.x);
    mOwnerSlot = other->mOwnerSlot;
    mContactSide = (u32) (difference & 0x80000000) >> 31;
    mPendingReactions |= PENDING_REACTION_NET_ATTACK_CONTACT;
    return TRUE;
}

void ReactiveObject::CreateCoinAtCenter() {
    Vector centerPos = ComputeVectorSum(mPos, mCenterOffset);
    centerPos.x &= gWrapMask;
    ReactiveObject *coin = (ReactiveObject *) CreateWithStartValues(PROCESS_KIND_COIN, 5, &centerPos, NULL, NULL, NULL);
    if (coin != NULL) {
        coin->mPos.x -= 0x8000;
    }
}

void ReactiveObject::ReactToPlayerAttack() {
    SlotPlayer *owner = GetObjectBySlot(mOwnerSlot);
    if (owner->mAttackChainCount < SLOT_PLAYER_STATE_ATTACK_CHAIN_LIMIT) {
        owner->mAttackChainCount++;
    }
    if (owner->mAttackChainCount > SLOT_PLAYER_STATE_ATTACK_CHAIN_CLAMP) {
        owner->mAttackChainCount = SLOT_PLAYER_STATE_ATTACK_CHAIN_CLAMP;
    }
    s32 attackChainCount = owner->mAttackChainCount;
    if (mScoreKind == 0) {
        AddScoreAtOffsetUnlessTwoSlots(attackChainCount, 0, 0x18000, mOwnerSlot);
    } else if (mScoreKind == 1) {
        AddScoreAtOffset(attackChainCount, 0, 0x18000, mOwnerSlot);
    }
    mFacing = mContactSide;
    mCollider.RemoveFromColliderList();
    if (owner->mAttackChainCount < SLOT_PLAYER_STATE_ATTACK_CHAIN_CLAMP) {
        StartSoundId(attackChainCount + 0x70, &mPos);
    } else {
        StartSoundId(SE_EMY_KAME_HIT_7, &mPos);
    }
    mTargetVelocity.y = -0x4000;
    StartDefeatedFlight(gSideVelocityX[mFacing], 0x3000, -0x300, 0);
}

void ReactiveObject::ReactToMovingPlayer() {
    SlotPlayer *owner = GetObjectBySlot(mOwnerSlot);
    if (owner->mSlipChainCount < SLOT_PLAYER_STATE_SLIP_CHAIN_LIMIT) {
        owner->mSlipChainCount++;
    }
    if (owner->mSlipChainCount > SLOT_PLAYER_STATE_SLIP_CHAIN_CLAMP) {
        owner->mSlipChainCount = SLOT_PLAYER_STATE_SLIP_CHAIN_CLAMP;
    }
    s32 slipChainCount = owner->mSlipChainCount;
    if (mScoreKind == 0) {
        AddScoreAtOffsetUnlessTwoSlots(slipChainCount, 0, 0x18000, mOwnerSlot);
    } else if (mScoreKind == 1) {
        AddScoreAtOffset(slipChainCount, 0, 0x18000, mOwnerSlot);
    }
    mFacing = mContactSide;
    mCollider.RemoveFromColliderList();
    if (owner->mSlipChainCount < SLOT_PLAYER_STATE_SLIP_CHAIN_CLAMP) {
        StartSoundId(slipChainCount + 0x70, &mPos);
    } else {
        StartSoundId(SE_EMY_KAME_HIT_7, &mPos);
    }
    mTargetVelocity.y = -0x4000;
    StartDefeatedFlight(gSideVelocityX[mFacing], 0x3000, -0x300, 0);
}

BOOL ReactiveObject::TryRequestGiantContact(WorldObject *other) {
    if (mFlags & REACTIVE_FLAG_BLOCK_GIANT_CONTACT) {
        return FALSE;
    }
    s32 difference = (mPos.x + mCenterOffset.x) - (other->mPos.x + other->mCenterOffset.x);
    mOwnerSlot = other->mOwnerSlot;
    mContactSide = (u32) (difference & 0x80000000) >> 31;
    mPendingReactions |= PENDING_REACTION_GIANT_CONTACT;
    return TRUE;
}

void ReactiveObject::ReactToGiantContact() {
    SlotPlayer *owner = GetObjectBySlot(mOwnerSlot);
    if (mScoreKind == 0) {
        AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
    } else if (mScoreKind == 1) {
        AddScoreAtOffsetUnlessTwoSlots(4, 0, 0x18000, mOwnerSlot);
    }
    AddGaugeValueClamped(mOwnerSlot, 10);
    mCollider.RemoveFromColliderList();
    mFacing = mContactSide;
    s32 flightVelocityX = (owner->mVelocity.x - mVelocity.x) + (gSignByDirection[mFacing] << 12);
    if (flightVelocityX > 0x6000) {
        flightVelocityX = 0x6000;
    } else if (flightVelocityX < -0x6000) {
        flightVelocityX = -0x6000;
    }
    {
        s32 ownContactY = mOwnContactPoint.mY;
        s32 ownContactX = mOwnContactPoint.mX;
        Vector emitterPos;
        emitterPos.x = ownContactX;
        emitterPos.y = ownContactY;
        emitterPos.z = 0x200000;
        CreateEmitterAt(0x86, &emitterPos);
    }
    StartDefeatedFlightWithSound(flightVelocityX, 0x3000, -0x300);
}

BOOL ReactiveObject::TryRecordContactFromPlayer(SlotPlayer *other) {
    if (mFlags & 0x40) {
        return FALSE;
    }
    s32 difference = (mPos.x + mCenterOffset.x) - (other->mPos.x + other->mCenterOffset.x);
    mOwnerSlot = other->mOwnerSlot;
    mContactSide = (u32) (difference & 0x80000000) >> 31;
    return TRUE;
}

void ReactiveObject::ReactToRecordedContact() {
    GetObjectBySlot(mOwnerSlot);
    if (mScoreKind == 0) {
        AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
    } else if (mScoreKind == 1) {
        AddScoreAtOffsetUnlessTwoSlots(4, 0, 0x18000, mOwnerSlot);
    }
    mCollider.RemoveFromColliderList();
    mFacing = mContactSide;
    {
        s32 ownContactY = mOwnContactPoint.mY;
        s32 ownContactX = mOwnContactPoint.mX;
        Vector emitterPos;
        emitterPos.x = ownContactX;
        emitterPos.y = ownContactY;
        emitterPos.z = 0x200000;
        CreateEmitterAt(0x86, &emitterPos);
    }
    StartDefeatedFlightWithSound(gDefeatedFlightVelocityXByFacing[mFacing], 0x4000, 0);
}

BOOL ReactiveObject::TryRequestSpinJumpContact(WorldObject *other) {
    if (!(mFlags & 0x1000)) {
        return FALSE;
    }
    s32 difference = (mPos.x + mCenterOffset.x) - (other->mPos.x + other->mCenterOffset.x);
    mOwnerSlot = other->mOwnerSlot;
    mContactSide = (u32) (difference & 0x80000000) >> 31;
    mPendingReactions |= PENDING_REACTION_SPIN_JUMP_CONTACT;
    return TRUE;
}

void ReactiveObject::ReactToSpinJumpContact() {
    GetObjectBySlot(mOwnerSlot);
    if (mScoreKind == 0) {
        AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
    } else if (mScoreKind == 1) {
        AddScoreAtOffsetUnlessTwoSlots(4, 0, 0x18000, mOwnerSlot);
    }
    mCollider.RemoveFromColliderList();
    mFacing = mContactSide;
    StartSoundId(SE_EMY_KAME_KERU, &mPos);
    mTargetVelocity.y = -0x4000;
    StartDefeatedFlight(gSideVelocityX[mFacing], 0x3000, -0x300, 0);
}

void ReactiveObject::RequestStomp(ColliderObject *other) {
    s32 difference = (mPos.x + mCenterOffset.x) - (other->mPos.x + other->mCenterOffset.x);
    mOwnerSlot = other->mOwnerSlot;
    mContactSide = (u32) (difference & 0x80000000) >> 31;
    mPendingReactions |= PENDING_REACTION_STOMP;
}

void ReactiveObject::ReactToStomp() {}

void ReactiveObject::ReactToGroundPoundDive() {
    SlotPlayer *owner = GetObjectBySlot(mOwnerSlot);
    Vector centerPos = ComputeVectorSum(mPos, mCenterOffset);
    u32 contactMidY;
    mDefeated = 1;
    mCollider.RemoveFromColliderList();
    for (s32 i = 0; i < GetSlotCount(); i++) {
        SlotPlayer *slotPlayer = GetObjectBySlot(i);
        if (slotPlayer != NULL && slotPlayer->mLinkedObject == this) {
            TryUnlinkObject(slotPlayer, this);
        }
    }

    if (owner->mStompChainCount < SLOT_PLAYER_STATE_STOMP_CHAIN_LIMIT) {
        owner->mStompChainCount++;
    }
    owner->mStompJumpKind++;
    owner->mStompJumpKind = owner->mStompJumpKind % 4;
    if (owner->mStompChainCount > SLOT_PLAYER_STATE_STOMP_CHAIN_CLAMP) {
        owner->mStompChainCount = SLOT_PLAYER_STATE_STOMP_CHAIN_CLAMP;
    }
    if (mScoreKind == 0) {
        AddScoreAtOffsetUnlessTwoSlots(owner->mStompChainCount, 0, 0x18000, mOwnerSlot);
    } else if (mScoreKind == 1) {
        AddScoreAtOffset(owner->mStompChainCount, 0, 0x18000, mOwnerSlot);
    }
    {
        Vector emitterPos;
        s32 ownContactY = mOwnContactPoint.mY;
        s32 otherContactY = mOtherContactPoint.mY;
        s32 i = mOwnContactPoint.mX;
        s32 j = mOtherContactPoint.mX;
        contactMidY = ownContactY + otherContactY >> 1;
        emitterPos.x = i + j >> 1;
        emitterPos.y = contactMidY;
        emitterPos.z = 0x200000;
        CreateEmitterAt(0xba, &emitterPos);
        CreateEmitterAt(0xbb, &emitterPos);
        CreateEmitterAt(0xbc, &emitterPos);
    }
    StartSoundId(SE_EMY_KAME_KERU, &centerPos);
    RequestEndAndAdjustEntry(1);
}

void ReactiveObject::BurstAndRequestEnd() {
    s32 slot;
    SlotPlayer *slotPlayer;
    Vector &centerOffset = mCenterOffset;
    Vector burstPos = mPos;
    mCollider.RemoveFromColliderList();
    mDefeated = 1;
    for (slot = 0; slot < GetSlotCount(); slot++) {
        slotPlayer = GetObjectBySlot(slot);
        if (slotPlayer != NULL && slotPlayer->mLinkedObject == this) {
            TryUnlinkObject(slotPlayer, this);
        }
    }
    burstPos += centerOffset;
    CreateEmitters121And122At(burstPos);
    StartSoundId(SE_EMY_KAME_KERU, &burstPos);
    RequestEndAndAdjustEntry(1);
}

BOOL ReactiveObject::TryRequestBlueShellSlide(WorldObject *other) {
    if (mFlags & REACTIVE_FLAG_BLOCK_BLUE_SHELL_SLIDE) {
        return FALSE;
    }
    s32 difference = (mPos.x + mCenterOffset.x) - (other->mPos.x + other->mCenterOffset.x);
    mOwnerSlot = other->mOwnerSlot;
    mContactSide = (u32) (difference & 0x80000000) >> 31;
    mPendingReactions |= PENDING_REACTION_BLUE_SHELL_SLIDE;
    return TRUE;
}

void ReactiveObject::ReactToBlueShellSlide() {
    GetObjectBySlot(mOwnerSlot);
    mCollider.RemoveFromColliderList();
    mFacing = mContactSide;
    if (mScoreKind == 0) {
        AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
    } else if (mScoreKind == 1) {
        AddScoreAtOffsetUnlessTwoSlots(4, 0, 0x18000, mOwnerSlot);
    }
    StartSoundId(SE_EMY_KAME_KERU, &mPos);
    mTargetVelocity.y = -0x4000;
    StartDefeatedFlight(gSideVelocityX[mFacing], 0x3000, -0x300, 0);
}

void ReactiveObject::ReactToNetAttackContact() {
    SlotPlayer *owner = GetObjectBySlot(mOwnerSlot);
    mCollider.RemoveFromColliderList();
    mFacing = mContactSide;
    if (owner->mNetAttackChainCount < SLOT_PLAYER_STATE_NET_ATTACK_CHAIN_LIMIT) {
        owner->mNetAttackChainCount++;
    }
    if (owner->mNetAttackChainCount > SLOT_PLAYER_STATE_NET_ATTACK_CHAIN_CLAMP) {
        owner->mNetAttackChainCount = SLOT_PLAYER_STATE_NET_ATTACK_CHAIN_CLAMP;
    }
    u32 netAttackChainCount = owner->mNetAttackChainCount;
    if (mScoreKind == 0) {
        AddScoreAtOffsetUnlessTwoSlots(netAttackChainCount, 0, 0x18000, mOwnerSlot);
    } else if (mScoreKind == 1) {
        AddScoreAtOffset(netAttackChainCount, 0, 0x18000, mOwnerSlot);
    }
    if (netAttackChainCount < 8) {
        StartSoundId(netAttackChainCount + 0x70, &mPos);
    } else {
        StartSoundId(SE_EMY_KAME_HIT_7, &mPos);
    }
    mTargetVelocity.y = -0x4000;
    StartDefeatedFlight(gSideVelocityX[mFacing] >> 1, 0x6000, -0x600, 0);
}

void ReactiveObject::NudgeUpLight() {
    mVelocity.y = 0x2000;
}

void ReactiveObject::NudgeUpHeavy() {}

void ReactiveObject::StartDefeatedFlight(s32 velocityX, s32 velocityY, s32 verticalAcceleration, u8 unreadValue) {
    for (s32 i = 0; i < GetSlotCount(); i++) {
        SlotPlayer *slotPlayer = GetObjectBySlot(i);
        if (slotPlayer != NULL && slotPlayer->mLinkedObject == this) {
            TryUnlinkObject(slotPlayer, this);
        }
    }
    if (mDepthIndex != 0) {
        mRotation.mAngleY = 0;
        mPos.z = -0x180000;
    } else {
        mRotation.mAngleY = gFacingAngleY[mFacing] << 1;
        mPos.z = 0x180000;
    }
    mUnk_3e3 = unreadValue;
    mUnk_3ea = 0;
    mDefeated = 1;
    mVerticalAcceleration = verticalAcceleration;
    mWasFallSlowedAtDefeat = mFallSlowed;
    mVelocity.x = velocityX;
    mVelocity.y = velocityY;
    mVelocity.z = 0;
    mTargetVelocity.y = -0x4000;
    mMainTileContact.mContactFlags = 0;
    mBehaviorState = BEHAVIOR_STATE_DEFEATED_FLIGHT;
}

void ReactiveObject::StartDefeatedFlightWithSound(s32 velocityX, s32 velocityY, s32 verticalAcceleration) {
    StartDefeatedFlight(velocityX, velocityY, verticalAcceleration, 0);
    mBehaviorState = BEHAVIOR_STATE_SOUND_STARTED_FLIGHT;
    StartSoundId(SE_PLY_STAR_ATTACK, &mPos);
}

BOOL ReactiveObject::func_v34() {
    mCollider.mParams.mSecondCategory = COLLIDER_SECOND_CATEGORY_CARRIED_SLIDING;
    mCollider.mParams.mCategoryMask = COLLIDER_CATEGORY_MASK_CARRIED | 0x13;
    return FALSE;
}

static inline void AddVectorPointersInPlace(Vector *vector, Vec3 *addend) {
    VEC_Add(vector, addend, vector);
}

void ReactiveObject::AdvancePositionByAngle() {
    Vector step;
    s32 velocityX = mVelocity.x;
    s32 absVelocityX = velocityX < 0 ? -velocityX : velocityX;
    u16 slopeDirectionAngle = mMainTileContact.GetSlopeDirectionAngle((u32) (velocityX & 0x80000000) >> 31);
    if (mUnk_3ea != 0) {
        step.x = 0;
        step.y = 0;
        step.z = 0;
    } else {
        s32 tableIndex = (slopeDirectionAngle >> 4) << 1;
        s32 nextTableValue = FX_SinCosTable_[tableIndex + 1];
        s32 tableValue = FX_SinCosTable_[tableIndex];
        step.x = MUL_FIXED12_ROUNDED(absVelocityX, nextTableValue);
        step.y = mVelocity.y + MUL_FIXED12_ROUNDED(absVelocityX, tableValue);
        step.z = mVelocity.z;
        if (mFallSlowed != 0) {
            step.x = step.x >> 1;
        }
    }
    AddVectorPointersInPlace(&step, &mSurfaceVelocity);
    AddVectorPointersInPlace(&mPos, &step);
}

void ReactiveObject::RefreshFallSlowdownAndAddRipple(s32 normalAcceleration) {
    RefreshFallSlowdownOrEnd(&mPos, normalAcceleration);
    if (mFlags & REACTIVE_FLAG_ADD_RIPPLE) {
        AddCrossingRippleAndEmitters(mPos, &mPrevPos, mRippleAmplitudeIndex, TRUE);
    }
}

void ReactiveObject::RefreshFallSlowdownOrEnd(Vector *position, s32 normalAcceleration) {
    if (TryCreateEmittersAtEndPos(position)) {
        BurstAndRequestEnd();
        return;
    }
    if (mHasFallSlowdownEnded != 0) {
        return;
    }
    mFallSlowed = RefreshFallSlowdown(position, normalAcceleration);
    if (mDefeated == 0) {
        return;
    }
    if (mWasFallSlowedAtDefeat == 0) {
        return;
    }
    if (mFallSlowed == 0) {
        mHasFallSlowdownEnded = 1;
    }
}

BOOL ReactiveObject::RefreshFallSlowdown(Vector *position, s32 normalAcceleration) {
    if (IsInFlaggedTileOrBelowLimit(position->x, position->y, NULL, -1)) {
        mVerticalAcceleration = -0x100;
        if (mTargetVelocity.y < -0x1000) {
            mTargetVelocity.y = -0x1000;
        } else if (mTargetVelocity.y > 0x1800) {
            mTargetVelocity.y = 0x1800;
        }
        if (mVerticalTarget < -0x1000) {
            mVerticalTarget = -0x1000;
        } else if (mVerticalTarget > 0x1800) {
            mVerticalTarget = 0x1800;
        }
        if (mVelocity.y < -0x1000) {
            mVelocity.y = -0x1000;
        } else if (mVelocity.y > 0x1800) {
            mVelocity.y = 0x1800;
        }
        return TRUE;
    }
    mVerticalAcceleration = normalAcceleration;
    mTargetVelocity.y = -0x4000;
    mVerticalTarget = -0x4000;
    return FALSE;
}

s32 AddCrossingRippleAndEmitters(Vector &pos, Vector *prevPos, s32 rippleAmplitudeIndex, BOOL startSpraySound) {
    s32 prevSurfaceHeight = gPrevSurfaceHeights[gCurrentSlot];
    s32 surfaceHeight = gSurfaceHeights[gCurrentSlot];
    s32 prevY = prevPos->y;
    if ((prevY <= prevSurfaceHeight && surfaceHeight < pos.y) ||
        (pos.y < surfaceHeight && prevSurfaceHeight <= prevY)) {
        AddSurfaceRipple(pos.x, rippleAmplitudeIndex);
        Vector sprayPos;
        s32 posZ = pos.z;
        s32 i = pos.x;
        sprayPos.x = i;
        sprayPos.y = surfaceHeight;
        sprayPos.z = posZ;
        u8 emitterKind = gSurfaceInitValueBySlot[gCurrentSlot];
        if (emitterKind == 4) {
            sprayPos.y = surfaceHeight + 0x8000;
            CreateEmitters163And164At(sprayPos);
            if (startSpraySound) {
                StartSoundId(SE_OBJ_SPRAY, &pos);
            }
            return 4;
        }
        if (emitterKind == 2) {
            CreateEmitters161And162At(pos);
            return 2;
        }
        CreateEmitters165And166At(sprayPos);
        if (startSpraySound) {
            StartSoundId(SE_OBJ_SPRAY, &pos);
        }
        return 1;
    }
    return 0;
}

void InitFogAndClearTables(void) {
    u32 k;
    u8 i;

    reg_G3X_FOG_COLOR = 0x1f001f;
    G3X_SetFogTable(gInitFogTable);
    G3X_SetFog(1, 0, 6, 0);
    MIi_CpuClearFast(0, gEntryFlagTable, 0x100);
    MIi_CpuClearFast(0, gEntryTimerTable, 0x100);
    for (i = 0; i < 10; i++) {
        gTileStrikeEntries[i].mObjectId = 0;
    }
    for (i = 0; i < 24; i++) {
        gUnreadClearedTableAtCourseInit[i] = 0;
    }
    for (i = 0; i < 8; i++) {
        gRedCoinCounts[i] = 0;
    }
    k = 0;
    gPrevEntryViewLeft[0] = k;
    gPrevEntryViewTop[0] = k;
    gPrevEntryEdgeX[0] = k;
    gPrevEntryEdgeY[0] = k;
    gPrevEntryViewLeft[1] = k;
    gPrevEntryViewTop[1] = k;
    gPrevEntryEdgeX[1] = k;
    gPrevEntryEdgeY[1] = k;
    gHorizontalLimit = k;
    gUnreadClearedAtCourseInit = k;
    gBombMenboAndWYouganActiveCount = k;
    gNextTargetOffsetIndex = k;
    gSmallShotCount = k;
    gPostStompTimer = k;
    gUnreadIndexFlags = k;
    gIsGroundPoundSoundSuppressed = k;
    gIsEntryObjectsSkipped = k;
    gIsKaitenWakuTriggered = k;
    gSharedSlotIndex = -1;
    if (gCourseSetupFlags & 1) {
        return;
    }
    if (gLinkSessionKind != 0) {
        k = 1;
    }
    if (k != 0) {
        Vector pickupCoinPos;
        pickupCoinPos.x = 0;
        pickupCoinPos.y = 0;
        pickupCoinPos.z = 0;
        CreateWithStartValues(PROCESS_KIND_FIRST_PICKUP_COIN, 0, &pickupCoinPos, NULL, NULL, NULL);
        CreateEntryObjectsForSlot(0, FALSE);
        CreateEntryObjectsForSlot(1, FALSE);
    } else {
        for (s32 slot = 0; slot < GetSlotCount(); slot++) {  // PORT: coop, was only for the own slot
            CreateEntryObjectsForSlot(coop_campaign() ? slot : gOwnParticipantIndex, FALSE);
        }
    }
}

void ResetPrevViewAndCreateEntryObjects(s32 slot) {
    if (gCourseSetupFlags & 1) {
        return;
    }
    gPrevEntryViewLeft[slot] = 0;
    gPrevEntryViewTop[slot] = 0;
    gPrevEntryEdgeX[slot] = 0;
    gPrevEntryEdgeY[slot] = 0;
    CreateEntryObjectsForSlot(slot, TRUE);
}

void DecrementEntryTimersAndClearFlags(void) {
    u8 *flagCursor = gEntryFlagTable;
    u16 *timerCursor = gEntryTimerTable;
    ObjectEntry *entryCursor = gCourseTables[6].mObjectEntries;

    for (; entryCursor->mKindIndex != OBJECT_ENTRY_KIND_INDEX_LIST_END; entryCursor++, flagCursor++, timerCursor++) {
        if (*timerCursor != 0) {
            (*timerCursor)--;
            if (*timerCursor == 1) {
                *flagCursor &= ~1;
            }
        }
    }
}

ReactiveObject *CreateObjectByKind(u32 kindIndex, u32 startValues, Vector *position) {
    ReactiveObject *createdObject;
    ObjectKindRow *kindRow;

    if (gProcessKindsByKindIndex[kindIndex] == 0x145) {
        return NULL;
    }
    kindRow = &gKindIndexRows[kindIndex];
    createdObject = (ReactiveObject *) CreateWithStartValues(gProcessKindsByKindIndex[kindIndex], startValues, position,
                                                             NULL, NULL, NULL);
    if (createdObject == NULL) {
        return createdObject;
    }
    if (kindIndex < OBJECT_KIND_INDEX_FIRST_WITH_ROW_DATA) {
        return createdObject;
    }
    createdObject->mFlags = kindRow->mFlags;
    createdObject->mUnk_2c8 = kindRow->mExtraFlags;
    createdObject->mUnk_3e0 = 0;
    if (createdObject->mEndBoundsSize.mX == 0 && createdObject->mEndBoundsSize.mY == 0) {
        createdObject->mEndBoundsSize.mX = kindRow->mEndBoundsSizeX << 4;
        createdObject->mEndBoundsSize.mY = kindRow->mEndBoundsSizeY << 4;
    }
    if (createdObject->mBoundsOffset.mX == 0 && createdObject->mBoundsOffset.mY == 0) {
        createdObject->mBoundsOffset.mX = kindRow->mBoundsOffsetX;
        createdObject->mBoundsOffset.mY = -kindRow->mBoundsOffsetY;
    }
    if (createdObject->mViewBoundsSize.mX != 0) {
        return createdObject;
    }
    if (createdObject->mViewBoundsSize.mY == 0) {
        createdObject->mViewBoundsSize.mX = createdObject->mEndBoundsSize.mX;
        createdObject->mViewBoundsSize.mY = createdObject->mEndBoundsSize.mY;
    }
    return createdObject;
}

ReactiveObject *CreateObjectFromEntry(ObjectEntry *entry, ObjectKindRow *kindRow, u8 *entryFlags, u16 *entryTimer,
                                      u8 containingRectId, s32 slot) {
    ReactiveObject *createdObject;

    if (gProcessKindsByKindIndex[entry->mKindIndex] == 0x145) {
        return NULL;
    }
    Vector entryPos(((entry->mTileX << 4) + kindRow->mPosOffsetX) << 12,
                    -(((entry->mTileY << 4) + kindRow->mPosOffsetY) << 12), 0x80000);
    gLastEntryFlagsPointer = entryFlags;
    gCreationFlagHandles.mFlagHandles = entry->mCreationFlagHandles;
    gCreationFlagMask = 0;
    if (gCreationFlagHandles.mFlagHandleBytes[0] != 0) {
        gCreationFlagMask |= (u64) 1 << (gCreationFlagHandles.mFlagHandleBytes[0] - 1);
    }
    if (gCreationFlagHandles.mFlagHandleBytes[1] != 0) {
        gCreationFlagMask |= (u64) 1 << (gCreationFlagHandles.mFlagHandleBytes[1] - 1);
    }
    s32 coopWas = gCurrentSlot;  // PORT: coop, it appears because of this player
    if (coop_campaign()) gCurrentSlot = slot;
    createdObject = (ReactiveObject *) CreateWithStartValues(gProcessKindsByKindIndex[entry->mKindIndex],
                                                             entry->mCreationParam, &entryPos, NULL, NULL, NULL);
    gCurrentSlot = coopWas;
    if (createdObject != NULL) {
        if (entry->mKindIndex >= OBJECT_KIND_INDEX_FIRST_WITH_ROW_DATA) {
            createdObject->mContainingRectId = containingRectId;
            createdObject->mEntryFlagsPointer = entryFlags;
            createdObject->mEntryTimerPointer = entryTimer;
            createdObject->mFlagHandles = gCreationFlagHandles.mFlagHandles;
            createdObject->mFlagMask = gCreationFlagMask;
            createdObject->mFlags = kindRow->mFlags;
            createdObject->mUnk_2c8 = kindRow->mExtraFlags;
            createdObject->mUnk_3e0 = 0;
            if (createdObject->mEndBoundsSize.mX == 0 && createdObject->mEndBoundsSize.mY == 0) {
                createdObject->mEndBoundsSize.mX = kindRow->mEndBoundsSizeX << 4;
                createdObject->mEndBoundsSize.mY = kindRow->mEndBoundsSizeY << 4;
            }
            if (createdObject->mBoundsOffset.mX == 0 && createdObject->mBoundsOffset.mY == 0) {
                createdObject->mBoundsOffset.mX = kindRow->mBoundsOffsetX;
                createdObject->mBoundsOffset.mY = -kindRow->mBoundsOffsetY;
            }
            if (createdObject->mViewBoundsSize.mX == 0 && createdObject->mViewBoundsSize.mY == 0) {
                createdObject->mViewBoundsSize.mX = createdObject->mEndBoundsSize.mX;
                createdObject->mViewBoundsSize.mY = createdObject->mEndBoundsSize.mY;
            }
            createdObject->mBehaviorState = BEHAVIOR_STATE_NORMAL;
            createdObject->mUnk_348 = slot;
        }
        *entryFlags |= 1;
    }
    return createdObject;
}

BOOL IsEntryInSlotView(ObjectEntry *entry, ObjectKindRow *kindRow, s32 slot) {
    s32 combinedHalfSize = 0;
    s32 courseBits;
    s32 endBoundsSizeX;
    s32 endBoundsSizeY;
    s32 entryCenterX;
    s32 entryCenterY;
    s32 centerDelta;
    s32 halfWrapWidth;
    s32 entryTileX;
    s32 entryTileYTimes16;
    s32 wrapMaskPlusOne;
    s32 centerDeltaBeforeWrap;
    s32 wrapWidth;
    s32 halfViewWidth;
    s32 halfEndBoundsSizeX;
    s32 halfViewHeight;
    s32 viewCenterX;
    s32 viewCenterY;

    courseBits = gCourseTables[0].mRecord->mBits;
    endBoundsSizeY = kindRow->mEndBoundsSizeY << 4;
    halfViewWidth = gViewWidth[slot] >> 13;
    halfViewHeight = gViewHeight[slot] >> 13;
    viewCenterX = halfViewWidth + (gViewLeft[slot] >> 12);
    viewCenterY = halfViewHeight + (gViewTop[slot] >> 12);
    endBoundsSizeX = kindRow->mEndBoundsSizeX << 4;
    halfEndBoundsSizeX = endBoundsSizeX >> 1;
    entryTileYTimes16 = entry->mTileY + kindRow->mRectOffsetY << 4;
    entryTileX = entry->mTileX + kindRow->mRectOffsetX;
    entryCenterX = (entryTileX << 4) + halfEndBoundsSizeX;
    entryCenterY = entryTileYTimes16 + (endBoundsSizeY >> 1);
    if ((u8) (courseBits & COURSE_TABLE_FLAG_WRAP)) {
        if (gWrapLevel != 1) {
            centerDeltaBeforeWrap = viewCenterX - entryCenterX;
            wrapMaskPlusOne = gWrapMask + 1;
            wrapWidth = wrapMaskPlusOne >> 12;
            if (centerDeltaBeforeWrap < 0) {
                centerDeltaBeforeWrap = -centerDeltaBeforeWrap;
            }
            halfWrapWidth = wrapWidth >> 1;
            if (centerDeltaBeforeWrap >= halfWrapWidth) {
                if (viewCenterX > halfWrapWidth) {
                    if (entryCenterX < halfWrapWidth) {
                        entryCenterX += wrapWidth;
                    }
                } else {
                    if (entryCenterX > halfWrapWidth) {
                        entryCenterX -= wrapWidth;
                    }
                }
            }
        }
    }
    centerDelta = viewCenterX - entryCenterX;
    if (centerDelta < 0) {
        centerDelta = -centerDelta;
    }
    combinedHalfSize = halfViewWidth + halfEndBoundsSizeX;
    if (combinedHalfSize < 0) {
        combinedHalfSize = -combinedHalfSize;
    }
    if (centerDelta <= combinedHalfSize) {
        centerDelta = viewCenterY - entryCenterY;
        if (centerDelta < 0) {
            centerDelta = -centerDelta;
        }
        combinedHalfSize = halfViewHeight + (endBoundsSizeY >> 1);
        if (combinedHalfSize < 0) {
            combinedHalfSize = -combinedHalfSize;
        }
        if (centerDelta <= combinedHalfSize) {
            return TRUE;
        }
    }
    return FALSE;
}

void CreateEntriesAtEdge(EntryScanRange *scanRange, s32 slot, s32 isZoomUnchanged) {
    u8 rectId = GetObjectBySlot(slot)->mContainingRectId;
    u32 entryCount = gRectEntryCount[rectId];
    u8 *flagCursor;
    u16 *timerCursor;
    s32 i;
    s32 rectMinX;
    s32 rectMaxX;
    s32 rectMinY;
    s32 rectMaxY;
    s32 entryEdgeX;
    s32 entryEdgeY;
    s32 wrapMask;
    s32 edgeX;
    s32 edgeY;
    s32 left;
    s32 right;
    s32 top;
    s32 bottom;
    s32 directionX;
    s32 directionY;
    ObjectKindRow *kindRow;
    ObjectEntry *entryCursor;
    if (entryCount == 0) {
        return;
    }
    u32 tableOffset = (s64) gRectFirstEntryIndex[rectId];
    entryCursor = gRectFirstEntry[rectId];
    flagCursor = gEntryFlagTable + tableOffset;
    timerCursor = gEntryTimerTable + tableOffset;
    edgeX = scanRange->mEdgeX;
    edgeY = scanRange->mEdgeY;
    left = scanRange->mLeft;
    right = scanRange->mRight;
    top = scanRange->mTop;
    bottom = scanRange->mBottom;
    directionX = scanRange->mDirectionX;
    directionY = scanRange->mDirectionY;
    for (i = 0; i != entryCount; i++) {
        u16 hitCount;
        if (!(*flagCursor & 1)) {
            kindRow = &gKindIndexRows[entryCursor->mKindIndex];
            hitCount = 0;
            rectMinX = entryCursor->mTileX + kindRow->mRectOffsetX;
            rectMinY = entryCursor->mTileY + kindRow->mRectOffsetY;
            rectMaxX = rectMinX + kindRow->mEndBoundsSizeX;
            rectMaxY = rectMinY + kindRow->mEndBoundsSizeY;
            if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP)) {
                wrapMask = gWrapMask;
                if (wrapMask != 0xfffff) {
                    rectMinX &= wrapMask >> 16;
                    rectMaxX &= wrapMask >> 16;
                }
            }
            entryEdgeX = (directionX != 0) ? (rectMinX) : (rectMaxX);
            entryEdgeY = (directionY != 0) ? (rectMinY) : (rectMaxY);
            if (isZoomUnchanged == 1) {
                if (entryEdgeX == edgeX) {
                    if (directionX != 1) {
                        if (directionX < 0) {
                            if (right == rectMinX && bottom >= rectMinY && top <= rectMaxY) {
                                hitCount++;
                            }
                        } else {
                            if (left == rectMaxX && bottom >= rectMinY && top <= rectMaxY) {
                                hitCount++;
                            }
                        }
                    }
                } else {
                    rectMinY = entryCursor->mTileY + kindRow->mRectOffsetY;
                    if (entryEdgeY == edgeY) {
                        if (directionY != 1) {
                            if (directionY < 0) {
                                if (bottom == rectMinY && right >= rectMinX && left <= rectMaxX) {
                                    hitCount++;
                                }
                            } else {
                                if (top == rectMaxY && right >= rectMinX && left <= rectMaxX) {
                                    hitCount++;
                                }
                            }
                        }
                    }
                }
            } else {
                if (entryEdgeX == edgeX && bottom >= rectMinY && top <= rectMaxY) {
                    hitCount++;
                }
                if (entryEdgeY == edgeY && right >= rectMinX && left <= rectMaxX) {
                    hitCount++;
                }
            }
            if (hitCount != 0) {
                if (GetSlotCount() == 2) {
                    if (IsEntryInSlotView(entryCursor, kindRow, slot ^ 1)) {
                        hitCount = 0;
                    }
                }
            }
            if (hitCount != 0) {
                CreateObjectFromEntry(entryCursor, kindRow, flagCursor, timerCursor, rectId, slot);
            }
        }
        entryCursor++;
        flagCursor++;
        timerCursor++;
    }
}

void CreateEntryObjectsForSlotView(s32 slot) {
    Vector vector;
    EntryScanRange scanRange;
    s32 viewHeight = gViewHeight[slot];
    s32 viewWidth = gViewWidth[slot];
    s32 viewLeft = gViewLeft[slot];
    s32 viewTop = gViewTop[slot];
    enum { M = -1, Z = 0, P = 1 } u = Z, v = Z;
    // PORT: the original never sets these two when the picture does not move that way and works with what its registers
    // hold. Read there in every turn of two levels: always these. With 0 the first column of a level stayed empty.
    s32 edgeY = 0;
    s32 edgeX = 0x27e3914;
    s32 viewLeftInt = viewLeft >> 12;
    s32 viewTopInt = viewTop >> 12;
    s32 scanLeft = (viewLeftInt - 32) >> 4;
    s32 scanRight = ((viewWidth >> 12) + 48 + viewLeftInt) >> 4;
    s32 scanTop = (viewTopInt - 16) >> 4;
    s32 scanBottom = ((viewHeight >> 12) + 32 + viewTopInt) >> 4;
    s32 viewLeftDelta;
    s32 viewTopDelta;
    s32 wrapMask;

    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP)) {
        wrapMask = gWrapMask;
        if (wrapMask != 0xfffff) {
            scanRight &= wrapMask >> 16;
            scanLeft &= wrapMask >> 16;
        }
    }
    if (gZoom[slot] != gPrevZoom[slot]) {
        scanRange.mEdgeX = scanLeft;
        scanRange.mEdgeY = scanBottom;
        scanRange.mLeft = scanLeft;
        scanRange.mRight = scanRight;
        scanRange.mTop = scanTop;
        scanRange.mBottom = scanBottom;
        scanRange.mDirectionX = Z;
        v = M;
        scanRange.mDirectionY = v;
        CreateEntriesAtEdge(&scanRange, slot, 0);
        scanRange.mEdgeX = scanRight;
        scanRange.mEdgeY = scanBottom;
        scanRange.mLeft = scanLeft;
        scanRange.mRight = scanRight;
        scanRange.mTop = scanTop;
        scanRange.mBottom = scanBottom;
        scanRange.mDirectionX = v;
        scanRange.mDirectionY = v;
        CreateEntriesAtEdge(&scanRange, slot, 0);
        gPrevEntryViewLeft[slot] = viewLeftInt;
        gPrevEntryViewTop[slot] = viewTopInt;
        scanRange.mEdgeX = scanRight;
        scanRange.mEdgeY = scanTop;
        scanRange.mDirectionX = M;
        scanRange.mDirectionY = Z;
        edgeX = scanRight;
        edgeY = scanTop;
        CreateEntriesAtEdge(&scanRange, slot, 0);
    } else {
        viewLeftDelta = viewLeftInt - gPrevEntryViewLeft[slot];
        viewTopDelta = viewTopInt - gPrevEntryViewTop[slot];
        if (viewLeftDelta != 0) {
            if (viewLeftDelta > 0) {
                edgeX = scanRight;
                u = M;
            } else {
                edgeX = scanLeft;
            }
        } else {
            u = P;
        }
        if (viewTopDelta != 0) {
            if (viewTopDelta > 0) {
                edgeY = scanBottom;
                v = M;
            } else {
                edgeY = scanTop;
            }
        } else {
            v = P;
        }
        if (edgeX == gPrevEntryEdgeX[slot] && edgeY == gPrevEntryEdgeY[slot]) {
            gPrevEntryViewLeft[slot] = viewLeftInt;
            gPrevEntryViewTop[slot] = viewTopInt;
            gPrevEntryEdgeX[slot] = edgeX;
            gPrevEntryEdgeY[slot] = edgeY;
            return;
        }
        scanRange.mEdgeX = edgeX;
        scanRange.mEdgeY = edgeY;
        scanRange.mLeft = scanLeft;
        scanRange.mRight = scanRight;
        scanRange.mTop = scanTop;
        scanRange.mBottom = scanBottom;
        scanRange.mDirectionX = u;
        scanRange.mDirectionY = v;
        CreateEntriesAtEdge(&scanRange, slot, 1);
    }
    gPrevEntryViewLeft[slot] = viewLeftInt;
    gPrevEntryViewTop[slot] = viewTopInt;
    gPrevEntryEdgeX[slot] = edgeX;
    gPrevEntryEdgeY[slot] = edgeY;
}

void AdvanceEntryObjects(void) {
    u32 setupFlags;

    if (gIsEntryObjectsSkipped != 0) {
        return;
    }
    setupFlags = gCourseSetupFlags;
    if (setupFlags & 1) {
        return;
    }
    if (setupFlags & 2) {
        return;
    }
    if (GetSlotCount() == 1) {
        CreateEntryObjectsForSlotView(gOwnParticipantIndex);
        return;
    }
    DecrementEntryTimersAndClearFlags();
    CreateEntryObjectsForSlotView(0);
    CreateEntryObjectsForSlotView(1);
}

void CreateObjectForEachEntry(s32 slot) {
    ObjectKindRow *kindRow;
    Rect entryRect;
    ObjectEntry *entryCursor = gCourseTables[6].mObjectEntries;
    u8 *flagCursor = gEntryFlagTable;
    u16 *timerCursor = gEntryTimerTable;

    if (entryCursor->mKindIndex == OBJECT_ENTRY_KIND_INDEX_LIST_END) {
        return;
    }
    do {
        if (!(*flagCursor & 1)) {
            kindRow = &gKindIndexRows[entryCursor->mKindIndex];
            entryRect.mLeft = (entryCursor->mTileX + kindRow->mRectOffsetX) << 4;
            entryRect.mTop = (entryCursor->mTileY + kindRow->mRectOffsetY) << 4;
            entryRect.mWidth = kindRow->mEndBoundsSizeX << 4;
            entryRect.mHeight = kindRow->mEndBoundsSizeY << 4;
            CreateObjectFromEntry(entryCursor, kindRow, flagCursor, timerCursor, GetFirstOverlappingRectId(&entryRect),
                                  slot);
        }
        entryCursor++;
        flagCursor++;
        timerCursor++;
    } while (entryCursor->mKindIndex != OBJECT_ENTRY_KIND_INDEX_LIST_END);
}

void CreateEntryObjectsByRectId(s32 slot) {
    ObjectKindRow *kindRow;
    ObjectEntry *entryCursor = gCourseTables[6].mObjectEntries;
    u16 *timerCursor = gEntryTimerTable;
    u8 *flagCursor = gEntryFlagTable;
    u8 rectId = GetObjectBySlot(slot)->mContainingRectId;
    u8 entryRectId;
    s32 viewHalfHeight;
    s32 viewCenterY;
    s32 viewHalfWidth;
    s32 viewCenterX;
    s32 wrapWidth;
    s32 paddedLeft;
    s32 paddedTop;
    s32 paddedViewWidth;
    s32 paddedViewHeight;
    s32 paddedRight;
    s32 paddedBottom;
    s32 viewHeight = gViewHeight[slot];
    s32 viewWidth = gViewWidth[slot];
    s32 viewLeft = gViewLeft[slot] >> 12;
    s32 viewTop = gViewTop[slot] >> 12;
    Rect entryRect;
    u16 kindListIndex;
    u16 hitCount;
    s32 halfWrapWidth;
    s32 entrySizeX;
    s32 entrySizeY;
    s32 entryCenterX;
    s32 entryCenterY;
    s32 centerDelta;
    s32 combinedHalfSize;
    paddedBottom = (viewHeight >> 12) + 32 + viewTop;
    paddedTop = viewTop - 16;
    paddedViewHeight = paddedBottom - paddedTop;
    viewCenterY = paddedTop + (paddedViewHeight >> 1);
    paddedRight = (viewWidth >> 12) + 48 + viewLeft;
    paddedLeft = viewLeft - 32;
    paddedViewWidth = paddedRight - paddedLeft;
    viewHalfWidth = paddedViewWidth >> 1;
    viewCenterX = paddedLeft + (paddedViewWidth >> 1);
    wrapWidth = (s32) (gWrapMask + 1) >> 12;
    viewHalfHeight = paddedViewHeight >> 1;
    halfWrapWidth = wrapWidth >> 1;
    if (entryCursor->mKindIndex == OBJECT_ENTRY_KIND_INDEX_LIST_END) {
        return;
    }
    do {
        u16 *kindList = gEntryKindsSkippingRectTest;
        if (!(*flagCursor & 1)) {
            kindRow = &gKindIndexRows[entryCursor->mKindIndex];
            hitCount = 0;
            for (kindListIndex = 0; kindList[kindListIndex] != 0xffff; kindListIndex++) {
                if (entryCursor->mKindIndex == kindList[kindListIndex]) {
                    break;
                }
            }

            if (kindList[kindListIndex] != 0xffff) {
                hitCount++;
            } else {
                entryRect.mLeft = entryCursor->mTileX + kindRow->mRectOffsetX << 4;
                entryRect.mTop = entryCursor->mTileY + kindRow->mRectOffsetY << 4;
                entryRect.mWidth = kindRow->mEndBoundsSizeX << 4;
                entryRect.mHeight = kindRow->mEndBoundsSizeY << 4;
                entryRectId = GetFirstOverlappingRectId(&entryRect);
                if (entryRectId == rectId) {
                    if (entryCursor->mKindIndex == 0x12a) {
                        if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP)) {
                            if (gWrapMask != 0xfffff) {
                                hitCount++;
                            }
                        }
                    }
                    if (kindRow->mExtraFlags & ROW_EXTRA_FLAG_COUNTS_AS_HIT) {
                        hitCount++;
                    } else {
                        entryCenterX = (entryCursor->mTileX + kindRow->mRectOffsetX << 4) +
                                       ((entrySizeX = kindRow->mEndBoundsSizeX << 4) >> 1);
                        entryCenterY = (entryCursor->mTileY + kindRow->mRectOffsetY << 4) +
                                       ((entrySizeY = kindRow->mEndBoundsSizeY << 4) >> 1);
                        if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP)) {
                            if (gWrapLevel != 1) {
                                centerDelta = viewCenterX - entryCenterX;
                                if (centerDelta < 0) {
                                    centerDelta = -centerDelta;
                                }
                                if (centerDelta >= halfWrapWidth) {
                                    if (viewCenterX > halfWrapWidth) {
                                        if (entryCenterX < halfWrapWidth) {
                                            entryCenterX += wrapWidth;
                                        }
                                    } else {
                                        if (entryCenterX > halfWrapWidth) {
                                            entryCenterX -= wrapWidth;
                                        }
                                    }
                                }
                            }
                        }
                        centerDelta = viewCenterX - entryCenterX;
                        if (centerDelta < 0) {
                            centerDelta = -centerDelta;
                        }
                        combinedHalfSize = viewHalfWidth + (entrySizeX >> 1);
                        if (combinedHalfSize < 0) {
                            combinedHalfSize = -combinedHalfSize;
                        }
                        if (centerDelta <= combinedHalfSize) {
                            centerDelta = viewCenterY - entryCenterY;
                            if (centerDelta < 0) {
                                centerDelta = -centerDelta;
                            }
                            combinedHalfSize = viewHalfHeight + (entrySizeY >> 1);
                            if (combinedHalfSize < 0) {
                                combinedHalfSize = -combinedHalfSize;
                            }
                            if (centerDelta <= combinedHalfSize) {
                                hitCount++;
                            }
                        }
                    }
                }
            }
            if (hitCount != 0) {
                CreateObjectFromEntry(entryCursor, kindRow, flagCursor, timerCursor, entryRectId, slot);
            }
        }
        flagCursor++;
        timerCursor++;
        entryCursor++;
    } while (entryCursor->mKindIndex != OBJECT_ENTRY_KIND_INDEX_LIST_END);
}

static inline s32 ComputeAbsS32(s32 x) {
    return x < 0 ? -x : x;
}
void CreateEntryObjectsFromRectTable(s32 slot) {
    u8 rectId = GetObjectBySlot(slot)->mContainingRectId;
    u32 entryCount = gRectEntryCount[rectId];
    ObjectKindRow *kindRow;
    ObjectEntry *entryCursor;
    u8 *flagCursor;
    u16 *timerCursor;
    u32 i;
    s32 viewHalfWidth;
    s32 viewCenterX;
    s32 viewHalfHeight;
    s32 viewCenterY;
    s32 paddedLeft;
    s32 paddedRight;
    s32 paddedTop;
    s32 paddedBottom;
    s32 paddedViewWidth;
    s32 paddedViewHeight;
    s32 entrySizeX;
    s32 entrySizeY;
    s32 entryCenterX;
    s32 entryCenterY;
    s32 centerDelta;
    s32 combinedHalfSize;
    if (entryCount == 0) {
        return;
    }
    entryCursor = gRectFirstEntry[rectId];
    flagCursor = gEntryFlagTable + gRectFirstEntryIndex[rectId];
    timerCursor = gEntryTimerTable + gRectFirstEntryIndex[rectId];
    s32 viewHeight = gViewHeight[slot];
    s32 viewWidth = gViewWidth[slot];
    s32 viewLeft = gViewLeft[slot] >> 12;
    s32 viewTop = gViewTop[slot] >> 12;
    paddedBottom = (viewHeight >> 12) + 32 + viewTop;
    paddedTop = viewTop - 16;
    paddedViewHeight = paddedBottom - paddedTop;
    viewCenterY = paddedTop + (paddedViewHeight >> 1);
    viewHalfHeight = paddedViewHeight >> 1;
    paddedRight = (viewWidth >> 12) + 48 + viewLeft;
    paddedLeft = viewLeft - 32;
    paddedViewWidth = paddedRight - paddedLeft;
    viewCenterX = paddedLeft + (paddedViewWidth >> 1);
    viewHalfWidth = paddedViewWidth >> 1;
    for (i = 0; i != entryCount; i++) {
        if (!(*flagCursor & 1)) {
            u16 hitCount;
            kindRow = &gKindIndexRows[entryCursor->mKindIndex];
            hitCount = 0;
            if (entryCursor->mKindIndex == 0x12a) {
                if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP)) {
                    if (gWrapMask != 0xfffff) {
                        hitCount++;
                    }
                }
            }
            if (kindRow->mExtraFlags & ROW_EXTRA_FLAG_COUNTS_AS_HIT) {
                hitCount++;
            } else {
                entryCenterX = (entryCursor->mTileX + kindRow->mRectOffsetX << 4) +
                               ((entrySizeX = kindRow->mEndBoundsSizeX << 4) >> 1);
                entryCenterY = (entryCursor->mTileY + kindRow->mRectOffsetY << 4) +
                               ((entrySizeY = kindRow->mEndBoundsSizeY << 4) >> 1);
                centerDelta = ComputeAbsS32(viewCenterX - entryCenterX);
                combinedHalfSize = ComputeAbsS32(viewHalfWidth + (entrySizeX >> 1));
                if (centerDelta <= combinedHalfSize) {
                    centerDelta = ComputeAbsS32(viewCenterY - entryCenterY);
                    combinedHalfSize = ComputeAbsS32(viewHalfHeight + (entrySizeY >> 1));
                    if (centerDelta <= combinedHalfSize) {
                        hitCount++;
                    }
                }
                if (hitCount != 0) {
                    if (GetSlotCount() == 2) {
                        if (!((u8) (gScreenTransitionHolder.mScreenTransition.mLevelFlags[slot ^ 1] &
                                    SCREEN_TRANSITION_FLAGS_BUSY_OR_ENDED))) {
                            if (IsEntryInSlotView(entryCursor, kindRow, slot ^ 1)) {
                                hitCount = 0;
                            }
                        }
                    }
                }
            }
            if (hitCount != 0) {
                CreateObjectFromEntry(entryCursor, kindRow, flagCursor, timerCursor, rectId, slot);
            }
        }
        entryCursor++;
        flagCursor++;
        timerCursor++;
    }
}

void CreateEntryObjectsForSlot(s32 slot, BOOL useRectTable) {
    if (gCourseSetupFlags & 2) {
        CreateObjectForEachEntry(slot);
        return;
    }
    if (useRectTable == 0) {
        CreateEntryObjectsByRectId(slot);
        return;
    }
    CreateEntryObjectsFromRectTable(slot);
}

BOOL IsBoundsOutsideRectById(Vector *position, const BoundsRect *bounds, u32 rectId) {
    s32 rectValues[4];
    PlaneVector rectRelativeMinCorner;
    PlaneVector boundsMinCorner;
    PlaneVector boundsSize;
    if (FindRectById(rectId, rectValues) == 0) {
        return TRUE;
    }
    boundsSize.mX = bounds->mHalfWidth + 0x80000;
    boundsSize.mY = bounds->mHalfHeight + 0x80000;
    boundsMinCorner.mX = position->x + bounds->mOffsetX - boundsSize.mX;
    boundsMinCorner.mY = -(position->y + bounds->mOffsetY) - boundsSize.mY;
    rectRelativeMinCorner.mX = boundsMinCorner.mX - rectValues[0];
    rectRelativeMinCorner.mY = boundsMinCorner.mY + rectValues[1];
    boundsSize.mX = boundsSize.mX * 2;
    boundsSize.mY = boundsSize.mY * 2;
    if (!(gCourseSceneFlags & COURSE_SCENE_FLAG_WRAP_LEVEL_1) &&
        !((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP))) {
        if ((u32) (rectRelativeMinCorner.mX + boundsSize.mX) > (u32) (rectValues[2] + boundsSize.mX)) {
            return TRUE;
        }
    }
    if ((u32) (rectRelativeMinCorner.mY + boundsSize.mY) > (u32) (rectValues[3] + boundsSize.mY)) {
        return TRUE;
    }
    return FALSE;
}

BOOL ReactiveObject::RequestEndIfOutOfBounds(u32 checkFlags) {
    BoundsRect endBounds;

    if (gCourseSetupFlags & 2) {
        return FALSE;
    }
    if (GetTileContactMaskedFlags(&mMainTileContact)) {
        return FALSE;
    }
    endBounds.mOffsetX = mBoundsOffset.mX << 12;
    endBounds.mOffsetY = mBoundsOffset.mY << 12;
    endBounds.mHalfWidth = mEndBoundsSize.mX << 11;
    endBounds.mHalfHeight = mEndBoundsSize.mY << 11;
    if (((checkFlags & 2) == 0 && IsBoundsOutsideEverySlotView(&mPos, &endBounds, mContainingRectId)) ||
        IsBoundsOutsideRectById(&mPos, &endBounds, mContainingRectId)) {
        if ((checkFlags & 1) == 0) {
            RequestEndAndAdjustEntry(mDefeated);
            return TRUE;
        }
    }
    return FALSE;
}

BOOL ReactiveObject::IsOutsideView() {
    BoundsRect viewBounds;

    if (mAlwaysInView != 0) {
        return FALSE;
    }
    if (mBehaviorState == BEHAVIOR_STATE_BEING_CARRIED) {
        return FALSE;
    }
    viewBounds.mOffsetX = mBoundsOffset.mX << 12;
    viewBounds.mOffsetY = mBoundsOffset.mY << 12;
    viewBounds.mHalfWidth = mViewBoundsSize.mX << 11;
    viewBounds.mHalfHeight = mViewBoundsSize.mY << 11;
    if (IsBoundsOutsideView(&mPos, &viewBounds, (s8) gCurrentSlot)) {
        return TRUE;
    }
    return FALSE;
}

u8 GetNearestHorizontalSignBit(void *unusedArg, Vector *position) {
    u32 nearestValue;

    gNearestFinder(position->x >> 12, position->y >> 12, &nearestValue, NULL);
    return (nearestValue & 0x80000000) >> 31;
}

u8 GetNearestVerticalSignBit(void *unusedArg, Vector *position) {
    u32 nearestValue;

    gNearestFinder(position->x >> 12, position->y >> 12, NULL, &nearestValue);
    return (nearestValue & 0x80000000) >> 31;
}

void AddScoreAtPositionUnlessTwoSlots(Vector *position, u32 scoreIndex, s32 slot) {
    if (coop_rules_slots() == 2) {  // PORT: coop
        return;
    }
    if (slot == -1) {
        return;
    }
    AddTransientForSlotToPool(gScoreTransientIdsUnlessTwoSlots[scoreIndex], position, slot);
    if (scoreIndex != 8) {
        AddScore(slot, gScoresAtPositionUnlessTwoSlots[scoreIndex]);
    } else {
        StartSoundId(SE_SYS_ONE_UP, position);
        AddLifeToSlot(slot);
    }
}

void ReactiveObject::AddScoreAtOffsetUnlessTwoSlots(s32 scoreIndex, s32 offsetX, s32 offsetY, s32 slot) {
    if (coop_rules_slots() == 2) {  // PORT: coop
        return;
    }
    Vector scorePos;
    scorePos.x = 0;
    scorePos.y = 0;
    scorePos.z = 0;
    scorePos.x = offsetX + mPos.x;
    scorePos.y = offsetY + mPos.y;
    AddScoreAtPositionUnlessTwoSlots(&scorePos, scoreIndex, slot);
}

void AddScoreAboveSlotPlayer(s32 scoreIndex, s32 slot) {
    SlotPlayer *slotPlayer;

    slotPlayer = GetObjectBySlot(slot);
    Vector nodePosRaised = GetSlotPlayerNodePosRaised(slotPlayer);
    s32 offsetY = gScoreOffsetYByRequestedPower[slotPlayer->mRequestedPower];
    s32 scoreY = offsetY + slotPlayer->mPos.y;
    Vector scorePos;
    scorePos.x = nodePosRaised.x;
    nodePosRaised.y = scoreY;
    scorePos.y = scoreY;
    scorePos.z = 0;
    AddScoreAtPositionUnlessTwoSlots(&scorePos, scoreIndex, slot);
}

void AddCoinTransient(Vector *position, u32 coinIndex, s32 slot) {
    AddTransientToPool(24, position, 0, 0, slot, coinIndex);
}

void AddScoreAtPosition(Vector *position, u32 scoreIndex, s32 slot) {
    if (slot == -1) {
        return;
    }
    AddTransientForSlotToPool(gScoreTransientIds[scoreIndex], position, slot);
    if (scoreIndex < 5) {
        AddScore(slot, gScoresAtPosition[scoreIndex]);
    } else {
        StartSoundId(SE_SYS_ONE_UP, position);
        AddLifeToSlot(slot);
    }
}

void ReactiveObject::AddScoreAtOffset(s32 scoreIndex, s32 offsetX, s32 offsetY, s32 slot) {
    Vector scorePos;
    scorePos.x = 0;
    scorePos.y = 0;
    scorePos.z = 0;
    scorePos.x = offsetX + mPos.x;
    scorePos.y = offsetY + mPos.y;
    AddScoreAtPosition(&scorePos, scoreIndex, slot);
}

void AddStompChainScoreAtPosition(Vector *position, u32 scoreIndex, s32 slot) {
    if (slot == -1) {
        return;
    }
    AddTransientForSlotToPool(gStompChainTransientIds[scoreIndex], position, slot);
    if (scoreIndex < 5) {
        AddScore(slot, gStompChainScores[scoreIndex]);
    } else {
        StartSoundId(SE_SYS_ONE_UP, position);
        AddLifeToSlot(slot);
    }
}

void ReactiveObject::AddStompChainScoreAtOffset(s32 scoreIndex, s32 offsetX, s32 offsetY, s32 slot) {
    Vector scorePos;
    scorePos.x = 0;
    scorePos.y = 0;
    scorePos.z = 0;
    scorePos.x = offsetX + mPos.x;
    scorePos.y = offsetY + mPos.y;
    AddStompChainScoreAtPosition(&scorePos, scoreIndex, slot);
}

s32 ReactiveObject::ResolveStompContact(Collider *collider, s32 jumpSpeed, s32 allowRising, u8 skipChainAndScore) {
    SlotPlayer *player;

    if (!(u16) (collider->mContactCategoryBits & 1)) {
        return 0;
    }
    player = GetContactSlotPlayer(collider);
    if (player->mPower == SLOT_PLAYER_STATE_POWER_TINY) {
        if (player->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) {
            if (jumpSpeed != 0) {
                ResolvePlayerStomp(player, jumpSpeed, skipChainAndScore);
                if (mStompSoundId != -1) {
                    StartSoundId(mStompSoundId, &mPos);
                }
            }
            return 1;
        }
        if (IsWithinStompReach(collider, player, allowRising) != 0) {
            if (jumpSpeed != 0) {
                StartPlayerStompJump(player, jumpSpeed);
                if (mStompSoundId != -1) {
                    StartSoundId(mStompSoundId, &mPos);
                }
            }
            return 2;
        }
    } else if (IsWithinStompReach(collider, player, allowRising) != 0) {
        ResolvePlayerStomp(player, jumpSpeed, skipChainAndScore);
        return 1;
    }
    return 0;
}

void ReactiveObject::StartPlayerStompJump(SlotPlayer *player, s32 extraJumpSpeed) {
    s32 jumpSpeed;

    jumpSpeed = extraJumpSpeed + player->mPowerRecord->mJumpSpeed;
    if (player->mPower == SLOT_PLAYER_STATE_POWER_TINY) {
        jumpSpeed = (s32) (((s64) jumpSpeed * 0xd00 + 0x800) >> 12);
    } else if (IsSpeedTableIndexOne(player)) {
        jumpSpeed = (s32) (((s64) jumpSpeed * 0xd80 + 0x800) >> 12);
    }
    if (player->mMotionFlags & PLAYER_FLAG_SPIN_JUMP) {
        s32 y = player->mPos.y;
        s32 x = player->mPos.x;
        Vector emitterPos;
        emitterPos.x = x;
        emitterPos.y = y;
        emitterPos.z = 0x200000;
        CreateEmitterAt(0xf5, &emitterPos);
        CreateEmitterAt(0xf6, &emitterPos);
        CreateEmitterAt(0xf7, &emitterPos);
    }
    player->TryJumpWithSpeed(jumpSpeed, 0, 0, 1, player->mStompJumpKind);
    gPostStompTimer = 4;
}

void ReactiveObject::ResolvePlayerStomp(SlotPlayer *player, s32 extraJumpSpeed, u8 skipChainAndScore) {
    if (extraJumpSpeed != 0) {
        StartPlayerStompJump(player, extraJumpSpeed);
    }
    if (mIsLimitedSlide != 0 && player->mVelocity.y > 0) {
        return;
    }
    if (skipChainAndScore == 0) {
        if (player->mStompChainCount < SLOT_PLAYER_STATE_STOMP_CHAIN_LIMIT) {
            player->mStompChainCount = player->mStompChainCount + 1;
        }
        player->mStompJumpKind = player->mStompJumpKind + 1;
        player->mStompJumpKind = player->mStompJumpKind % 4;
        if (player->mStompChainCount > SLOT_PLAYER_STATE_STOMP_CHAIN_CLAMP) {
            player->mStompChainCount = SLOT_PLAYER_STATE_STOMP_CHAIN_CLAMP;
        }
        if (mScoreKind == 0) {
            AddScoreAtOffsetUnlessTwoSlots(player->mStompChainCount, 0, 0x18000, mCollider.mContactSlot);
        } else if (mScoreKind == 1) {
            AddScoreAtOffset(player->mStompChainCount, 0, 0x18000, mCollider.mContactSlot);
        }
    }
    if (mStompSoundId == -1) {
        return;
    }
    StartSoundId(mStompSoundId, &mPos);
}

BOOL ReactiveObject::IsWithinStompReach(Collider *collider, SlotPlayer *player, s32 allowRising) {
    s32 reachRow;
    s32 contactOffset;

    contactOffset = collider->mHalfOverlapRows[0];
    reachRow = player->mVelocity.y <= 0;
    if (mIsLimitedSlide != 0) {
        if (!(player->mContactFlags & 1)) {
            if (mPos.y < player->mPos.y + 0xa000) {
                return TRUE;
            }
        }
        return FALSE;
    }
    if (allowRising == 0 && reachRow == 0) {
        return FALSE;
    }
    if (gPostStompTimer != 0) {
        reachRow = 1;
    }
    if (contactOffset < 0) {
        if ((-contactOffset << 1) < gStompReachLimits[reachRow][mStompReachIndex]) {
            return TRUE;
        }
    }
    return FALSE;
}

u32 ReactiveObject::ResolvePlayerContactRecordOverlap(s32 usesDirectionFlag, u32 skipBits, s32 slot) {
    SlotPlayer *other;
    u8 yHit = 0;
    u8 xHit = 0;
    s32 selfX;
    s32 otherPosX;
    s32 otherX;
    s32 offsetX;
    s32 offsetY;
    s32 selfY;
    s32 check;
    s32 otherY;
    s32 otherSize;
    Vector *otherPos;
    Vector *otherVelocity;
    u32 result = 0;
    s32 selfHalfWidth;
    s32 selfSize;
    s32 selfLow;
    other = mPlayerContactRecords[slot].mObject;
    if (other == NULL) {
        return 0;
    }
    otherSize = other->mCollider.mParams.mHalfHeight;
    otherPos = &other->mPos;
    otherY = otherPos->y + other->mCollider.mParams.mOffsetY;
    otherPosX = otherPos->x;
    offsetX = mPlayerContactRecords[slot].mOffsetX;
    otherVelocity = &other->mVelocity;
    otherX = otherPosX + other->mCollider.mParams.mOffsetX;
    selfHalfWidth = mCollider.mParams.mHalfWidth;
    selfX = mPos.x + mCollider.mParams.mOffsetX;
    selfSize = mCollider.mParams.mHalfHeight;
    offsetY = mPlayerContactRecords[slot].mOffsetY;
    selfY = mPos.y + mCollider.mParams.mOffsetY;
    selfLow = selfY - selfSize;
    if (otherY > selfLow && otherY < selfY + selfSize) {
        yHit++;
    }
    if (otherX > selfX - selfHalfWidth && otherX < selfX + selfHalfWidth) {
        xHit++;
    }
    if ((yHit | xHit) == 0) {
        s32 i = offsetX < 0 ? -offsetX : offsetX;
        if (i < (offsetY < 0 ? -offsetY : offsetY)) {
            yHit++;
        } else {
            xHit++;
        }
        check = otherY - otherSize;
        if (check > selfLow && check < selfY + selfSize && otherVelocity->y > 0) {
            yHit++;
            xHit = 0;
        }
    }
    if (xHit != 0 && offsetY != 0) {
        if (offsetY > 0) {
            if (otherVelocity->y > 0) {
                if (!(skipBits & 4)) {
                    otherPos->y -= offsetY << 1;
                }
                yHit = 0;
                otherVelocity->y = -0x2000;
            }
            result |= 4;
        } else {
            if (otherVelocity->y < 0) {
                if (!(skipBits & 8)) {
                    s32 step = offsetY << 1;
                    if (step < 0) {
                        step = -step;
                    }
                    otherPos->y += step;
                }
                yHit = 0;
                otherVelocity->y = 0;
            }
            result |= 8;
        }
    }
    if (yHit != 0) {
        if (!(skipBits & 1)) {
            if (usesDirectionFlag == 0) {
                TryAddClampedPosX(other, -offsetX << 1);
            } else {
                TryAddPosXAndFlagDirection(other, -offsetX << 1);
            }
            check = 0;
            if (offsetX < 0 && otherVelocity->x < 0) {
                check = 1;
            }
            if (offsetX > 0 && otherVelocity->x > 0) {
                check = 1;
            }
            if (check != 0) {
                other->mMoveSpeed = 0;
                otherVelocity->x = 0;
            }
        }
        if (offsetX > 0) {
            result |= 1;
        } else {
            result |= 2;
        }
    }
    other->mVelocity.SetComponents(otherVelocity->x, otherVelocity->y, otherVelocity->z);
    other->mPos.SetComponents(otherPos->x, otherPos->y, otherPos->z);
    return result;
}

void ReactiveObject::PlaceAtCarrier(s32 depth, s32 vertical, s32 horizontal) {
    SlotPlayer *carrier;

    if (mOwnerSlot == -1) {
        return;
    }
    carrier = GetObjectBySlot(mOwnerSlot);
    Vector attachPosition = carrier->GetAttachPosition();
    attachPosition.x &= gWrapMask;
    gScratchMatrix = carrier->mAttachMatrix;
    ConcatTranslationMatrix(&gScratchMatrix, horizontal, vertical, depth);
    mPos.x = attachPosition.x + gScratchMatrix.mRows[3].x;
    mPos.y = attachPosition.y + gScratchMatrix.mRows[3].y;
    mPos.z = attachPosition.z + gScratchMatrix.mRows[3].z;
    mRotation.mAngleY = carrier->mRotation.mAngleY;
}

u32 ReactiveObject::TryFollowCarrier(s32 depth, s32 vertical, s32 horizontal) {
    if (mBehaviorState == BEHAVIOR_STATE_BEING_CARRIED && mOwnerSlot != -1 &&
        !(mThrowRequestBits & 1)) {
        PlaceAtCarrier(depth, vertical, horizontal);
        return 2;
    }
    return 0;
}

u32 AdvanceRandomAndSetCallerWrapper(void) {
    return AdvanceRandomAndSetCaller();
}

BOOL TryCreateTileRunProcess(s32 posX, s32 posY, u32 kindAndSetIndex, u32 tileCount, u8 tileCountSecondByte,
                             u8 direction, s8 ownerSlot) {
    Vector runPos;
    runPos.x = posX;
    runPos.y = posY;
    runPos.z = 0;
    if (CreateWithStartValues(0xd3,
                              tileCount | (tileCountSecondByte << 8) | (kindAndSetIndex << 16) | (direction << 28) |
                                  (ownerSlot << 31),
                              &runPos, NULL, NULL, NULL) == NULL) {
        return FALSE;
    }
    return TRUE;
}

void RecordPlayerContact(Collider *ownCollider, Collider *otherCollider) {
    SlotPlayer *otherObject;
    ReactiveObject *ownObject;
    u8 i;

    otherObject = (SlotPlayer *) otherCollider->mOwner;
    if (otherObject->mGroup != 1) {
        return;
    }
    ownObject = (ReactiveObject *) ownCollider->mOwner;
    i = otherObject->mOwnerSlot;
    if (otherCollider->mParams.mCategory == 0) {
        ownObject->mPlayerContactRecords[i].mObject = otherObject;
        ownObject->mPlayerContactRecords[i].mOffsetX = ownCollider->mHalfOverlapColumns[0];
        ownObject->mPlayerContactRecords[i].mOffsetY = ownCollider->mHalfOverlapRows[0];
        ownObject->mSlotContactBlockRemaining[2] |= gPlayerContactBitBySlot[i];
    } else {
        ownObject->mSecondContactRecords[i].mObject = otherObject;
        ownObject->mSecondContactRecords[i].mOffsetX = ownCollider->mHalfOverlapColumns[1];
        ownObject->mSecondContactRecords[i].mOffsetY = ownCollider->mHalfOverlapRows[1];
        ownObject->mSecondContactRecords[i].mSecondCategoryBits =
            ownCollider->mContactSecondCategoryBits & COLLIDER_NONZERO_SECOND_CATEGORY_BITS;
        ownObject->mSlotContactBlockRemaining[2] |= gSecondContactBitBySlot[i];
    }
}

void ResolveSlideOrThrownContact(Collider *ownCollider, Collider *otherCollider) {
    ReactiveObject *ownObject;
    SlotPlayer *otherObject;
    ReactiveObject *viewOfS;
    u8 leftOfOtherFlag;
    s32 i;
    s32 x;
    s32 y;
    s32 velocityX;
    PlaneVector *ownBoxCenter;
    PlaneVector *otherBoxCenter;
    s16 slideVelocityX;
    PlaneVector *selfVelocityPlane;
    PlaneVector *comparedVelocityPlane;
    ownObject = (ReactiveObject *) ownCollider->mOwner;
    otherObject = (SlotPlayer *) otherCollider->mOwner;
    viewOfS = (ReactiveObject *) otherCollider->mOwner;
    leftOfOtherFlag = ownObject->IsLeftOfOther(otherCollider->mOwner);
    ownBoxCenter = &ownCollider->mBoxCenter;
    ownObject->mOwnContactPoint.mX = ownBoxCenter->mX;
    ownObject->mOwnContactPoint.mY = ownBoxCenter->mY;
    otherBoxCenter = &otherCollider->mBoxCenter;
    ownObject->mOtherContactPoint.mX = otherBoxCenter->mX;
    ownObject->mOtherContactPoint.mY = otherBoxCenter->mY;
    if (otherObject->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT) {
        if ((otherCollider->mParams.mSecondCategoryMask & COLLIDER_SECOND_BIT_CARRIED_SLIDING) == 0) {
            if ((u16) (ownCollider->mContactSecondCategoryBits & COLLIDER_NONZERO_SECOND_CATEGORY_BITS) != 0) {
                return;
            }
            if ((u8) (ownCollider->mSecondMismatchBits & COLLIDER_SECOND_MISMATCH_FIRST_BIT) == 0) {
                return;
            }
            if ((u16) (otherCollider->mParams.mFlags & COLLIDER_FLAG_IGNORED_BY_REACTIVE) != 0) {
                return;
            }
            if (otherCollider->mParams.mSecondCategory != 0) {
                return;
            }
            i = ownObject->mOwnerSlot;
            x = ownCollider->mHalfOverlapRows[i];
            y = ownCollider->mHalfOverlapColumns[i];
            if (x < 0) {
                x = -x;
            }
            if (y < 0) {
                y = -y;
            }
            if (x <= y) {
                return;
            }
            ownObject->mFacing = leftOfOtherFlag;
            velocityX = ownObject->mVelocity.x;
            if ((leftOfOtherFlag ^ ((u32) velocityX & 0x80000000) >> 31) == 0) {
                return;
            }
            ownObject->mVelocity.x = -velocityX;
            ownObject->mTargetVelocity.x = -ownObject->mTargetVelocity.x;
            StartSoundId(SE_OBJ_KOURA, &ownObject->mPos);
            return;
        }
        if (ownObject->mChainCount < viewOfS->mChainCount) {
            return;
        }
        if ((u16) (ownCollider->mContactSecondCategoryBits & COLLIDER_NONZERO_SECOND_CATEGORY_BITS) != 0) {
            ownObject->mContactSide = leftOfOtherFlag;
            ownObject->mPendingReactions |= PENDING_REACTION_ENEMY_CONTACT;
        }
        viewOfS->mContactSide = leftOfOtherFlag ^ 1;
        otherObject->SetOwnerSlot(ownObject->mOwnerSlot);
        viewOfS->mPendingReactions |= PENDING_REACTION_ENEMY_CONTACT;
        ownCollider->mDisabledBits |= COLLIDER_DISABLED_UNTIL_CONTACTS_CLEARED;
        if (viewOfS->mScoreKind == REACTIVE_OBJECT_SCORE_KIND_NO_SCORE) {
            return;
        }
        leftOfOtherFlag = ownObject->mChainCount;
        if (leftOfOtherFlag < 8) {
            leftOfOtherFlag = leftOfOtherFlag + 1;
        }
        ownObject->mChainCount = leftOfOtherFlag;
        if (viewOfS->mScoreKind == 0) {
            ownObject->AddScoreAtOffsetUnlessTwoSlots(leftOfOtherFlag, 0, 0x18000, ownObject->mOwnerSlot);
        } else if (viewOfS->mScoreKind == 1) {
            ownObject->AddScoreAtOffset(leftOfOtherFlag, 0, 0x18000, ownObject->mOwnerSlot);
        }
        if (leftOfOtherFlag < 8) {
            StartSoundId(leftOfOtherFlag + 0x70, &ownObject->mPos);
        } else {
            StartSoundId(SE_EMY_KAME_HIT_7, &ownObject->mPos);
        }
        return;
    }
    if (otherObject->mGroup != 1) {
        return;
    }
    if (IsColliderOffViewTop(ownObject->mPos.y, ownCollider, otherObject->mOwnerSlot)) {
        return;
    }
    if (ownObject->mSlotContactBlockRemaining[otherObject->mOwnerSlot] != 0) {
        return;
    }
    if (ownObject->mIsLimitedSlide != 0) {
        ownObject->mSlotContactBlockRemaining[otherObject->mOwnerSlot] = 15;
    } else {
        ownObject->mSlotContactBlockRemaining[otherObject->mOwnerSlot] = 5;
    }
    if (ownObject->TryClaimContactFromPlayer(ownCollider, otherCollider)) {
        ownObject->mUnk_358 = ownCollider->mUnk_9c;
        ownCollider->mDisabledBits |= COLLIDER_DISABLED_UNTIL_CONTACTS_CLEARED;
        return;
    }
    if ((u16) (otherCollider->mContactCategoryBits & COLLIDER_CONTACT_CATEGORY_PLAYER_SECOND) != 0) {
        return;
    }
    if (otherObject->mMotionFlags & PLAYER_FLAG_IN_BLUE_SHELL) {
        if (ownObject->TryRequestBlueShellSlide(viewOfS)) {
            return;
        }
        return;
    }
    i = ownObject->ResolveStompContact(ownCollider, 0x480, 1, ownObject->mIsLimitedSlide != 0);
    if (i != 0) {
        if (i == 1) {
            ownObject->StopSlide();
        }
        return;
    }
    if (ownObject->mUnk_3df == 0 && leftOfOtherFlag == ownObject->mFacing) {
        comparedVelocityPlane = (PlaneVector *) (&ownObject->mVelocity);
        x = otherObject->mVelocity.x;
        if (x < 0) {
            x = -x;
        }
        y = comparedVelocityPlane->mX;
        if (y < 0) {
            y = -y;
        }
        if (x > y) {
            ownObject->mUnk_3df = 1;
            ownBoxCenter = (PlaneVector *) &ownObject->mTargetVelocity;
            selfVelocityPlane = (PlaneVector *) (&ownObject->mVelocity);
            slideVelocityX = gSlideVelocityXHighByFacing[leftOfOtherFlag];
            ownBoxCenter->mX = slideVelocityX + (otherObject->mVelocity.x >> 1);
            selfVelocityPlane->mX = ownBoxCenter->mX;
            ownObject->AddScoreAtOffsetUnlessTwoSlots(0, 0, 0x18000, ownObject->mOwnerSlot);
            StartSoundId(SE_EMY_KAME_KERU, &ownObject->mPos);
            return;
        }
    }
    otherObject->TryTakeDamage(ownObject, 0, 0x4000, 0);
}

void ResolveCarriedContact(Collider *ownCollider, Collider *otherCollider) {
    ReactiveObject *ownObject = (ReactiveObject *) ownCollider->mOwner;
    u8 contactSide;
    ReactiveObject *otherObject = (ReactiveObject *) otherCollider->mOwner;
    u32 ownerSlotValue;
    contactSide = ownObject->IsLeftOfOther(otherObject);
    contactSide = contactSide;
    contactSide = contactSide;
    if (!(otherCollider->mParams.mSecondCategoryMask & COLLIDER_SECOND_BIT_CARRIED_SLIDING)) {
        return;
    }
    PlaneVector *ownBoxCenter = &ownCollider->mBoxCenter;
    PlaneVector *otherBoxCenter = &otherCollider->mBoxCenter;
    ownObject->mOwnContactPoint.mX = ownBoxCenter->mX;
    ownObject->mOwnContactPoint.mY = ownBoxCenter->mY;
    ownObject->mOtherContactPoint.mX = otherBoxCenter->mX;
    ownObject->mOtherContactPoint.mY = otherBoxCenter->mY;
    if (otherObject->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT) {
        contactSide = contactSide;
        contactSide = contactSide;
        contactSide = contactSide;
        if (otherObject->mKindNumber == PROCESS_KIND_TIMED_BUMP) {
            return;
        }
        ownerSlotValue = -1;
        if (ownObject->mOwnerSlot != ownerSlotValue) {
            TryUnlinkObject(GetObjectBySlot(ownObject->mOwnerSlot), ownObject);
        }
        if (ownObject->mScoreKind == 0) {
            ownObject->AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, ownObject->mOwnerSlot);
        } else if (ownObject->mScoreKind == 1) {
            ownObject->AddScoreAtOffsetUnlessTwoSlots(4, 0, 0x18000, ownObject->mOwnerSlot);
        }
        StartSoundId(SE_EMY_KAME_KERU, &ownObject->mPos);
        ownObject->mContactSide = contactSide;
        ownObject->mPendingReactions |= PENDING_REACTION_ENEMY_CONTACT;
        otherObject->mContactSide = contactSide ^ 1;
        otherObject->SetOwnerSlot(ownObject->mOwnerSlot);
        otherObject->mPendingReactions |= PENDING_REACTION_ENEMY_CONTACT;
        ownCollider->mDisabledBits |= COLLIDER_DISABLED_UNTIL_CONTACTS_CLEARED;
        return;
    }
    if (otherObject->mGroup != 1) {
        return;
    }
    ownerSlotValue = otherObject->mOwnerSlot;
    if (IsColliderOffViewTop(ownObject->mPos.y, ownCollider, ownerSlotValue)) {
        return;
    }
    if (ownObject->mSlotContactBlockRemaining[otherObject->mOwnerSlot] != 0) {
        return;
    }
    ownObject->mSlotContactBlockRemaining[otherObject->mOwnerSlot] = 5;
    if (ownObject->TryClaimContactFromPlayer(ownCollider, otherCollider)) {
        ownObject->mUnk_358 = ownCollider->mUnk_9c;
        ownCollider->mDisabledBits |= COLLIDER_DISABLED_UNTIL_CONTACTS_CLEARED;
        return;
    }
    if ((u16) (otherCollider->mContactCategoryBits & COLLIDER_CONTACT_CATEGORY_PLAYER_SECOND)) {
        return;
    }
}

static inline s32 ComputeFixed12ProductForVelocity(s32 firstFactor, s32 secondFactor) {
    return MUL_FIXED12_ROUNDED(firstFactor, secondFactor);
}

void ReactiveObject::DecayVelocityOnGround(s32 minimumVelocity, s32 horizontalFactor, s32 verticalFactor) {
    if (!(mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK)) {
        return;
    }
    if (horizontalFactor < 0x1000) {
        mVelocity.x = ComputeFixed12ProductForVelocity(mVelocity.x, horizontalFactor);
        s32 horizontalMagnitude = mVelocity.x;
        if (horizontalMagnitude < 0) {
            horizontalMagnitude = -horizontalMagnitude;
        }
        if (horizontalMagnitude < 0x100) {
            mVelocity.x = 0;
        }
    }
    if (mVelocity.y < 0) {
        mVelocity.y = -mVelocity.y;
        mVelocity.y = ComputeFixed12ProductForVelocity(mVelocity.y, verticalFactor);
        if (mVelocity.y < minimumVelocity) {
            mVelocity.y = 0;
        }
    }
}

void ReactiveObject::RequestEndAndAdjustEntry(u8 isDefeated) {
    this->RequestEnd();
    u8 *entryFlags = mEntryFlagsPointer;
    u16 *entryTimer = mEntryTimerPointer;
    if (isDefeated == 0) {
        if (entryFlags != NULL) {
            *entryFlags &= ~1;
        }
    } else {
        if (entryFlags != NULL) {
            *entryFlags |= 8;
        }
        if (entryTimer != NULL) {
            *entryTimer = 300;
        }
    }
}

void ReactiveObject::WriteFlagAndFlagTimer(u8 flagIndex, s32 timerValue, BOOL isFlagSet, u8 flipsFlag,
                                           BOOL playsCountdownSound) {
    if (isFlagSet == 0) {
        if (timerValue != 0) {
            if (flipsFlag == 0) {
                gFlags &= ~((u64) 1 << flagIndex);
                gFlagTimers[flagIndex] = timerValue * 10;
                gFlagTimerBits[flagIndex] |= 1;
                if (playsCountdownSound) {
                    gFlagTimerBits[flagIndex] |= 2;
                } else {
                    gFlagTimerBits[flagIndex] &= ~2;
                }
            } else {
                gFlags |= (u64) 1 << flagIndex;
                gFlagTimers[flagIndex] = timerValue * 10;
                gFlagTimerBits[flagIndex] &= ~1;
                if (playsCountdownSound) {
                    gFlagTimerBits[flagIndex] |= 2;
                } else {
                    gFlagTimerBits[flagIndex] &= ~2;
                }
            }
        } else {
            gFlags &= ~((u64) 1 << flagIndex);
        }
    } else {
        if (timerValue != 0) {
            if (flipsFlag == 0) {
                gFlags |= (u64) 1 << flagIndex;
                gFlagTimers[flagIndex] = timerValue * 10;
                gFlagTimerBits[flagIndex] &= ~1;
                if (playsCountdownSound) {
                    gFlagTimerBits[flagIndex] |= 2;
                } else {
                    gFlagTimerBits[flagIndex] &= ~2;
                }
            } else {
                gFlags &= ~((u64) 1 << flagIndex);
                gFlagTimers[flagIndex] = timerValue * 10;
                gFlagTimerBits[flagIndex] |= 1;
                if (playsCountdownSound) {
                    gFlagTimerBits[flagIndex] |= 2;
                } else {
                    gFlagTimerBits[flagIndex] &= ~2;
                }
            }
        } else {
            gFlags |= (u64) 1 << flagIndex;
        }
    }
}

u16 GetProcessKindByKindIndex(u32 index) {
    return gProcessKindsByKindIndex[index];
}

void ReactiveObject::UpdateScalePulse() {
    if (mFlags & REACTIVE_FLAG_NO_SCALE_PULSE) {
        return;
    }
    if ((u16) (mCollider.mContactCategoryBits & COLLIDER_CONTACT_CATEGORY_SCALE_PULSE)) {
        mScalePulseRemaining = 24;
        mScalePulse = 0x1000;
    }
    if (mScalePulseRemaining == 0) {
        mDrawScale.x = mScale.x;
        mDrawScale.y = mScale.y;
        mDrawScale.z = mScale.z;
        mScalePulse = 0x1000;
        return;
    }
    mScalePulseRemaining--;
    if (mScalePulseRemaining & 4) {
        mScalePulse += 0x100;
    } else {
        mScalePulse -= 0x100;
    }
}

void ReactiveObject::RefreshDrawScale() {
    if (mFlags & REACTIVE_FLAG_NO_SCALE_PULSE) {
        mDrawScale.x = mScale.x;
        mDrawScale.y = mScale.y;
        mDrawScale.z = mScale.z;
        return;
    }
    if (mScalePulse == 0x1000) {
        mDrawScale.x = mScale.x;
        mDrawScale.y = mScale.y;
        mDrawScale.z = mScale.z;
        return;
    }
    mDrawScale.x = MUL_FIXED12_ROUNDED(mScalePulse, mScale.x);
    mDrawScale.y = MUL_FIXED12_ROUNDED(mScalePulse, mScale.y);
    mDrawScale.z = MUL_FIXED12_ROUNDED(mScalePulse, mScale.z);
}

BOOL ReactiveObject::AdvanceRotationToLimit(const s16 *limits, const s16 *steps) {
    mRotation.mAngleY += steps[mFacing];
    s16 angle = mRotation.mAngleY;
    if (limits[0] <= angle || angle <= limits[1]) {
        mRotation.mAngleY = limits[mFacing];
        return TRUE;
    }
    return FALSE;
}

BOOL ReactiveObject::IsPlayerWithinDistance(s32 maxDistance) {
    if (GetSlotCount() == 2) {
        SlotPlayer *firstObject = GetObjectBySlot(0);
        SlotPlayer *secondObject = GetObjectBySlot(1);
        Vector firstPos = firstObject->mPos;
        Vector secondPos = secondObject->mPos;
        s32 distance = firstPos.x - mPos.x;
        if (distance < 0) {
            distance = -distance;
        }
        if (distance < maxDistance) {
            return TRUE;
        }
        distance = secondPos.x - mPos.x;
        if (distance < 0) {
            distance = -distance;
        }
        return distance < maxDistance;
    }
    SlotPlayer *firstObject = GetCurrentSlotObject();
    Vector firstPos = firstObject->mPos;
    s32 distance = firstPos.x - mPos.x;
    if (distance < 0) {
        distance = -distance;
    }
    return distance < maxDistance;
}

BOOL ReactiveObject::IsPlayerWithinXYDistance(s32 maxDistanceX, s32 maxDistanceY) {
    if (GetSlotCount() == 2) {
        SlotPlayer *firstPlayer = GetObjectBySlot(0);
        SlotPlayer *secondPlayer = GetObjectBySlot(1);
        Vector &pp = firstPlayer->mPos;
        Vector &qq = secondPlayer->mPos;
        Vector firstPos = pp;
        Vector secondPos = qq;
        s32 dx = firstPos.x - mPos.x;
        if (dx < 0) {
            dx = -dx;
        }
        s32 dy = firstPos.y - mPos.y;
        if (dy < 0) {
            dy = -dy;
        }
        s32 ex = secondPos.x - mPos.x;
        if (ex < 0) {
            ex = -ex;
        }
        s32 ey = secondPos.y - mPos.y;
        if (dx < maxDistanceX && dy < maxDistanceY) {
            return TRUE;
        }
        if (ex < maxDistanceX) {
            if (ey < 0) {
                ey = -ey;
            }
            if (ey < maxDistanceY) {
                return TRUE;
            }
        }
        return FALSE;
    }
    Vector *currentSlotPos = &(GetCurrentSlotObject())->mPos;
    Vector currentPos = *currentSlotPos;
    s32 dx = currentPos.x - mPos.x;
    if (dx < 0) {
        dx = -dx;
    }
    s32 dy = currentPos.y - mPos.y;
    if (dx < maxDistanceX) {
        if (dy < 0) {
            dy = -dy;
        }
        if (dy < maxDistanceY) {
            return TRUE;
        }
    }
    return FALSE;
}

u32 ReactiveObject::RefreshTileContactsClearVelocityY() {
    u32 contactBits = 0;
    s32 probeResult = RefreshSurfaceVelocity();
    if (mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) {
        mVelocity.y = contactBits;
        contactBits |= 1;
    }
    if (mMainTileContact.RefreshContactFlags(probeResult)) {
        contactBits |= 2;
    }
    if (RefreshSideContactsByMove()) {
        contactBits |= 4;
    }
    return contactBits;
}

BOOL ReactiveObject::TryCreateEmittersAtEndPos(Vector *position) {
    BOOL isEnding = FALSE;
    if (GetTileValueAtFixedPos(position->x, position->y) == 0x10000004) {
        isEnding = TRUE;
    } else if (gSurfaceInitValueBySlot[gCurrentSlot] == 2) {
        if (gSurfaceHeights[gCurrentSlot] >= position->y) {
            isEnding = TRUE;
        }
    }
    if (isEnding) {
        CreateEmitters161And162At(*position);
    }
    return isEnding;
}

void ReactiveObject::ClearVelocityXYAndAcceleration() {
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVerticalAcceleration = 0;
}

s32 ReactiveObject::RefreshSurfaceVelocity() {
    mUnk_3ea = 0;
    mUnk_3eb = 0;
    s32 probeResult = mMainTileContact.RefreshTopContactWithLine();
    if (mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) {
        if (mMainTileContact.GetBestTileType() == 0x3000) {
            mUnk_3ea = 1;
        }
        if (mMainTileContact.GetBestTileType() == 0x1000) {
            mUnk_3eb = 1;
        }
        Vector *surfaceVelocity = &mMainTileContact.mSurfaceVelocity;
        mSurfaceVelocity.x = surfaceVelocity->x;
        mSurfaceVelocity.y = surfaceVelocity->y;
        mSurfaceVelocity.z = surfaceVelocity->z;
    } else {
        mSurfaceVelocity.x = 0;
        mSurfaceVelocity.y = 0;
        mSurfaceVelocity.z = 0;
    }
    return probeResult;
}

s32 ReactiveObject::RefreshSideContactsByMove() {
    u8 moveDirection = (u32) ((mPos.x - mMainTileContact.mPrevPos.mX) & 0x80000000) >> 31;
    s32 directionSign = gSignByDirection[moveDirection];
    s32 contactResult = mMainTileContact.RefreshSideContactFlagsAndStorePrev(&directionSign, 0);
    directionSign = gSignByDirection[(u8) (moveDirection ^ 1)];
    mMainTileContact.RefreshSideContactFlagsAndStorePrev(&directionSign, 0x40000000);
    if (mPushedSideBits & (COLLIDER_PUSHED_SIDE_RIGHT_OF_CENTER | COLLIDER_PUSHED_SIDE_LEFT_OF_CENTER)) {
        mMainTileContact.RefreshSideContactFlagsAndStorePrev(&directionSign, 0);
    }
    return contactResult;
}

BOOL ReactiveObject::IsPushedIntoSurface() {
    u8 pushedSides = mPushedSideBits;
    if (pushedSides != 0) {
        if ((u8) (pushedSides & COLLIDER_PUSHED_SIDE_RIGHT_OF_CENTER)) {
            if (mMainTileContact.mContactFlags & TILE_CONTACT_SIDE_RIGHT_MASK) {
                return TRUE;
            }
        }
        if ((u8) (pushedSides & COLLIDER_PUSHED_SIDE_LEFT_OF_CENTER)) {
            if (mMainTileContact.mContactFlags & TILE_CONTACT_SIDE_LEFT_MASK) {
                return TRUE;
            }
        }
        if ((u8) (pushedSides & COLLIDER_PUSHED_SIDE_TOP_CONTACT)) {
            if (mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) {
                return TRUE;
            }
        }
        if ((u8) (pushedSides & COLLIDER_PUSHED_SIDE_UNDERSIDE_CONTACT)) {
            if (mMainTileContact.mContactFlags & TILE_CONTACT_UNDERSIDE_MASK) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

void ReactiveObject::StartKnockedUpward() {
    mCollider.RemoveFromColliderList();
    StartDefeatedFlight(0, 0x2000, -0x300, 0);
}

static inline void AddVectorToPointerInPlace(Vector *position, Vector &offset) {
    *position += offset;
}

void ReactiveObject::RequestEndOnEvent(SlotPlayer *other) {
    Vector posCopy = mPos;
    Vector &centerOffset = mCenterOffset;
    SlotPlayer *aView = other;
    if (!(mFlags & REACTIVE_FLAG_BLOCK_END_ON_EVENT)) {
        if (aView->mStompChainCount < SLOT_PLAYER_STATE_STOMP_CHAIN_LIMIT) {
            aView->mStompChainCount = aView->mStompChainCount + 1;
        }
        aView->mStompJumpKind = aView->mStompJumpKind + 1;
        aView->mStompJumpKind = aView->mStompJumpKind % 4;
        if (aView->mStompChainCount > SLOT_PLAYER_STATE_STOMP_CHAIN_CLAMP) {
            aView->mStompChainCount = SLOT_PLAYER_STATE_STOMP_CHAIN_CLAMP;
        }
        AddStompChainScoreAtOffset(aView->mStompChainCount, 0, 0x18000, other->mOwnerSlot);
        AddVectorToPointerInPlace(&posCopy, centerOffset);
        posCopy.y += 0x4000;
        CreateEmitters121And122At(posCopy);
        StartSoundId(SE_EMY_KAME_KERU, &posCopy);
        RequestEndAndAdjustEntry(1);
    }
}

BOOL ReactiveObject::TryRequestGroundPoundDive(SlotPlayer *other) {
    s32 difference = (mPos.x + mCenterOffset.x) - (other->mPos.x + other->mCenterOffset.x);
    if (mFlags & REACTIVE_FLAG_BLOCK_GROUND_POUND_DIVE) {
        return FALSE;
    }
    if (other->mPower == SLOT_PLAYER_STATE_POWER_TINY) {
        return FALSE;
    }
    mOwnerSlot = other->mOwnerSlot;
    mContactSide = (u32) (difference & 0x80000000) >> 31;
    mPendingReactions |= PENDING_REACTION_GROUND_POUND_DIVE;
    return TRUE;
}

BOOL IsColliderOffViewTop(s32 ownerY, Collider *collider, s32 slot) {
    return -(ownerY + collider->mParams.mOffsetY - collider->mParams.mHalfHeight) < gViewTop[slot];
}

void ResolveEnemyOrPlayerContact(Collider *ownCollider, Collider *otherCollider) {
    PlaneVector *ownBoxCenter = &ownCollider->mBoxCenter;
    ReactiveObject *owner = (ReactiveObject *) ownCollider->mOwner;
    WorldObject *otherOwner = otherCollider->mOwner;
    PlaneVector *otherBoxCenter = &otherCollider->mBoxCenter;
    owner->mOwnContactPoint.mX = ownBoxCenter->mX;
    owner->mOwnContactPoint.mY = ownBoxCenter->mY;
    owner->mOtherContactPoint.mX = otherBoxCenter->mX;
    owner->mOtherContactPoint.mY = otherBoxCenter->mY;
    if (otherOwner->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT) {
        if ((u16) (ownCollider->mContactSecondCategoryBits & COLLIDER_NONZERO_SECOND_CATEGORY_BITS)) {
            ownCollider->mDisabledBits |= COLLIDER_DISABLED_UNTIL_CONTACTS_CLEARED;
            return;
        }
        owner->ResolveEnemyContact(ownCollider, (ReactiveObject *) otherOwner);
        return;
    }
    if (otherOwner->mGroup != 1) {
        return;
    }
    if (IsColliderOffViewTop(owner->mPos.y, ownCollider, otherOwner->mOwnerSlot)) {
        return;
    }
    if (owner->mSlotContactBlockRemaining[otherOwner->mOwnerSlot] != 0) {
        return;
    }
    owner->mSlotContactBlockRemaining[otherOwner->mOwnerSlot] = 5;
    if (owner->TryClaimContactFromPlayer(ownCollider, otherCollider)) {
        owner->mUnk_358 = ownCollider->mUnk_9c;
        ownCollider->mDisabledBits |= COLLIDER_DISABLED_UNTIL_CONTACTS_CLEARED;
        return;
    }
    if ((u16) (otherCollider->mContactCategoryBits & COLLIDER_CONTACT_CATEGORY_PLAYER_SECOND)) {
        return;
    }
    owner->ResolveContactWithPlayer(ownCollider, (SlotPlayer *) otherOwner);
}

static inline BOOL IsGiantPower(s8 power) {
    return power == 3;
}

static inline BOOL IsSpinJumpInSpinTwoStep(SlotPlayer *player) {
    return (player->mMotionFlags & PLAYER_FLAG_SPIN_JUMP) && (player->mActionFlags & PLAYER_FLAG_SPIN_JUMP_DIVING);
}

BOOL ReactiveObject::TryClaimContactFromPlayer(Collider *ownCollider, Collider *otherCollider) {
    SlotPlayer *otherObject = (SlotPlayer *) otherCollider->mOwner;
    IsLeftOfOther(otherObject);
    if (otherObject->mGroup != 1) {
        return FALSE;
    }
    if (IsGiantPower(otherObject->mPower)) {
        if (TryRequestGiantContact(otherObject)) {
            return TRUE;
        }
    }
    if (gInvincibleTimers[otherObject->mOwnerSlot] > 1) {
        if (TryRequestPlayerAttack(otherObject)) {
            return TRUE;
        }
    }
    if (otherObject->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) {
        if (TryRequestGroundPoundDive(otherObject)) {
            return TRUE;
        }
    }
    if (GetBlueShellSlideKind(otherObject) == 2) {
        if (TryRequestBlueShellSlide(otherObject)) {
            return TRUE;
        }
    }
    if ((otherObject->mActionFlags & PLAYER_FLAG_SLIPPING) &&
        (u16) (ownCollider->mParams.mSecondCategoryMask & COLLIDER_SECOND_BIT_SLIP)) {
        if (TryRequestMovingPlayer(otherObject)) {
            return TRUE;
        }
    }
    if (IsSpinJumpInSpinTwoStep(otherObject)) {
        if (TryRequestSpinJumpContact(otherObject)) {
            return TRUE;
        }
    }
    if (otherCollider->mParams.mCategory == 1) {
        if (otherCollider->mParams.mSecondCategory == COLLIDER_SECOND_CATEGORY_NET_ATTACK) {
            if (TryRequestNetAttackContact(otherObject)) {
                return TRUE;
            }
        } else if (otherCollider->mParams.mSecondCategory != 5) {
            if (TryRequestPlayerAttack(otherObject)) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

void ReactiveObject::ResolveEnemyContact(Collider *unusedOwnCollider, ReactiveObject *unusedOtherObject) {}

static inline BOOL HasEitherInvulnerableTimerSet(SlotPlayer *object) {
    return object->mInvulnerableTimer != 0 || object->mSecondInvulnerableTimer != 0;
}

void ReactiveObject::ResolveContactWithPlayer(Collider *unusedOwnCollider, SlotPlayer *otherObject) {
    if (HasEitherInvulnerableTimerSet(otherObject)) {
        return;
    }
    if (GetBlueShellSlideKind(otherObject) == 1) {
        return;
    }
    otherObject->TryTakeDamage(this, 0, 0x4000, 0);
}

s32 ReactiveObject::ResolveBlueShellSlideContact(Collider *collider, SlotPlayer *other) {
    if (GetBlueShellSlideKind(other) == 1) {
        s32 overlapColumns = collider->mHalfOverlapColumns[0];
        if ((overlapColumns > 0 && other->mMoveSpeed > 0) || (overlapColumns < 0 && other->mMoveSpeed < 0)) {
            other->mMoveSpeed = 0;
            return 2;
        }
        return 1;
    }
    return 0;
}

BOOL ReactiveObject::IsObjectInRect(WorldObject *other, u32 rectId) {
    s32 rectangle[4];
    FindZoneRectById(rectId, rectangle);
    s32 rectRight = rectangle[0] + rectangle[2];
    s32 rectBottom = rectangle[1] - rectangle[3];
    Vector *otherPos = &other->mPos;
    otherPos->x &= gWrapMask;
    if (rectangle[0] <= otherPos->x && otherPos->x <= rectRight && rectangle[1] >= otherPos->y &&
        otherPos->y >= rectBottom) {
        return TRUE;
    }
    return FALSE;
}

void ReactiveObject::RefreshRectIdAt(Vector *position) {
    mContainingRectId = GetContainingRectId(position);
}

void ReactiveObject::SetIndexBit(u32 bitIndex) {
    gUnreadIndexFlags |= 1 << (bitIndex & 0x1f);
}

void ReactiveObject::ClearIndexBit(u32 bitIndex) {
    gUnreadIndexFlags &= ~(1 << (bitIndex & 0x1f));
}

Vector ReactiveObject::NormalizeUnlessZero(Vector &vector) {
    if (vector.x == 0 && vector.y == 0 && vector.z == 0) {
        return vector;
    }
    { Vector t = vector.Normalize(); }
    return vector;
}

u8 ReactiveObject::ComputeStateDrawFlags(u32 rowOverride) {
    u16 rowBase;
    u32 columnIndex;
    if (rowOverride != 0) {
        rowBase = rowOverride << 2;
    } else {
        rowBase = gCourseTables[0].mRecord->mStateDrawRow << 2;
    }
    columnIndex = 0;
    if (mFallSlowed != 0 || mDepthIndex != 0) {
        columnIndex = 1;
    } else if (mUnk_3ea != 0) {
        columnIndex = 2;
    }
    u8 result = gStateDrawFlags[rowBase + columnIndex];
    if (mReflectTimer != 0) {
        result += 16;
    }
    return result;
}

u16 *GetObjectKindRecord(u32 index) {
    return &gObjectKindWords[index];
}
