#include "coop.h"  // PORT: coop
#include "ov000/selection_rows.h"
#include "ov000/sub_screen.h"
#include "parent_start_and_heap_forwarding.h"
#include "ov000/tile_map_view_display_layers.h"
#include "types.h"
#include "ov000/sub_screen_panel.h"
#include "main/frame_counter.h"
#include "registers.h"
#include "main/smoothed_value.h"
#include "ov000/tile_map_view_ov000.h"
#include "fixed12.h"
#include "ov000/course_scene.h"
#include "main/file_slot.h"
#include "autoload_3/bg_scroll_affine_state.h"
#include "autoload_3/course_tables_rect_entries.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "main/display_and_geometry_init.h"
#include "main/connection_callback_queue.h"
#include "main/sub_screen_animation.h"
#include "main/screen_transition.h"
#include "main/file_loading.h"
#include "main/archive_slots.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "main/byte_exchange.h"
#include "main/sound_requests.h"
#include "main/rect_records.h"
#include "main/course_table.h"
#include "main/slot_players.h"
#include "ov000/tile_contact_find.h"
#include "ov000/sub_screen_panel_entries.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "dma_copy_fill_wait.h"
#include "cpu_copy_clear_16.h"
#include "heap_block_free_and_resize.h"
#include "particle_system.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "dma_busy_and_transfer_wait.h"
#include "ov000/world_object.h"
#include "autoload_2/process_create_delete.h"

enum {
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC52,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC51,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC50,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC49,
    HANDLER_LOAD_THEME_FILES_AND_RESET_BG3_SEQUENCE_FUNC4,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC48,
    HANDLER_LOAD_THEME_FILES_AND_RESET_BG3_SEQUENCE_FUNC3,
    HANDLER_LOAD_THEME_FILES_AND_RESET_BG3_SEQUENCE_FUNC2,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC47,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC46,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC45,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC44,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC27,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC42,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC15,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC16,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC7,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC39,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC4,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC36,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC35,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC5,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC33,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC32,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC31,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC30,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC12,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC28,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC6,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC29,
    HANDLER_LOAD_THEME_FILES_AND_RESET_BG3_SEQUENCE_FUNC5,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC24,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC23,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC22,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC21,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC20,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC19,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC18,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC43,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC54,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC41,
    HANDLER_SET_ALL_DISPLAY_LAYERS,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC13,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC14,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC34,
    HANDLER_LOAD_THEME_FILES_AND_RESET_BG3_SEQUENCE_FUNC6,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC53,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC10,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC9,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC8,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC38,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC2,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC17,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC3,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC25,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC40,
    HANDLER_LOAD_THEME_FILES_AND_RESET_BG3_SEQUENCE,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC26,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC11,
    HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC37,
};

u32 gBg2CharFileIds[76] = {
    0xbc,  0xc30b00c5, 0xbe,       0xb2,  0xb9,  0x110, 0xbe, 0x111,      0xbc,       0x108,      0x108,
    0x105, 0xbc,       0xb4,       0xb4,  0x109, 0x10b, 0xc0, 0xc40b00bf, 0x105,      0x107,      0xbb,
    0x10b, 0xcd,       0x10a,      0x10a, 0xc0,  0xbc,  0xc0, 0xc60c0104, 0x103,      0x112,      0xc5,
    0xb4,  0xbc,       0xc10800b0, 0xaf,  0xb6,  0xb7,  0xc2, 0xcc,       0xc30b00c5, 0x10c,      0x10d,
    0x10e, 0xc5,       0x10f,      0xc1,  0x108, 0xc3,  0xb4, 0x105,      0xbe,       0xbe,       0x105,
    0xb5,  0x109,      0x110,      0xc6,  0xb8,  0x106, 0xc4, 0xc3,       0xbd,       0x107,      0xbe,
    0x107, 0xbb,       0xbb,       0xbb,  0xbb,  0xbb,  0xbb, 0xb1,       0xba,       0xc20b00bc,
};
ProcessKindRecord gTileMapViewProcessRecord = {{CreateTileMapViewProcess, 0x12f, 0x123}, 0};
u32 gBg3CharFileIds[76] = {
    0x9e, 0xc30900ad, 0x92,  0x8f,       0x9c,  0x100,      0xa6,  0x101, 0xa0,  0xf7,  0xf7,       0xf5, 0x9d,
    0x96, 0x96,       0xf8,  0xfa,       0xa8,  0xc40900a7, 0x93,  0xa4,  0x7a5, 0xfa,  0xcb,       0xf9, 0xf9,
    0x94, 0x9e,       0xa8,  0xc60a00f3, 0xf2,  0x102,      0x7a5, 0x95,  0x91,  0xa6,  0x8e,       0x98, 0x99,
    0xaa, 0xca,       0x9a,  0xfb,       0xfc,  0xfd,       0x9a,  0xfe,  0xa9,  0xf7,  0xab,       0x95, 0xf4,
    0xa1, 0xa2,       0xf4,  0x97,       0xf8,  0xff,       0xae,  0x9b,  0xf6,  0xac,  0xf1,       0xa5, 0xa6,
    0xa6, 0xa3,       0x7a5, 0x7a5,      0x7a5, 0x7a5,      0x7a5, 0x7a5, 0x7a5, 0x7a5, 0xc209009f,
};
u32 gFirstPaletteTableFileIds[3] = {0x118, 0x119, 0x7a5};
u32 gBg3ScreenFileIds[76] = {
    0x1f0, 0xc3080200, 0x1e4, 0x1e1,      0x1ee, 0x228,      0x1f8, 0x229, 0x1f2, 0x21e, 0x21e,      0x21b, 0x1ef,
    0x1e8, 0x1e8,      0x21f, 0x222,      0x1fa, 0xc40801f9, 0x1e5, 0x1f6, 0x7a5, 0x221, 0x205,      0x220, 0x220,
    0x1e6, 0x1f0,      0x1fa, 0xc6090219, 0x218, 0x22a,      0x7a5, 0x1e7, 0x1e3, 0x7a5, 0x1e0,      0x1ea, 0x1eb,
    0x1fc, 0x204,      0x1ec, 0x223,      0x224, 0x225,      0x1ec, 0x226, 0x1fb, 0x21d, 0x1fd,      0x1e7, 0x21a,
    0x1f3, 0x1f4,      0x21a, 0x1e9,      0x21f, 0x227,      0x1ff, 0x1ed, 0x21c, 0x1fe, 0x217,      0x1f7, 0x1f8,
    0x1f8, 0x1f5,      0x7a5, 0x7a5,      0x7a5, 0x7a5,      0x7a5, 0x7a5, 0x7a5, 0x7a5, 0xc20801f1,
};
u32 gBg1ScreenFileIds[76] = {
    0x1cf, 0xc30501df, 0x1c1, 0x1be,      0x1cb, 0x214,      0x1d7, 0x215, 0x1d1, 0x20b,      0x20d,      0x208, 0x1ce,
    0x1c5, 0x1c5,      0x20c, 0x20f,      0x1d9, 0xc40501d8, 0x1c2, 0x1d5, 0x1cd, 0x20f,      0x203,      0x20d, 0x20d,
    0x1c3, 0x1cf,      0x1d8, 0xc6060206, 0x7a5, 0x216,      0x1db, 0x1c4, 0x1c0, 0xc10501bc, 0x1bb,      0x1c7, 0x1c8,
    0x1db, 0x202,      0x1c9, 0x210,      0x211, 0x212,      0x1c9, 0x213, 0x1da, 0x20a,      0x1dc,      0x20b, 0x20b,
    0x1d2, 0x1d3,      0x20e, 0x1c6,      0x20c, 0x214,      0x1de, 0x1ca, 0x209, 0x1dd,      0x20d,      0x1d6, 0x1d7,
    0x1d7, 0x1d4,      0x1b5, 0x1b6,      0x1b7, 0x1b8,      0x1b9, 0x1ba, 0x1bd, 0x1cc,      0xc20501d0,
};
u16 gPaletteCycleSizes[2] = {0x200, 0x200};
u16 gSecondPaletteIndices[4] = {0x7, 0x1f, 0x4c, 0x0};
u16 gPaletteCycleIndices[4] = {0x11, 0x3, 0x4c, 0x0};
u16 gFirstPaletteSizes[2] = {0xe0, 0xe0};
u32 gFirstPaletteFileIds[76] = {
    0x131, 0xc3070140, 0x123, 0x120,      0x12d, 0x190,      0x139, 0x191, 0x133, 0x187,      0x189,      0x185, 0x130,
    0x127, 0x127,      0x188, 0x18b,      0x13b, 0xc407013a, 0x124, 0x137, 0x12f, 0x18b,      0x17d,      0x189, 0x189,
    0x125, 0x131,      0x13a, 0xc6080183, 0x182, 0x192,      0x13d, 0x126, 0x122, 0xc107011e, 0x11d,      0x129, 0x12a,
    0x13d, 0x17c,      0x12b, 0x18c,      0x18d, 0x18e,      0x12b, 0x18f, 0x13c, 0x187,      0x13e,      0x187, 0x187,
    0x134, 0x135,      0x18a, 0x128,      0x188, 0x190,      0x141, 0x12c, 0x186, 0x13f,      0x189,      0x138, 0x139,
    0x139, 0x136,      0x12f, 0x12f,      0x12f, 0x12f,      0x12f, 0x12f, 0x11f, 0x12e,      0xc2070132,
};
u32 gPaletteCycleTableFileIds[3] = {0x11a, 0x11a, 0x7a5};
u32 gCyclePaletteFileIds[76] = {
    0x170, 0xc30c0179, 0x172,      0x166, 0x16d, 0x1b2, 0x172, 0x1b3,      0x170,      0x1aa,      0x1aa,
    0x1a7, 0x170,      0x168,      0x168, 0x1ab, 0x1ad, 0x174, 0xc40c0173, 0x1a7,      0x1a9,      0x16f,
    0x1ad, 0x181,      0x1ac,      0x1ac, 0x174, 0x170, 0x174, 0xc60d01a6, 0x1a5,      0x1b4,      0x179,
    0x168, 0x170,      0xc1090164, 0x163, 0x16a, 0x16b, 0x176, 0x180,      0xc30c0179, 0x1ae,      0x1af,
    0x1b0, 0x179,      0x1b1,      0x175, 0x1aa, 0x177, 0x168, 0x1a7,      0x172,      0x172,      0x1a7,
    0x169, 0x1ab,      0x1b2,      0x17a, 0x16c, 0x1a8, 0x178, 0x177,      0x171,      0x1a9,      0x172,
    0x1a9, 0x16f,      0x16f,      0x16f, 0x16f, 0x16f, 0x16f, 0x165,      0x16e,      0xc20c0170,
};
u16 gSecondPaletteSizes[2] = {0xe0, 0xe0};
u16 gFirstPaletteIndices[4] = {0x7, 0x1f, 0x4c, 0x0};
u8 gBg1ScreenPaletteIndices[76] = {0x0, 0x1, 0x0, 0x1, 0x0, 0x0, 0x0, 0x2, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
                                   0x0, 0x3, 0x3, 0x0, 0x0, 0x0, 0x0, 0x3, 0x0, 0x0, 0x0, 0x0, 0x0, 0x1, 0x0, 0x2,
                                   0x0, 0x0, 0x0, 0x1, 0x1, 0x2, 0x2, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x1, 0x0, 0x1,
                                   0x0, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x1, 0x0, 0x0, 0x1, 0x0, 0x0,
                                   0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x1, 0x0, 0x0};
u32 gSecondPaletteFileIds[76] = {
    0x152, 0xc30a0161, 0x146, 0x143,      0x150, 0x1a2,      0x15a, 0x1a3, 0x154, 0x199, 0x199,      0x197, 0x151,
    0x14a, 0x14a,      0x19a, 0x19c,      0x15c, 0xc40a015b, 0x147, 0x158, 0x7a5, 0x19c, 0x17f,      0x19b, 0x19b,
    0x148, 0x152,      0x15c, 0xc60b0195, 0x194, 0x1a4,      0x7a5, 0x149, 0x145, 0x7a5, 0x142,      0x14c, 0x14d,
    0x15e, 0x17e,      0x14e, 0x19d,      0x19e, 0x19f,      0x14e, 0x1a0, 0x15d, 0x199, 0x15f,      0x149, 0x196,
    0x155, 0x156,      0x196, 0x14b,      0x19a, 0x1a1,      0x162, 0x14f, 0x198, 0x160, 0x193,      0x159, 0x15a,
    0x15a, 0x157,      0x7a5, 0x7a5,      0x7a5, 0x7a5,      0x7a5, 0x7a5, 0x7a5, 0x7a5, 0xc20a0153,
};
u32 gSecondPaletteTableFileIds[3] = {0x11b, 0x11c, 0x7a5};
u32 gBg2ScreenFileIds[76] = {
    0x238, 0xc30d0240, 0x23a,      0x22c, 0x234, 0x254, 0x23a, 0x255,      0x238,      0x24a,      0x24a,
    0x249, 0x239,      0x230,      0x230, 0x24d, 0x24e, 0x23c, 0xc40d023d, 0x249,      0x24c,      0x236,
    0x24e, 0x246,      0x24f,      0x24f, 0x23c, 0x238, 0x23c, 0xc6050248, 0x247,      0x256,      0x240,
    0x230, 0x238,      0xc10a022e, 0x22d, 0x232, 0x233, 0x23e, 0x245,      0xc30d0240, 0x250,      0x251,
    0x252, 0x240,      0x253,      0x23f, 0x24a, 0x241, 0x230, 0x249,      0x23a,      0x23a,      0x249,
    0x231, 0x24d,      0x254,      0x243, 0x235, 0x24b, 0x242, 0x241,      0x23b,      0x24c,      0x23a,
    0x24c, 0x236,      0x236,      0x236, 0x236, 0x236, 0x236, 0x22f,      0x237,      0xc20d0238,
};
Bg3ScreenFn gBg3ScreenResetHandlers[76] = {
    &TileMapView::SetAllDisplayLayers,
    &TileMapView::SetAllDisplayLayers,
    &TileMapView::SetAllDisplayLayers,
    &TileMapView::SetAllDisplayLayers,
    &TileMapView::SetAllDisplayLayers,
    &TileMapView::SetAllDisplayLayers,
    &TileMapView::SetAllDisplayLayers,
    &TileMapView::SetAllDisplayLayers,
    &TileMapView::SetAllDisplayLayers,
    &TileMapView::SetAllDisplayLayers,
    &TileMapView::SetAllDisplayLayers,
    &TileMapView::SetAllDisplayLayers,
    &TileMapView::SetAllDisplayLayers,
    &TileMapView::SetAllDisplayLayers,
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC54),
    TileMapView::HandlerForGroup1(HANDLER_LOAD_THEME_FILES_AND_RESET_BG3_SEQUENCE_FUNC6),
    TileMapView::HandlerForGroup1(HANDLER_LOAD_THEME_FILES_AND_RESET_BG3_SEQUENCE_FUNC5),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC53),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC52),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC51),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC50),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC49),
    TileMapView::HandlerForGroup1(HANDLER_LOAD_THEME_FILES_AND_RESET_BG3_SEQUENCE_FUNC4),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC48),
    TileMapView::HandlerForGroup1(HANDLER_LOAD_THEME_FILES_AND_RESET_BG3_SEQUENCE_FUNC3),
    TileMapView::HandlerForGroup1(HANDLER_LOAD_THEME_FILES_AND_RESET_BG3_SEQUENCE_FUNC2),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC47),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC46),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC45),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC44),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC43),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC42),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC41),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC40),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC39),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC38),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC37),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC36),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC35),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC34),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC33),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC32),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC31),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC30),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC29),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC28),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC27),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC26),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC25),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC24),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC23),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC22),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC21),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC20),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC19),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC18),
    TileMapView::HandlerForGroup1(HANDLER_LOAD_THEME_FILES_AND_RESET_BG3_SEQUENCE),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC17),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC16),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC15),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC14),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC13),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC12),
    &TileMapView::SetAllDisplayLayers,
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC11),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC10),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC9),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC8),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC7),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC6),
    &TileMapView::SetAllDisplayLayers,
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC5),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC4),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC3),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC2),
    TileMapView::HandlerForGroup1(HANDLER_SET_ALL_DISPLAY_LAYERS),
};
u32 gBg1CharFileIds[76] = {
    0x7d, 0xc306008c, 0x6f, 0x6c,       0x79, 0xee,       0x85, 0xef, 0x7f, 0xe5,       0xe7,       0xe3, 0x7c,
    0x73, 0x73,       0xe6, 0xe9,       0x87, 0xc4060086, 0x70, 0x83, 0x7b, 0xe9,       0xc9,       0xe7, 0xe7,
    0x71, 0x7d,       0x86, 0xc60700e1, 0xe0, 0xf0,       0x89, 0x72, 0x6e, 0xc106006a, 0xc106006a, 0x75, 0x76,
    0x89, 0xc8,       0x77, 0xea,       0xeb, 0xec,       0x77, 0xed, 0x88, 0xe5,       0x8a,       0xe5, 0xe5,
    0x80, 0x81,       0xe8, 0x74,       0xe6, 0xee,       0x8d, 0x78, 0xe4, 0x8b,       0xe7,       0x84, 0x85,
    0x85, 0x82,       0x7b, 0x7b,       0x7b, 0x7b,       0x7b, 0x7b, 0x6b, 0x7a,       0xc206007e,
};
inline Bg3ScreenFn TileMapView::HandlerForGroup1(s32 use) {
    return use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC37             ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC11           ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC26           ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_LOAD_THEME_FILES_AND_RESET_BG3_SEQUENCE ? &TileMapView::LoadThemeFilesAndResetBg3Sequence
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC40           ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC25           ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC3            ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC17           ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC2            ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC38           ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC8            ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC9            ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC10           ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC53           ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_LOAD_THEME_FILES_AND_RESET_BG3_SEQUENCE_FUNC6
               ? &TileMapView::LoadThemeFilesAndResetBg3Sequence
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC34 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC14 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC13 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS        ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC41 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC54 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC43 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC18 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC19 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC20 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC21 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC22 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC23 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC24 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_LOAD_THEME_FILES_AND_RESET_BG3_SEQUENCE_FUNC5
               ? &TileMapView::LoadThemeFilesAndResetBg3Sequence
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC29 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC6  ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC28 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC12 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC30 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC31 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC32 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC33 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC5  ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC35 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC36 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC4  ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC39 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC7  ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC16 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC15 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC42 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC27 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC44 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC45 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC46 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC47 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_LOAD_THEME_FILES_AND_RESET_BG3_SEQUENCE_FUNC2
               ? &TileMapView::LoadThemeFilesAndResetBg3Sequence
           : use == HANDLER_LOAD_THEME_FILES_AND_RESET_BG3_SEQUENCE_FUNC3
               ? &TileMapView::LoadThemeFilesAndResetBg3Sequence
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC48 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_LOAD_THEME_FILES_AND_RESET_BG3_SEQUENCE_FUNC4
               ? &TileMapView::LoadThemeFilesAndResetBg3Sequence
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC49 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC50 ? &TileMapView::SetAllDisplayLayers
           : use == HANDLER_SET_ALL_DISPLAY_LAYERS_FUNC52 ? &TileMapView::SetAllDisplayLayers
                                                          : &TileMapView::SetAllDisplayLayers;
}
void SubScreen::DrawByButtonStateWrapper(s32 slot) {
    mPanel.DrawByButtonState(slot);
}

void LoadSubBg2Graphics(void) {
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0xf04;
    LoadCompressedFileInto(FILE_UISTUDIO_D_2D_UI_O_MENU_COMMON_B_D_NCG_BIN, G2S_GetBG2CharPtr());
    LoadCompressedFileInto(FILE_UISTUDIO_D_2D_UI_O_MENU_COMMON_KABE_B_D_NSC_BIN, G2S_GetBG2ScrPtr());
    LoadCompressedFileInto(FILE_UISTUDIO_D_2D_UI_O_MENU_COMMON_B_D_NCL_BIN, SUB_BG_PLTT_U8 + 0x1a0);
}

void LoadMenuCommonSubObjGraphics(void) {
    u8 *subObjVram = SUB_OBJ_VRAM_U8;
    LoadCompressedFileInto(FILE_UISTUDIO_D_2D_UI_O_MENU_COMMON_O_D_NCE_NCG_BIN, subObjVram + 0x2140);
    LoadCompressedFileInto(FILE_UISTUDIO_D_2D_UI_O_MENU_COMMON_O_D_NCL_BIN, SUB_OBJ_PLTT_U8 + 0x1c0);
}

void Load1PGameInTenPalette(void) {
    gTenPaletteData = (u32 *) AcquireHeapFileInActiveSlots(FILE_UISTUDIO_D_2D_UI_O_1P_GAME_IN_O_UD_TEN_NCL_BIN, 1);
    gTenPaletteSize = GetFileUncompressedSize(FILE_UISTUDIO_D_2D_UI_O_1P_GAME_IN_O_UD_TEN_NCL_BIN);
}

void Load1PGameInAndMenuOptionFiles(void) {
    Load1PGameInFiles();
    LoadMenuOptionFiles();
}

void LoadSubObjAndMenuOptionFiles(void) {
    LoadSubObjGraphicsFiles();
    LoadMenuOptionFiles();
}

void Load1PGameInFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_UISTUDIO_UI_O_1P_GAME_IN_D_BNCL, 0);
    AcquireHeapFileInActiveSlots(FILE_UISTUDIO_UI_O_1P_GAME_IN_D_BNBL, 0);
    gSubObjGraphicsData = (u32 *) AcquireHeapFileInActiveSlots(FILE_UISTUDIO_UI_O_1P_GAME_IN_D_NCG_BIN, 1);
    gSubObjGraphicsSize = GetFileUncompressedSize(FILE_UISTUDIO_UI_O_1P_GAME_IN_D_NCG_BIN);
    gSubObjPaletteData = (u32 *) AcquireHeapFileInActiveSlots(FILE_UISTUDIO_D_2D_UI_O_1P_GAME_IN_O_UD_NCL_BIN, 1);
    gSubObjPaletteSize = GetFileUncompressedSize(FILE_UISTUDIO_D_2D_UI_O_1P_GAME_IN_O_UD_NCL_BIN);
}

void LoadMenuOptionFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_UISTUDIO_UI_O_MENU_OPTION_D_BNCL, 0);
    AcquireHeapFileInActiveSlots(FILE_UISTUDIO_UI_O_MENU_OPTION_D_BNBL, 0);
    gMenuOptionGraphicsData = (u32 *) AcquireHeapFileInActiveSlots(FILE_UISTUDIO_UI_O_MENU_OPTION_O_D_NCG_BIN, 1);
    gMenuOptionGraphicsSize = GetFileUncompressedSize(FILE_UISTUDIO_UI_O_MENU_OPTION_O_D_NCG_BIN);
    gMenuOptionPaletteData = (u32 *) AcquireHeapFileInActiveSlots(FILE_UISTUDIO_D_2D_UI_O_MENU_OPTION_O_D_NCL_BIN, 1);
    gMenuOptionPaletteSize = GetFileUncompressedSize(FILE_UISTUDIO_D_2D_UI_O_MENU_OPTION_O_D_NCL_BIN);
}

void LoadSubObjGraphicsFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_UISTUDIO_UI_O_1P_COURSE_SELECT_D_BNCL, 0);
    AcquireHeapFileInActiveSlots(FILE_UISTUDIO_UI_O_1P_COURSE_SELECT_D_BNBL, 0);
    gSubObjGraphicsData = (u32 *) AcquireHeapFileInActiveSlots(FILE_UISTUDIO_UI_O_1P_COURSE_SELECT_D_NCE_BNCD, 0);
    gSubObjGraphicsSize = GetFileSizeById(0x77f);
    gSubObjPaletteData = (u32 *) AcquireHeapFileInActiveSlots(FILE_UISTUDIO_UI_O_1P_COURSE_SELECT_O_UD_NCL_BIN, 0);
    gSubObjPaletteSize = GetFileSizeById(0x780);
}

void Upload1PGameInSubObjGraphics(void) {
    gLayoutFiles[1] = (LayoutFile *) FindSlotFileData(FILE_UISTUDIO_UI_O_1P_GAME_IN_D_BNCL);
    gRectTables[1] = (RectTable *) FindSlotFileData(FILE_UISTUDIO_UI_O_1P_GAME_IN_D_BNBL);
    MIi_CpuCopyFast(gSubObjGraphicsData, SUB_OBJ_VRAM_PTR, gSubObjGraphicsSize);
    MIi_CpuCopyFast(gSubObjPaletteData, SUB_OBJ_PLTT_PTR, gSubObjPaletteSize);
}

void UploadMenuOptionSubObjGraphics(void) {
    gLayoutFiles[1] = (LayoutFile *) FindSlotFileData(FILE_UISTUDIO_UI_O_MENU_OPTION_D_BNCL);
    gRectTables[1] = (RectTable *) FindSlotFileData(FILE_UISTUDIO_UI_O_MENU_OPTION_D_BNBL);
    MIi_CpuCopyFast(gMenuOptionGraphicsData, SUB_OBJ_VRAM_PTR, gMenuOptionGraphicsSize);
    MIi_CpuCopyFast(gMenuOptionPaletteData, SUB_OBJ_PLTT_PTR, gMenuOptionPaletteSize);
}

void UploadSubObjGraphicsAndPalette(void) {
    gLayoutBncdFiles[1] = (Unk02055978 *) FindSlotFileData(FILE_UISTUDIO_UI_O_1P_COURSE_SELECT_D_NCE_BNCD);
    gLayoutFiles[1] = (LayoutFile *) FindSlotFileData(FILE_UISTUDIO_UI_O_1P_COURSE_SELECT_D_BNCL);
    gRectTables[1] = (RectTable *) FindSlotFileData(FILE_UISTUDIO_UI_O_1P_COURSE_SELECT_D_BNBL);
    GXS_LoadOBJ(GetLayoutObjData(gLayoutBncdFiles[1]), 0, GetLayoutObjDataSize(gLayoutBncdFiles[1]));
    MIi_CpuCopyFast(gSubObjPaletteData, SUB_OBJ_PLTT_PTR, gSubObjPaletteSize);
}

void SubScreen::AdvanceBySelectionStateAndCopyState(s32 slot) {
    switch (gSelectionScreenState) {
        case SELECTION_STATE_SCROLL_GROW:
            AdvanceScrollGrowHideBgsSetOffsets();
            break;
        case SELECTION_STATE_THIRD_ROW_OFFSET_GROW:
            AdvanceThirdRowOffsetGrow();
            break;
        case SELECTION_STATE_THIRD_ROW_OFFSET_SHRINK:
            AdvanceThirdRowOffsetShrink();
            break;
        case SELECTION_STATE_TIMER_THEN_ZERO_PROGRESS:
            AdvanceTimerThenZeroProgressOffsets();
            break;
        case SELECTION_STATE_ROW_OFFSETS_GROW_WRITE:
            AdvanceRowOffsetsGrowThenWrite();
            break;
    }
    gSubScreenStateBySlot[slot] = gSelectionScreenState;
}

void SubScreen::AdvanceRowsOrScrollAndCopyState(s32 slot) {
    if (gSelectionScreenState == SELECTION_STATE_ROW_OFFSETS_TO_ZERO) {
        AdvanceRowOffsetsToZero();
    } else {
        AdvanceScrollShrinkUntilZero();
    }
    gSubScreenStateBySlot[slot] = gSelectionScreenState;
}

void SubScreen::InitSelectionRowsAndCopyState(s32 slot) {
    InitSelectionRows();
    gSubScreenStateBySlot[slot] = gSelectionScreenState;
}

void SubScreen::AdvanceSelectionInputAndCopyState(s32 slot) {
    AdvanceSelectionInput();
    gSubScreenStateBySlot[slot] = gSelectionScreenState;
}

void SubScreen::UploadGameShowBgsAndCopyState(s32 slot) {
    UploadGameShowBgsStartShrink();
    gSubScreenStateBySlot[slot] = gSelectionScreenState;
}

void SubScreen::DrawSelectionRowsWrapper(s32 slot) {
    DrawSelectionRows();
}

Process *CreateTileMapViewProcess(void) {
    return new TileMapViewProcess;
}

void TileMapView::LoadBgCharFiles() {
    u8 *bgCharBase;
    u16 fileIndex;

    bgCharBase = BG2_CHAR_U8();
    fileIndex = gFileAndHandlerTableIndex;
    if (fileIndex != 0xffff) {
        if (gBg2CharFileIds[fileIndex] != FILE_TABLE_ENTRY_END_FILE_ID) {
            LoadCompressedFileInto(gBg2CharFileIds[fileIndex], bgCharBase + 0x3000);
        }
        LoadCompressedFileUnlessLoaded(this, fileIndex);
    }
    bgCharBase = BG1_CHAR_U8();
    fileIndex = gCourseTables[0].mRecord->mBg1CharFileIndex;
    if (fileIndex != 0xffff) {
        if (gBg1CharFileIds[fileIndex] != FILE_TABLE_ENTRY_END_FILE_ID) {
            LoadCompressedFileInto(gBg1CharFileIds[fileIndex], bgCharBase + 0x9000);
        }
        LoadCompressedFileUnlessLoaded(this, fileIndex);
    }
    bgCharBase = BG3_CHAR_U8();
    fileIndex = gCourseTables[0].mRecord->mBg3CharFileIndex;
    if (fileIndex == 0xffff) {
        return;
    }
    if (gBg3CharFileIds[fileIndex] != FILE_TABLE_ENTRY_END_FILE_ID) {
        LoadCompressedFileInto(gBg3CharFileIds[fileIndex], bgCharBase + 0x4000);
    }
    LoadCompressedFileUnlessLoaded(this, fileIndex);
}

void LoadFirstPaletteTable(void *unusedTileMapView, u16 paletteIndex) {
    u16 i;

    for (i = 0; gFirstPaletteIndices[i] != 0x4c; i++) {
        if (paletteIndex == gFirstPaletteIndices[i]) {
            gFirstPaletteTable = (u8 *) AllocBufferFromCurrentHeap(gFirstPaletteSizes[i] << 1);
            LoadCompressedFileInto(gFirstPaletteTableFileIds[i], gFirstPaletteTable);
            return;
        }
    }
}

void TileMapView::SetupPaletteCyclesAndModeForIndex(u16 paletteIndex) {
    u16 i;
    u16 j;

    if (paletteIndex == 7 || paletteIndex == 31) {
        gPaletteCycleMode = 1;
    }
    if (paletteIndex == 17 || paletteIndex == 3) {
        gPaletteCycleMode = 2;
    }
    for (i = 0; gPaletteCycleIndices[i] != 0x4c; i++) {
        if (paletteIndex == gPaletteCycleIndices[i]) {
            gPaletteCycleTable = (u16 *) AllocBufferFromCurrentHeap(gPaletteCycleSizes[i] << 1);
            LoadCompressedFileInto(gPaletteCycleTableFileIds[i], gPaletteCycleTable);
            for (j = 0; j < 4; j++) {
                mPaletteCycles[j].mTimer = 0;
                mPaletteCycles[j].mStepIndex = 0;
            }
            return;
        }
    }
}

void LoadSecondPaletteTable(void *unusedTileMapView, u16 paletteIndex) {
    u16 i;

    for (i = 0; gSecondPaletteIndices[i] != 0x4c; i++) {
        if (paletteIndex == gSecondPaletteIndices[i]) {
            gSecondPaletteTable = (u8 *) AllocBufferFromCurrentHeap(gSecondPaletteSizes[i] << 1);
            LoadCompressedFileInto(gSecondPaletteTableFileIds[i], gSecondPaletteTable);
            return;
        }
    }
}

void TileMapView::FreeBuffersAndLoadBgPalettes() {
    u8 *paletteBuffer;
    u16 paletteIndex;
    BackgroundEntry *backgroundEntry;

    if (gFirstPaletteTable != NULL) {
        ForwardFreeToCurrentHeap(gFirstPaletteTable);
        gFirstPaletteTable = NULL;
    }
    if (gPaletteCycleTable != NULL) {
        ForwardFreeToCurrentHeap(gPaletteCycleTable);
        gPaletteCycleTable = NULL;
    }
    if (gSecondPaletteTable != NULL) {
        ForwardFreeToCurrentHeap(gSecondPaletteTable);
        gSecondPaletteTable = NULL;
    }
    paletteBuffer = BG2_SCR_U8();
    backgroundEntry = gCourseTables[2].mBackgroundEntries;
    paletteIndex = backgroundEntry->mPaletteIndex;
    if (paletteIndex != 0xffff && gFirstPaletteFileIds[paletteIndex] != FILE_TABLE_ENTRY_END_FILE_ID) {
        LoadCompressedFileInto(gFirstPaletteFileIds[paletteIndex], paletteBuffer);
        LoadFirstPaletteTable(this, paletteIndex);
        FlushCacheRangeOrAll(paletteBuffer, 0x400);
        GX_BeginLoadBGExtPltt();
        GX_LoadBGExtPltt(paletteBuffer, 0x7400, 0x400);
        GX_EndLoadBGExtPltt();
    }
    gPaletteCycleMode = 0;
    backgroundEntry = gCourseTables[3].mBackgroundEntries;
    paletteIndex = backgroundEntry->mPaletteIndex;
    if (paletteIndex != 0xffff && gCyclePaletteFileIds[paletteIndex] != FILE_TABLE_ENTRY_END_FILE_ID) {
        LoadCompressedFileInto(gCyclePaletteFileIds[paletteIndex], paletteBuffer);
        SetupPaletteCyclesAndModeForIndex(paletteIndex);
        FlushCacheRangeOrAll(paletteBuffer, 0x400);
        GX_BeginLoadBGExtPltt();
        GX_LoadBGExtPltt(paletteBuffer, 0x4400, 0x800);
        GX_EndLoadBGExtPltt();
    }
    backgroundEntry = gCourseTables[4].mBackgroundEntries;
    paletteIndex = backgroundEntry->mPaletteIndex;
    if (paletteIndex == 0xffff) {
        return;
    }
    if (gSecondPaletteFileIds[paletteIndex] == FILE_TABLE_ENTRY_END_FILE_ID) {
        return;
    }
    LoadCompressedFileInto(gSecondPaletteFileIds[paletteIndex], paletteBuffer);
    LoadSecondPaletteTable(this, paletteIndex);
    FlushCacheRangeOrAll(paletteBuffer, 0x400);
    GX_BeginLoadBGExtPltt();
    GX_LoadBGExtPltt(paletteBuffer, 0x7000, 0x400);
    GX_EndLoadBGExtPltt();
}

void TileMapView::LoadBg1AndBg3ScreenData() {
    u8 *bg1ScreenBase;
    u8 i;
    u32 verticalMode;
    u8 *copyDestination;
    BackgroundEntry *bg3Entry;
    BackgroundEntry *bg1Entry;
    u8 *decompressBuffer;
    u32 screenFileId;
    u16 copyIndex;
    u16 screenIndex;
    s32 currentSlot;
    u8 *bg3ScreenBase;

    currentSlot = gCurrentSlot;
    decompressBuffer = (u8 *) AllocFromHeapEx(gMainHeap, 0x2000, -4);
    bg1ScreenBase = BG1_SCR_U8();
    bg1Entry = gCourseTables[2].mBackgroundEntries;
    for (i = 0; i < gTableRecordCounts[2]; i++, bg1Entry++) {
        if (bg1Entry->mScreenIndex != BACKGROUND_ENTRY_SCREEN_INDEX_NONE &&
            bg1Entry->mVerticalMode != BACKGROUND_ENTRY_VERTICAL_MODE_NONE) {
            screenFileId = gBg1ScreenFileIds[(u8) bg1Entry->mScreenIndex];
            if (screenFileId != FILE_TABLE_ENTRY_END_FILE_ID) {
                LoadCompressedFileInto(screenFileId, decompressBuffer);
                copyDestination = bg1ScreenBase;
                for (copyIndex = 0; copyIndex < 32; copyIndex++) {
                    MIi_CpuCopy16(decompressBuffer + (copyIndex << 6) * 2, copyDestination, 0x40);
                    MIi_CpuCopy16(decompressBuffer + (copyIndex * 64 + 32) * 2, copyDestination + 0x800, 0x40);
                    MIi_CpuCopy16(decompressBuffer + (copyIndex * 64 + 0x800) * 2, copyDestination + 0x1000, 0x40);
                    MIi_CpuCopy16(decompressBuffer + (copyIndex * 64 + 0x820) * 2, copyDestination + 0x1800, 0x40);
                    copyDestination += 0x40;
                }
            }
        }
    }
    mBg3Layers[(u32) currentSlot].mVerticalMode =
        GetBg3EntryOrFirst(GetRectBg3BackgroundId(gSlotEntries[currentSlot]->mContainingRectId))->mVerticalMode;
    bg3ScreenBase = BG3_SCR_U8();
    bg3Entry = gCourseTables[4].mBackgroundEntries;
    for (i = 0; i < gTableRecordCounts[4]; bg3Entry++, i++) {
        screenIndex = bg3Entry->mScreenIndex;
        if (screenIndex != BACKGROUND_ENTRY_SCREEN_INDEX_NONE) {
            if (bg3Entry->mVerticalMode != BACKGROUND_ENTRY_VERTICAL_MODE_NONE) {
                screenFileId = gBg3ScreenFileIds[(u8) screenIndex];
                if (screenFileId != FILE_TABLE_ENTRY_END_FILE_ID) {
                    LoadCompressedFileInto(screenFileId, decompressBuffer);
                    MIi_CpuCopy16(decompressBuffer, bg3ScreenBase, 0x2000);
                }
            }
            gBg3EntryScreenIndices[i] = (u8) screenIndex;
            verticalMode = mBg3Layers[currentSlot].mVerticalMode;
            if (verticalMode != 0xffff && ((s32) (verticalMode & 0xf0)) >= 0x40) {
                if (screenFileId != FILE_TABLE_ENTRY_END_FILE_ID) {
                    if (gSavedBg3ScreenBySlot[currentSlot] == NULL) {
                        gSavedBg3ScreenBySlot[currentSlot] = (u8 *) AllocBufferFromCurrentHeap(0x1000);
                    }
                    bg3ScreenBase = BG3_SCR_U8();
                    if (((s32) (verticalMode & 0xf0)) == 0x40) {
                        MIi_CpuCopy16(bg3ScreenBase + 0x1000, gSavedBg3ScreenBySlot[currentSlot], 0x1000);
                    } else {
                        MIi_CpuCopy16(bg3ScreenBase, gSavedBg3ScreenBySlot[currentSlot], 0x1000);
                    }
                }
                if (verticalMode != 0xffff) {
                    if (screenFileId == FILE_TABLE_ENTRY_END_FILE_ID) {
                        mBg3Layers[currentSlot].mVerticalMode = BG_LAYER_MODE_NONE;
                    }
                }
            } else if (screenIndex == 8) {
                if (gSavedBg3ScreenBySlot[currentSlot] == NULL) {
                    gSavedBg3ScreenBySlot[currentSlot] = (u8 *) AllocBufferFromCurrentHeap(0x1000);
                }
                bg3ScreenBase = BG3_SCR_U8();
                MIi_CpuCopy16(bg3ScreenBase + 0x1000, gSavedBg3ScreenBySlot[currentSlot], 0x1000);
            }
        }
    }
    FreeToHeapWrapper(gMainHeap, decompressBuffer);
}

void TileMapView::SetAllDisplayLayers(u32 unusedBackgroundId) {
    gDisplayLayerMask = 31;
}

void TileMapView::LoadThemeFilesAndResetBg3Sequence(u32 backgroundId) {
    LoadFileTableToObjVramOnce(19);
    if (GetBg3EntryOrFirst(backgroundId)->mScreenIndex == 15 || GetBg3EntryOrFirst(backgroundId)->mScreenIndex == 16) {
        LoadWYouganNsbmdAndObjVramFiles();
    }
    gDisplayLayerMask = 31;
    mBg3SequencePosition = 0x110;
    mBg3SequenceFrames = 0;
}

// Width and height 0 clear gScrollCatchUpRequested; else it is set to 1 and a nonzero width or height is a scroll
// value.
void TileMapView::SetupRectRecordScroll(s32 slot) {
    CourseEntry *record = gSlotEntries[slot];
    s32 x;
    s32 y;

    if (record->mUnk_04 == 0 && record->mUnk_06 == 0) {
        gScrollCatchUpRequested[slot] = 0;
        return;
    }
    gScrollCatchUpRequested[slot] = 1;
    x = record->mUnk_04 << 12;
    if (x != 0) {
        gHorizontalScrolls[slot].mMainScroll = x;
        if (mBg1Layers[slot].mHorizontalMode != BG_LAYER_MODE_NONE) {
            RefreshBg1HorizontalParallax(slot);
        }
        if (mBg3Layers[slot].mHorizontalMode != BG_LAYER_MODE_NONE) {
            RefreshBg3ParallaxAndSwapHalves(slot);
        }
    }
    y = gSlotEntries[slot]->mUnk_06 << 12;
    if (y == 0) {
        return;
    }
    gVerticalScrolls[slot].mMainScroll = y;
    x = mBg1Layers[slot].mVerticalMode;
    if (x != 0xffff) {
        (this->*gBg1VerticalModeHandlers[((u32) x << 12) >> 16])(slot);
    }
    x = mBg3Layers[slot].mVerticalMode;
    if (x != 0xffff) {
        (this->*gBg3VerticalModeHandlers[((u32) x << 12) >> 16])(slot);
    }
}

void TileMapView::ResetSlot(Vector *position, s32 slot, BOOL isInitOnCreate) {
    Vector zeroVelocity;
    u32 rectId;
    u32 bg1BackgroundId;
    u16 i;
    u32 bg3BackgroundId;
    u32 followRecordId;
    s32 k;
    FollowRecord *followRecord;
    u8 slotByte;
    BoundsRect *zoomBoundsRect;
    SlotView *slotView;

    gGlobalTimerId = 0;
    RequestSoundEndIfLastRequest(18);
    gViewScrollMode = 0;
    gScrollLockBits = 0;
    mUnk_5a4[slot] = 0xfff;
    mVerticalFollows[slot].mSuspendedMinVerticalTarget = 0;
    mVerticalFollows[slot].mMinVerticalTarget = 0;
    mFillOffset[slot] = 0;
    mUnk_76d4[slot] = 0;
    mUnk_76d6[slot] = 0;
    gLeftBoundOverrides[slot] = 0;
    gUnreadRightScrollBoundCopy[slot] = 0;
    gBottomBoundOverrides[slot] = 0;
    gScrollEdgeKind[slot] = 0;
    gScrollEdgeX[slot] = 0;
    gScrollEdgeY[slot] = 0;
    mLastLeftBoundOverrides[slot] = 0;
    mLastBottomBoundOverrides[slot] = 0;
    mTimeRemainingAtLastChange[slot] = (gTimeRemaining + 0xfff) >> 12;
    if (gFileAndHandlerTableIndex != 0x2f) {
        if (gStuckWatchMode == 1) {
            gScrollEdgeKind[slot] = 2;
        } else if (gStuckWatchMode == 2) {
            gScrollEdgeKind[slot] = 4;
            gScrollEdgeY[slot] = 0x10000000;
        }
    }
    gQuadGridFlags[slot] = 0;
    gRegionPartNumber[slot] = 0;
    mLeftFillSourceColumn = 0;
    mRightFillSourceColumn = 0;
    gQuadGridCreateCount = 0;
    mKeyScrollOffset[slot] = 0;
    mKeyScrollRamp[slot] = 0;
    gLeftScrollBounds[slot] = 0;
    gRightScrollBounds[slot] = 0;
    mUnk_574[slot] = 0;
    gIsAlternateFollowActive[slot] = 0;
    mZoneOffset[slot] = 0;
    gIsKeyScrollDisabled[slot] = 0;
    mKeyScrollSoundOn[slot] = 0;
    for (i = 0; i < 16; i++) {
        mScrollZones[i].mCurrentOffset = 0;
    }
    gBg1LineScrollKinds[slot] = 0;
    gLineScrollBufferIndex = 0;
    SetByte(gTileMapViewReservedByte.mReservedByteIndex, 0);
    mPathScroll[slot].mHorizontalSpeed = 0;
    mPathScroll[slot].mVerticalSpeed = 0;
    mPathScroll[slot].mHorizontalTargetSpeed = 0;
    mPathScroll[slot].mVerticalTargetSpeed = 0;
    mPathScroll[slot].mUnk_28 = 0;
    gSlotViewVelocity[slot].x = 0;
    gPathScrollResetFlags[slot] = 0;
    gPathScrollNextPointIndex[slot] = 0;
    gSlotViewVelocity[slot].y = 0;
    gSlotViewVelocity[slot].z = 0;
    mScrollCatchUps[slot].mHorizontalGap = 0;
    mScrollCatchUps[slot].mVerticalGap = 0;
    mScrollCatchUps[slot].mHorizontalState = 0;
    mScrollCatchUps[slot].mVerticalState = 0;
    if (isInitOnCreate != SCROLL_CATCH_UP_STATE_IDLE && gIsChildCreatePending != 0) {
        mHorizontalLead[slot] = 0x20000;
        mHorizontalLeadPixels[slot] = 0x20;
    } else {
        mHorizontalLead[slot] = 0;
        mHorizontalLeadPixels[slot] = 0;
    }
    gSurfaceInitValueBySlot[slot] = 0;
    gRegionTransitionRecordNumber[slot] = 0;
    gRegionMovePending[slot] = 0;
    mFrozenScrollX = 0;
    mFrozenScrollY = 0;
    gHorizontalToTargetActive = 0;
    gScrollTargetX = 0;
    mScrollLimits[slot].mScrollPerCall = 0;
    gHorizontalScrollOffset = 0;
    gIsAutoScrollActive[slot] = 0;
    mAutoScrollSpeed[slot] = 0;
    mUnk_a924[slot] = 0;
    mAutoScrollOffset[slot] = 0;
    mUnk_a934[slot] = 0;
    mScrollLimits[slot].mTopLimit = 0;
    mScrollLimits[slot].mBottomLimit = 0;
    mScrollLimits[slot].mLeftLimit = 0;
    mScrollLimits[slot].mRightLimit = 0;
    mShake.mAmplitude = 0;
    mLastFlagBits = 0;
    mFadingFlagBits = 7;
    for (i = 0; i < 3; i++) {
        mImageSteps[i].mStepFrames = 0x100;
        mImageSteps[i].mStepIndex = 3;
    }
    if (gFileAndHandlerTableIndex == 0x17) {
        AdvanceFlagFadeImagesAndBg3Cycle();
    }
    if (GetSlotRectTop(slot) != 0xffff) {
        gSlotRectTopBottomNegatedFixed[slot][0] = (GetSlotRectTop(slot) << 12) * -1;
    }
    if (GetSlotRectBottom(slot) != 0xffff) {
        gSlotRectTopBottomNegatedFixed[slot][1] = (GetSlotRectBottom(slot) << 12) * -1;
    }
    if (GetSlotRectLeft(slot) != 0xffff) {
        gSlotRectLeftRightFixed[slot][0] = GetSlotRectLeft(slot) << 12;
    }
    if (GetSlotRectRight(slot) != 0xffff) {
        gSlotRectLeftRightFixed[slot][1] = GetSlotRectRight(slot) << 12;
    }
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP) == 0) {
        mWrapMask = 0xfff0;
    } else {
        mWrapMask = (u16) ((gSlotRectLeftRightFixed[slot][1] - gSlotRectLeftRightFixed[slot][0]) >> 12) - 1;
    }
    slotView = &mSlotViews[(u8) slot];
    for (i = 0; i < 2; i++) {
        slotView->mViews[i].mUnk_00 = 0;
        slotView->mViews[i].mUnk_02 = 0;
        slotView->mViews[i].mCenterX = 0;
        slotView->mViews[i].mCenterY = 0;
        slotView->mViews[i].mMatrixTopLeft = 0x1000;
        slotView->mViews[i].mMatrixTopRight = 0;
        slotView->mViews[i].mMatrixBottomLeft = 0;
        slotView->mViews[i].mMatrixBottomRight = 0x1000;
    }
    zoomBoundsRect = gSlotZoomBoundsRect;
    zoomBoundsRect[slot].mOffsetX = 0x1000;
    zoomBoundsRect += slot;
    zoomBoundsRect->mOffsetY = 0;
    zoomBoundsRect->mHalfWidth = 0;
    zoomBoundsRect->mHalfHeight = 0x1000;
    mFollowOffsetOverride[slot] = 0;
    if (slot == gOwnParticipantIndex || isInitOnCreate != 0) {
        gDisplayLayerMask = 23;
        reg_G2_BG0CNT = reg_G2_BG0CNT & ~3;
        reg_G2_BG1CNT = (reg_G2_BG1CNT & ~3) | 3;
        reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 1;
        reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 2;
        gFadeInBlendPlane1 = 0;
        gFadeInBlendPlane2 = 63;
        gFadeInBlendEv1 = 11;
        gFadeInBlendEv2 = 5;
    }
    rectId = gSlotEntries[slot]->mContainingRectId;
    mRegionIndex[slot] = rectId;
    followRecord = FindFollowRecordOrFirst(FindRectById(rectId, NULL)->mFollowRecordId);
    if (followRecord->mMinVerticalTargetOffset != 15) {
        mVerticalFollows[slot].mMinVerticalTarget =
            -0xc0000 - gSlotRectTopBottomNegatedFixed[slot][1] - (followRecord->mMinVerticalTargetOffset << 16);
    }
    bg1BackgroundId = GetRectBg1BackgroundId(rectId);
    u16 horizontalMode = GetBg1EntryOrFirst(bg1BackgroundId)->mHorizontalMode;
    mBg1Layers[slot].mHorizontalMode = horizontalMode;
    mBg1Layers[slot].mVerticalMode = GetBg1EntryOrFirst(bg1BackgroundId)->mVerticalMode;
    bg3BackgroundId = GetRectBg3BackgroundId(rectId);
    horizontalMode = GetBg3EntryOrFirst(bg3BackgroundId)->mHorizontalMode;
    mBg3Layers[slot].mHorizontalMode = horizontalMode;
    gSurfaceHeights[slot] = 0xff000000;
    gPrevSurfaceHeights[slot] = 0xff000000;
    i = GetBg3EntryOrFirst(bg3BackgroundId)->mScreenIndex;
    if ((slot == gOwnParticipantIndex || isInitOnCreate != 0) && i != 0xffff) {
        if (gBg3ScreenResetHandlers[(u8) i] != 0) {
            (this->*gBg3ScreenResetHandlers[(u8) i])(bg3BackgroundId);
        }
    }
    followRecordId = GetRectFollowRecordId(rectId);
    k = FindFollowRecordOrFirst(followRecordId)->mTopFollowTarget;
    mVerticalFollows[slot].mTopFollowTarget = k << 12;
    k = FindFollowRecordOrFirst(followRecordId)->mBottomFollowTarget << 12;
    mVerticalFollows[slot].mBottomFollowTarget = k;
    mVerticalFollows[slot].mTopAlternateFollowTarget =
        FindFollowRecordOrFirst(followRecordId)->mTopAlternateFollowTarget << 12;
    mVerticalFollows[slot].mBottomAlternateFollowTarget =
        FindFollowRecordOrFirst(followRecordId)->mBottomAlternateFollowTarget << 12;
    mVerticalFollows[slot].mTopFollowOffset = mVerticalFollows[slot].mTopFollowTarget;
    mVerticalFollows[slot].mBottomFollowOffset = mVerticalFollows[slot].mBottomFollowTarget;
    k = gSlotRectLeftRightFixed[slot][1] - gSlotRectLeftRightFixed[slot][0];
    k = MUL_FIXED12_ROUNDED(k, gParallaxFactors[mBg1Layers[slot].mHorizontalMode & BG_LAYER_MODE_PARALLAX_INDEX_MASK]);
    mBg1ParallaxLimit[slot] = k;
    k = gSlotRectLeftRightFixed[slot][1] - gSlotRectLeftRightFixed[slot][0];
    k = MUL_FIXED12_ROUNDED(k, gParallaxFactors[mBg3Layers[slot].mHorizontalMode & BG_LAYER_MODE_PARALLAX_INDEX_MASK]);
    mBg3ParallaxLimit[slot] = k;
    if (slot == gCurrentSlot) {
        ResetBg1Layer(slot);
        ResetBg3Layer(slot);
    }
    gDispcntLayerBits = gDisplayLayerMask;
    zeroVelocity.x = 0;
    zeroVelocity.y = 0;
    zeroVelocity.z = 0;
    RefreshViewMatrix(slot);
    RefreshViewSize(slot);
    gSlotTopBounds[slot] = -gSlotRectTopBottomNegatedFixed[slot][0];
    mBottomBound[slot] = -gSlotRectTopBottomNegatedFixed[slot][1];
    k = -gSlotRectTopBottomNegatedFixed[slot][0];
    gSlotLeftBounds[slot] = gSlotRectLeftRightFixed[slot][0];
    gSlotRightBounds[slot] = gSlotRectLeftRightFixed[slot][1];
    mPrevTopTarget[slot] = k;
    mPrevBottomTarget[slot] = -gSlotRectTopBottomNegatedFixed[slot][1];
    mPrevLeftTarget[slot] = gSlotRectLeftRightFixed[slot][0];
    mPrevRightTarget[slot] = gSlotRectLeftRightFixed[slot][1];
    mPrevLeadPosition[slot] = 0;
    UpdateScrollBounds((s16) (position->x >> 12), (s16) - (position->y >> 12), slot, 1);
    SetupRectRecordScroll(slot);
    slotByte = slot;
    UpdateSlotScroll(position, &zeroVelocity, slotByte);
    RefreshViewCenter(position, slotByte);
    mUnk_534[slot] = 0;
    mUnk_53c[slot] = 0;
    if (slot == gCurrentSlot) {
        ResetSlotScreen(slot);
        if (gLineScrollBufferIndex != 0) {
            RefreshLineScrollBuffers(slot);
            RefreshLineScrollBuffers(slot);
        }
        RefreshBgScrollPositions(slot);
    }
}

s32 TileMapViewProcess::TryInitOnCreate() {
    u16 i;
    u16 j;
    u8 partIndex;
    u8 entryIndex;
    u8 *charData;
    TileWriteRecord *record;

    for (i = 0; i < 2; i++) {
        gHorizontalScrolls[i].mMainScroll = 0;
        gVerticalScrolls[i].mMainScroll = 0;
        mKeyScrollOffset[i] = 0;
        gLeftScrollBounds[i] = 0;
        gRightScrollBounds[i] = 0;
        mUnk_574[i] = 0;
        gDeathStartedForScroll[i] = 0;
        gPathScrollNextPointIndex[i] = 0;
        gUnreadSlotExecuteBlocked[i] = 0;
        mUnk_534[i] = 0;
        mUnk_53c[i] = 0;
        mUnk_544[i][0] = 0;
        mUnk_544[i][1] = 0;
        mUnk_554[i][0] = 0;
        mUnk_554[i][1] = 0;
        gZoom[i] = 0x1000;
        mPrevScale[i] = 0x1000;
        gZoomFactorMax[i] = 0x1000;
        mHorizontalLeadPixels[i] = 0;
        mHorizontalLead[i] = 0;
        gSurfaceInitValueBySlot[i] = 0;
        gSlotViewVelocity[i].x = 0;
        gSlotViewVelocity[i].y = 0;
        gSlotViewVelocity[i].z = 0;
        mBg3HalvesSwapped[i] = 0;
    }
    gGlobalTimerId = 0;
    RequestSoundEndIfLastRequest(18);
    gGlobalTimerRemaining = 0;
    gGlobalTimerCycle = 0;
    gUnreadFlagRampMask = 0;
    mShownCycleFrame = 0;
    mUnk_4cc = 0;
    mShownHoldFrame = 0;
    mShownQuarterFrame = 0;
    gPendingScreenWriteCount = 0;
    gUnreadFixedOne = 0x1000;
    gPhaseRampState = 0;
    gIsAlternateTileMode = 0;
    mPhasePerCall = 0x1000;
    mUnk_528 = 0;
    mScrollZoneCount = 0;
    gTileFlagTable = NULL;
    gTileImageFileBuffer = NULL;
    gSFlagPosX = 0;
    gSFlagPosY = 0;
    for (j = 0; j < 64; j++) {
        record = &mTileWriteRecords[j];
        record->mX = 0;
        record->mY = 0;
        record->mWriteDelayTimer = 0;
    }
    mTileWriteRecordIndex = 0;
    for (i = 0; i < 16; i++) {
        mRegionRecords[i].mPartCount = 0;
        for (partIndex = 0; partIndex < 4; partIndex++) {
            mRegionRecords[i].mParts[partIndex].mEntryCount = 0;
            mRegionRecords[i].mParts[partIndex].mBounds.mNegatedVerticalMin = 0;
            mRegionRecords[i].mParts[partIndex].mBounds.mNegatedVerticalMax = 0;
            mRegionRecords[i].mParts[partIndex].mBounds.mHorizontalMin = 0;
            mRegionRecords[i].mParts[partIndex].mBounds.mHorizontalMax = 0;
            for (entryIndex = 0; entryIndex < 8; entryIndex++) {
                *(s32 *) ((u8 *) this + i * 0x304 + partIndex * 0xc0 + entryIndex * 20 + 0x7840) = 0;
                *(s32 *) ((u8 *) this + i * 0x304 + partIndex * 0xc0 + entryIndex * 20 + 0x7844) = 0;
                *(s32 *) ((u8 *) this + i * 0x304 + partIndex * 0xc0 + entryIndex * 20 + 0x7848) = 0;
                *(s32 *) ((u8 *) this + i * 0x304 + partIndex * 0xc0 + entryIndex * 20 + 0x784c) = 0;
            }
        }
        gBg3EntryScreenIndices[i] = 0xffff;
    }
    gMirrorTransitionState = 0;
    mMirrorBuffer = NULL;
    mRotationAngle = 0;
    mTrackedFlagValue = 0;
    mMirrorWidth = 0;
    SetFileAndHandlerTableIndex(gCourseTables[0].mRecord->mFileAndHandlerTableIndex);
    mUnk_476 = gCourseTables[0].mRecord->mUnk_0e;
    LoadTileMap();
    LoadTileFlagTable();
    if (gFileAndHandlerTableIndex != 0xffff) {
        if (gBg2ScreenFileIds[gFileAndHandlerTableIndex] != FILE_TABLE_ENTRY_END_FILE_ID) {
            ReadFileToBufferWithLimit(gBg2ScreenFileIds[gFileAndHandlerTableIndex], gBg2ScreenEntryTable + 0x400,
                                      0x1800);
        }
    }
    LoadBgCharFiles();
    mBg2CopyFlags |= 5;
    mAlternatePairLatch = 1;
    RefreshAlternateImagePair();
    mAlternateImageLatch = 1;
    RefreshAlternateImage();
    mUnk_4cc = 0xffff;
    mShownHoldFrame = (u16) (gHoldFrameIndex - 1) & 3;
    CycleBg2HoldTileImages();
    CopyBg2FrameImages(gCycleFrameIndex);
    charData = BG2_CHAR_U8();
    MIi_CpuCopy16(gBg2CharSourceBlock + 0x1300, charData + 0x1480, 0x80);
    MIi_CpuCopy16(gBg2CharSourceBlock + 0x1380, charData + 0x1c80, 0x80);
    MIi_CpuClear16(0, charData + 0x1380, 0x80);
    MIi_CpuClear16(0, charData + 0x1b80, 0x80);
    mBg2CopyFlags = 0;
    FreeBuffersAndLoadBgPalettes();
    FillBg3AndBg2Screens();
    LoadQuadGridResources();
    LoadBg1AndBg3ScreenData();
    ClearAttributeRectsAndLimits();
    for (i = 0; i < GetParticipantCount(); i++) {
        Vector *entryPosition = &gSlotEntryPositions[i];
        Vector position;
        position.x = entryPosition->x;
        position.y = entryPosition->y;
        position.z = entryPosition->z;
        ResetSlot(&position, i, TRUE);
    }
    return 1;
}

s32 TileMapViewProcess::Release() {
    u16 i;

    gPendingScreenWriteCount = 0;
    if (gLineScrollBufferIndex != 0) {
        if (MI_IsDmaBusy(1) == 1) {
            MI_StopDma(1);
        }
        if (MI_IsDmaBusy(2) == 1) {
            MI_StopDma(2);
        }
        gLineScrollBufferIndex = 0;
    }
    gBgScrollModeBits = 0;
    if (gFirstBg1LineScrollBuffer != NULL) {
        ForwardFreeToCurrentHeap(gFirstBg1LineScrollBuffer);
        gFirstBg1LineScrollBuffer = NULL;
    }
    if (gSecondBg1LineScrollBuffer != NULL) {
        ForwardFreeToCurrentHeap(gSecondBg1LineScrollBuffer);
        gSecondBg1LineScrollBuffer = NULL;
    }
    if (gFirstBg3LineScrollBuffer != NULL) {
        ForwardFreeToCurrentHeap(gFirstBg3LineScrollBuffer);
        gFirstBg3LineScrollBuffer = NULL;
    }
    if (gSecondBg3LineScrollBuffer != NULL) {
        ForwardFreeToCurrentHeap(gSecondBg3LineScrollBuffer);
        gSecondBg3LineScrollBuffer = NULL;
    }
    if (gSavedBg3ScreenBySlot[0] != NULL) {
        ForwardFreeToCurrentHeap(gSavedBg3ScreenBySlot[0]);
        gSavedBg3ScreenBySlot[0] = NULL;
    }
    if (gSavedBg3ScreenBySlot[1] != NULL) {
        ForwardFreeToCurrentHeap(gSavedBg3ScreenBySlot[1]);
        gSavedBg3ScreenBySlot[1] = NULL;
    }
    for (i = 0; i < 128; i++) {
        if (gTilePages[i] != NULL) {
            ForwardFreeToCurrentHeap(gTilePages[i]);
        }
        gTilePages[i] = NULL;
        if (i >= 6) {
            if (gAttributePages[i] != NULL) {
                ForwardFreeToCurrentHeap(gAttributePages[i]);
            }
            gAttributePages[i] = NULL;
        }
    }
    if (gTileFlagTable != NULL) {
        ForwardFreeToCurrentHeap(gTileFlagTable);
        gTileFlagTable = NULL;
    }
    if (gTileImageFileBuffer != NULL) {
        ForwardFreeToCurrentHeap(gTileImageFileBuffer);
        gTileImageFileBuffer = NULL;
    }
    if (gNeverAssignedBuffer != NULL) {
        ForwardFreeToCurrentHeap(gNeverAssignedBuffer);
        gNeverAssignedBuffer = NULL;
    }
    if (gFirstPaletteTable != NULL) {
        ForwardFreeToCurrentHeap(gFirstPaletteTable);
        gFirstPaletteTable = NULL;
    }
    if (gPaletteCycleTable != NULL) {
        ForwardFreeToCurrentHeap(gPaletteCycleTable);
        gPaletteCycleTable = NULL;
    }
    if (gSecondPaletteTable != NULL) {
        ForwardFreeToCurrentHeap(gSecondPaletteTable);
        gSecondPaletteTable = NULL;
    }
    return 1;
}

void TileMapViewProcess::NotifyEndRequested() {}

s32 TileMapViewProcess::DrawObject() {
    RefreshQuadGridCells(gOwnParticipantIndex);
    DrawQuadGrid(gOwnParticipantIndex);
    return 1;
}

void TileMapView::AdvanceGlobalTimer() {
    u16 remaining;

    remaining = gGlobalTimerRemaining;
    if (remaining == 0 && gGlobalTimerId == 0) {
        return;
    }
    if (gGlobalTimerId != 0) {
        remaining = remaining - 1;
        if (remaining == 0) {
            gGlobalTimerId = 0;
            RequestSoundEndIfLastRequest(18);
        } else if (gGlobalTimerCycle != 0xffff) {
            gGlobalTimerCycle = gGlobalTimerCycle + 1;
            if (gGlobalTimerCycle >= 60) {
                gGlobalTimerCycle = 0;
            }
        }
    }
    gGlobalTimerRemaining = remaining;
}

void TileMapView::AdvanceFilledRightWithWrapMask(s32 slot, u16 column) {
    u16 filledRightBefore;
    u16 wrapMask;
    s32 alignedWrapMask;
    u16 filledRightNext;

    column = (u16) (column + (u16) (mFillOffset[slot] + 0x170)) & 0xfff0;
    wrapMask = mWrapMask;
    filledRightBefore = mFilledRight;
    column &= wrapMask;
    filledRightNext = filledRightBefore;
    filledRightNext &= wrapMask;
    if (column == 0) {
        if ((filledRightBefore & 0xff00) != 0) {
            column = (u16) (wrapMask + 1);
            if (filledRightNext == 0) {
                filledRightNext = (u16) (wrapMask - 15);
                mFilledRight = filledRightNext;
            }
        }
    } else if ((column & 0xff00) != 0) {
        if (filledRightNext == 0) {
            filledRightNext = (u16) (wrapMask + 1);
            mFilledRight = filledRightNext;
        } else {
            alignedWrapMask = wrapMask & 0xfff0;
            if (column == alignedWrapMask) {
                if ((filledRightNext & 0xff00) == 0) {
                    filledRightNext = (u16) (alignedWrapMask - 16);
                }
            }
        }
    } else if (filledRightNext >= (wrapMask & 0xff00)) {
        column = (u16) (column + (u16) (wrapMask + 1));
    }
    if (filledRightNext == column) {
        return;
    }
    if ((s16) filledRightNext >= (s16) column) {
        filledRightNext = (u16) (column & 0xfff0);
    } else {
        CopyColumnToBg2Screen(filledRightNext, mFilledTop, 0);
        filledRightNext += 16;
    }
    mFilledRight = filledRightNext;
}

void TileMapView::AdvanceFilledLeftWithWrapMask(s32 slot, u16 column) {
    u16 filledLeftBefore;
    u16 wrapMask;
    u16 filledLeftNext;

    column = (u16) (column - (u16) (0x80 - mFillOffset[slot])) & 0xfff0;
    wrapMask = mWrapMask;
    filledLeftBefore = mFilledLeft;
    column &= wrapMask;
    filledLeftNext = filledLeftBefore;
    filledLeftNext &= wrapMask;
    if (column == 0) {
        if ((filledLeftBefore & 0xff00) != 0) {
            column = (u16) (wrapMask + 1);
            if (filledLeftNext == 0) {
                filledLeftNext = (u16) (wrapMask + 17);
                mFilledLeft = filledLeftNext;
            }
        }
    } else if ((column & 0xff00) != 0) {
        if (filledLeftNext == 0) {
            filledLeftNext = (u16) (wrapMask + 1);
            mFilledLeft = filledLeftNext;
        } else if (column >= wrapMask - 15) {
            filledLeftNext = (u16) (wrapMask + 17);
            mFilledLeft = filledLeftNext;
        }
    } else if (filledLeftNext >= (wrapMask & 0xff00)) {
        filledLeftNext = 0;
    }
    if (filledLeftNext == column) {
        return;
    }
    if ((s16) filledLeftNext <= (s16) column) {
        filledLeftNext = (u16) (column & 0xfff0);
    } else {
        CopyColumnToBg2Screen(filledLeftNext, mFilledTop, 0);
        filledLeftNext -= 16;
    }
    mFilledLeft = filledLeftNext;
}

void TileMapView::AdvanceFilledRightByRegion(s32 slot, u16 column) {
    u16 targetColumn;
    u16 filledColumn;
    u16 partMaxColumn;

    targetColumn = mFillOffset[slot] + 0x170;
    targetColumn = column + targetColumn;
    targetColumn &= 0xfff0;
    filledColumn = mFilledRight;
    if (filledColumn == targetColumn) {
        return;
    }
    if ((s16) filledColumn < (s16) targetColumn) {
        column = mRightFillSourceColumn;
        if (column != 0) {
            partMaxColumn = (u16) (mRegionRecords[mRegionIndex[slot]]
                                       .mParts[(u8) (gRegionPartNumber[slot] - 1)]
                                       .mBounds.mHorizontalMax >>
                                   12) &
                            0xfff0;
            if (!((s16) filledColumn <= (s16) partMaxColumn)) {
                column = column + (u16) (filledColumn - partMaxColumn);
            } else {
                column = 0;
            }
        }
        CopyColumnToBg2Screen(filledColumn, mFilledTop, column);
        filledColumn += 16;
    } else {
        filledColumn = targetColumn;
    }
    mFilledRight = filledColumn;
}

void TileMapView::AdvanceFilledLeftByRegion(s32 slot, u16 column) {
    u16 targetColumn;
    u16 filledColumn;
    u16 partMaxColumn;

    targetColumn = 0x80 - mFillOffset[slot];
    targetColumn = column - targetColumn;
    targetColumn &= 0xfff0;
    filledColumn = mFilledLeft;
    if (filledColumn == targetColumn) {
        return;
    }
    if ((s16) filledColumn > (s16) targetColumn) {
        column = mLeftFillSourceColumn;
        if (column != 0) {
            partMaxColumn = (u16) (mRegionRecords[mRegionIndex[slot]]
                                       .mParts[(u8) (gRegionPartNumber[slot] - 1)]
                                       .mBounds.mHorizontalMax >>
                                   12) &
                            0xfff0;
            if (!((s16) filledColumn >= (s16) partMaxColumn)) {
                column = column - (u16) (partMaxColumn - filledColumn);
            } else {
                column = 0;
            }
        }
        CopyColumnToBg2Screen(filledColumn, mFilledTop, column);
        filledColumn -= 16;
    } else {
        filledColumn = targetColumn;
    }
    mFilledLeft = filledColumn;
}

void TileMapView::AdvanceFilledTop(s32 scrollY) {
    u16 filledTop;
    filledTop = mFilledTop;
    if (filledTop == (u16) ((u32) ((u16) (scrollY - 0x80) & 0xfff0))) {
        return;
    }
    if ((s16) filledTop > (s16) ((u16) ((u32) ((u16) (scrollY - 0x80) & 0xfff0)))) {
        CopyRowToBg2Screen(mFilledLeft, filledTop);
        filledTop -= 16;
    } else {
        filledTop = (u16) ((u32) ((u16) (scrollY - 0x80) & 0xfff0));
    }
    mFilledTop = filledTop;
}

void TileMapView::AdvanceFilledBottom(s32 scrollY) {
    u16 targetRow;
    u16 filledBottom;
    filledBottom = mFilledBottom;
    targetRow = (u16) (scrollY + 0x170) & 0xfff0;
    if (filledBottom == targetRow) {
        return;
    }
    if ((s16) filledBottom < (s16) targetRow) {
        CopyRowToBg2Screen(mFilledLeft, filledBottom);
        filledBottom += 16;
    } else {
        filledBottom = targetRow;
    }
    mFilledBottom = filledBottom;
}

// Steps the BG2 screen fill edges toward the scroll position, with the wrap mask pair or the region pair.
void TileMapView::AdvanceBg2ScreenFillAndLineScroll(s32 slot) {
    u16 x;
    u16 y;

    x = gHorizontalScrolls[slot].mMainScroll >> 12;
    y = gVerticalScrolls[slot].mMainScroll >> 12;
    if (gMirrorTransitionState == 5) {
        return;
    }
    if (mBg2Screens[slot].mScreenIndex == BG2_SCREEN_INDEX_MIRRORED) {
        x += mMirrorWidth;
    }
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP) != 0) {
        AdvanceFilledRightWithWrapMask(slot, x);
        AdvanceFilledLeftWithWrapMask(slot, x);
    } else {
        AdvanceFilledRightByRegion(slot, x);
        AdvanceFilledLeftByRegion(slot, x);
    }
    AdvanceFilledTop(y);
    AdvanceFilledBottom(y);
    if (gLineScrollBufferIndex != 0) {
        RefreshLineScrollBuffers(slot);
    }
}

s32 TileMapViewProcess::AdvanceOnExecute() {
    u8 i;
    s32 currentSlot;
    s32 x;
    s32 y;

    currentSlot = gCurrentSlot;
    if (gIsTilePageRestoreRequested != 0) {
        RestoreTilePagesFromBackup();
    }
    if (gMenuOpen != 0) {
        mPrevScale[currentSlot] = gZoom[currentSlot];
        return 1;
    }
    if (mMirrorBuffer != NULL) {
        ForwardFreeToCurrentHeap(mMirrorBuffer);
        mMirrorBuffer = NULL;
    }
    {
        Vector viewCenter;
        for (i = 0; i < (s32) GetParticipantCount(); i++) {
            if (GetObjectBySlot(i) == NULL) {
                continue;
            }
            x = gHorizontalScrolls[i].mMainScroll;
            y = gVerticalScrolls[i].mMainScroll;
            RefreshViewCenterAndVelocityBySlot(i);
            Vector *zq = &gSlotViewCenterPos[i];
            viewCenter.x = zq->x;
            viewCenter.y = zq->y;
            viewCenter.z = zq->z;
            UpdateScrollBounds(((viewCenter.x << 4) >> 16), (s16) (-(viewCenter.y >> 12)), i, 0);
            RefreshViewCenter(&viewCenter, i);
            RefreshViewMatrix(i);
            RefreshViewSize(i);
            UpdateSlotScroll(&viewCenter, &gSlotViewVelocity[i], i);
            gSlotViewVelocity[i].x = gHorizontalScrolls[i].mMainScroll - x;
            gSlotViewVelocity[i].y = gVerticalScrolls[i].mMainScroll - y;
            gSlotViewVelocity[i].z = 0;
            AdvanceMirrorTransition(i);
            ActivateRegionPartAtPlayer(&viewCenter, i);
            UpdateActiveRegionPart(&viewCenter, i);
        }
        coop_views_shared();  // PORT: coop
    }
    if ((u8) (gExecuteBlockedMask & 4) == 0 && (gCourseEndFlags & COURSE_END_SLOT_BITS) == 0) {
        AdvanceGlobalTimer();
        CycleThemeTileImages();
        AdvanceTileWriteTimers();
    } else if ((gCourseEndFlags & COURSE_END_SLOT_BITS) != 0) {
        CycleThemeTileImages();
    }
    AdvanceBg2ScreenFillAndLineScroll(currentSlot);
    RefreshBgScrollPositions(currentSlot);
    mPrevScale[currentSlot] = gZoom[currentSlot];
    return 1;
}

s32 GetRectPaletteIndex(u32 rectId) {
    u16 screenIndex;

    screenIndex = GetBg1EntryOrFirst(GetRectBg1BackgroundId(rectId))->mScreenIndex;
    if (screenIndex >= 0x4c) {
        screenIndex = 0;
    }
    return gBg1ScreenPaletteIndices[screenIndex];
}
