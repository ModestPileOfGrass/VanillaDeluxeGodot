#include "ov008/line_glyphs.h"
#include "main/sound_requests.h"
#include "main/display_and_geometry_init.h"
#include "types.h"
#include "main/remembered_game_state.h"
#include "main/file_loading.h"
#include "main/file_slot_loading.h"
#include "main/sub_oam_entries.h"
#include "main/line_attachment.h"
#include "ov008/fixed_orthographic_camera.h"
#include "ov008/staffroll_scene.h"
#include "ov008/staffroll_files_and_textures.h"
#include "ov008/staffroll_queued_uploads.h"
#include "main/second_startup_screen.h"
#include "ov008/common.h"
#include "ov008/world_select_camera.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "linked_list_ops.h"
#include "fixed_arctangent.h"
#include "main/sound_ids.h"

u8 gLineEntry107TextBytes[4] = {0x12, 0x11, 3, 0x69};
u16 gSubBgPaletteValues[2] = {0xffff, 0};
u8 gLineEntry73TextBytes[8] = {0x0c, 0x14, 0x12, 8, 2, 0x69};
u8 gLineEntry92TextBytes[8] = {3, 4, 1, 0x14, 6, 0x69};
u8 gLineEntry78TextBytes[8] = {0x15, 0x0e, 8, 2, 4, 0x69};
OamSourceEntry gGlyphOamSource = {0x40000000, 0xffff0000};
u8 gLineEntry88TextBytes[12] = {0x0a, 0x1e, 0x22, 0x33, 0x28, 0x68, 0x0a, 0x1a, 0x2d, 0x28, 0x69};
u8 gLineEntry30TextBytes[12] = {0x14, 8, 0x68, 3, 4, 0x12, 8, 6, 0x0d, 0x69};
u8 gLineEntry58TextBytes[12] = {0x0c, 0x1a, 0x2c, 0x1a, 0x2b, 0x2e, 0x68, 0x0d, 0x22, 0x22, 0x69};
u8 gLineEntry3TextBytes[12] = {0x0f, 0x11, 0x0e, 3, 0x14, 2, 4, 0x11, 0x69};
u8 gLineEntry74TextBytes[12] = {0, 0x2c, 0x2e, 0x24, 0x1a, 0x68, 0x0e, 0x2d, 0x1a, 0x69};
u8 gLineEntry72TextBytes[12] = {0x0a, 0x28, 0x23, 0x22, 0x68, 0x0a, 0x28, 0x27, 0x1d, 0x28, 0x69};
u8 gLineEntry99TextBytes[12] = {0x0b, 0x1e, 0x2c, 0x25, 0x22, 0x1e, 0x68, 0x12, 0x30, 0x1a, 0x27, 0x69};
u8 gLineEntry36TextBytes[12] = {0x12, 0x1a, 0x32, 0x1a, 0x24, 0x1a, 0x68, 0x18, 0x1a, 0x27, 0x28, 0x69};
u8 gLineEntry5TextBytes[12] = {3, 8, 0x11, 4, 2, 0x13, 0x0e, 0x11, 0x69};
u8 gLineEntry62TextBytes[12] = {0x0f, 0x11, 0x0e, 6, 0x11, 0, 0x0c, 0x0c, 8, 0x0d, 6, 0x69};
u8 gLineEntry83TextBytes[12] = {0x18, 0x28, 0x68, 0x0e, 0x21, 0x27, 0x22, 0x2c, 0x21, 0x22, 0x69};
u8 gLineEntry45TextBytes[12] = {4, 0x22, 0x23, 0x22, 0x68, 0x0d, 0x28, 0x2d, 0x28, 0x69};
u8 gLineEntry105TextBytes[12] = {0x13, 0x22, 0x26, 0x68, 0x0e, 0x67, 0x0b, 0x1e, 0x1a, 0x2b, 0x32, 0x69};
u8 gLineEntry110TextBytes[12] = {0x12, 0x14, 0x0f, 4, 0x11, 0x15, 8, 0x12, 0x0e, 0x11, 0x69};
u8 gLineEntry108TextBytes[12] = {4, 0x26, 0x22, 0x68, 0x13, 0x28, 0x26, 0x22, 0x2d, 0x1a, 0x69};
u8 gLineEntry98TextBytes[12] = {9, 0x1e, 0x1f, 0x1f, 0x68, 0x0c, 0x22, 0x25, 0x25, 0x1e, 0x2b, 0x69};
u8 gLineEntry95TextBytes[12] = {3, 0x1e, 0x29, 0x1a, 0x2b, 0x2d, 0x26, 0x1e, 0x27, 0x2d, 0x69};
u8 gLineEntry9TextBytes[12] = {0x13, 0x1a, 0x24, 0x2e, 0x68, 0x0c, 0x1a, 0x2d, 0x28, 0x1b, 0x1a, 0x69};
u8 gLineEntry100TextBytes[12] = {1, 0x22, 0x25, 0x25, 0x68, 0x13, 0x2b, 0x22, 0x27, 0x1e, 0x27, 0x69};
u8 gLineEntry85TextBytes[12] = {0, 0x32, 0x1a, 0x68, 0x0e, 0x32, 0x1a, 0x26, 0x1a, 0x69};
u8 gLineEntry57TextBytes[12] = {0x0f, 0x11, 0x0e, 6, 0x11, 0, 0x0c, 0x0c, 8, 0x0d, 6, 0x69};
u8 gLineEntry16TextBytes[16] = {0x12, 0x21, 0x22, 0x27, 0x32, 0x1a, 0x68, 7,
                                0x22, 0x2b, 0x1a, 0x2d, 0x1a, 0x24, 0x1e, 0x69};
u8 gLineEntry6TextBytes[16] = {0x12, 0x21, 0x22, 0x20, 0x1e, 0x32, 0x2e, 0x24,
                               0x22, 0x68, 0,    0x2c, 0x2e, 0x24, 0x1e, 0x69};
u8 gLineEntry17TextBytes[16] = {3, 4, 0x12, 8, 6, 0x0d, 0x68, 3, 8, 0x11, 4, 2, 0x13, 0x0e, 0x11, 0x69};
u8 gLineEntry18TextBytes[16] = {0x0c, 0x1a, 0x2c, 0x1a, 0x27, 0x1a, 0x28, 0x68,
                                0,    0x2b, 0x22, 0x26, 0x28, 0x2d, 0x28, 0x69};
u8 gLineEntry0TextBytes[16] = {0x12, 0x2d, 0x1a, 0x1f, 0x1f, 0x68, 2, 0x2b, 0x1e, 0x1d, 0x22, 0x2d, 0x2c, 0x69};
u8 gLineEntry64TextBytes[16] = {0x0d, 0x28, 0x2b, 0x22, 0x21, 0x22, 0x2c, 0x1a,
                                0x68, 0,    0x2c, 0x21, 0x22, 0x1d, 0x1a, 0x69};
u8 gLineEntry104TextBytes[16] = {0x11, 0x22, 0x1c, 0x21, 0x68, 0, 0x26, 0x2d, 0x28, 0x30, 0x1e, 0x2b, 0x69};
u8 gLineEntry47TextBytes[16] = {0x12, 0x1a, 0x2d, 0x28, 0x2b, 0x2e, 0x68, 0x13,
                                0x1a, 0x24, 0x1a, 0x21, 0x1a, 0x2d, 0x1a, 0x69};
u8 gLineEntry31TextBytes[16] = {7, 0x22, 0x1d, 0x1e, 0x24, 0x1a, 0x33, 0x2e, 0x68, 0x0e, 0x2d, 0x1a, 0x69};
u8 gLineEntry15TextBytes[16] = {7,    0x1a, 0x2b, 0x2e, 0x24, 0x1a, 0x68, 0x0a,
                                0x1a, 0x24, 0x22, 0x27, 0x2e, 0x26, 0x1a, 0x69};
u8 gLineEntry56TextBytes[16] = {0x0a, 0x1e, 0x22, 0x23, 0x22, 0x68, 0x13, 0x1a,
                                0x24, 0x1a, 0x21, 0x1a, 0x2c, 0x21, 0x22, 0x69};
u8 gLineEntry69TextBytes[16] = {0x18, 0x2e, 0x22, 0x1c, 0x21, 0x22, 0x68, 0x18,
                                0x1a, 0x26, 0x1a, 0x26, 0x28, 0x2d, 0x28, 0x69};
u8 gLineEntry39TextBytes[16] = {0x0c, 0x22, 0x2d, 0x2c, 0x2e, 0x24, 0x28, 0x68, 0x0e, 0x24, 0x1a, 0x1d, 0x1a, 0x69};
u8 gLineEntry91TextBytes[16] = {0x18, 0x28, 0x2c, 0x21, 0x22, 0x2d, 0x28, 0x68,
                                0x18, 0x1a, 0x2c, 0x2e, 0x1d, 0x1a, 0x69};
u8 gLineEntry52TextBytes[16] = {7, 0x22, 0x2c, 0x1a, 0x2c, 0x21, 0x22, 0x68, 0x0e, 0x24, 0x1a, 0x1d, 0x1a, 0x69};
u8 gLineEntry113TextBytes[16] = {0x12, 0x1a, 0x2d, 0x28, 0x2b, 0x2e, 0x68, 8, 0x30, 0x1a, 0x2d, 0x1a, 0x69};
u8 gLineEntry75TextBytes[16] = {7, 0x1a, 0x23, 0x22, 0x26, 0x1e, 0x68, 0x16, 0x1a, 0x24, 0x1a, 0x22, 0x69};
u8 gLineEntry102TextBytes[16] = {0x0d, 0x0e, 0x11, 0x13, 7, 0x68, 0, 0x0c, 4, 0x11, 8, 2, 0, 0x0d, 0x69};
u8 gLineEntry81TextBytes[16] = {0x12, 0x21, 0x22, 0x20, 0x1e, 0x1f, 0x2e, 0x26, 0x22, 0x68, 7, 0x22, 0x27, 0x28, 0x69};
u8 gLineEntry38TextBytes[16] = {0x0c, 0x1a, 0x2b, 0x22, 0x24, 0x28, 0x68, 0x12,
                                0x1a, 0x27, 0x1e, 0x1f, 0x2e, 0x23, 0x22, 0x69};
u8 gLineEntry84TextBytes[16] = {0x0a, 0x1a, 0x27, 0x1a, 0x1e, 0x68, 0x0a, 0x28, 0x1b, 0x1a, 0x2d, 0x1a, 0x69};
u8 gLineEntry26TextBytes[16] = {0x0c, 0x22, 0x24, 0x22, 0x68, 0x16, 0x1a, 0x2d, 0x1a, 0x27, 0x1a, 0x1b, 0x1e, 0x69};
u8 gLineEntry77TextBytes[16] = {0x13, 0x1a, 0x22, 0x23, 0x2e, 0x68, 0x12, 0x2e, 0x33, 0x2e, 0x24, 0x22, 0x69};
u8 gLineEntry49TextBytes[16] = {0x0a, 0x22, 0x32, 0x28, 0x2c, 0x21, 0x22, 0x68, 0x0a, 0x28, 0x1d, 0x1a, 0x69};
u8 gLineEntry21TextBytes[16] = {0, 0x24, 0x22, 0x24, 0x28, 0x68, 7, 0x22, 0x2b, 0x28, 0x27, 0x28, 0x69};
u8 gLineEntry14TextBytes[16] = {0x0a, 0x28, 0x2c, 0x28, 0x27, 0x28, 0x68, 0x0e, 0x24, 0x22, 0x27, 0x1a, 0x69};
u8 gLineEntry34TextBytes[16] = {0x0a, 0x1e, 0x22, 0x23, 0x22, 0x2b, 0x28, 0x68, 8, 0x27, 0x28, 0x2e, 0x1e, 0x69};
u8 gLineEntry33TextBytes[16] = {4, 5, 5, 4, 2, 0x13, 0x12, 0x68, 3, 4, 0x12, 8, 6, 0x0d, 0x69};
u8 gLineEntry65TextBytes[16] = {0x13, 0x1a, 0x24, 0x1a, 0x1f, 0x2e, 0x26, 0x22, 0x68, 0x0d, 0x28, 0x26, 0x1a, 0x69};
u8 gLineEntry109TextBytes[16] = {0x13, 0x1a, 0x24, 0x1a, 0x24, 0x28, 0x68, 8, 0x2c, 0x21, 0x22, 0x22, 0x69};
u8 gLineEntry70TextBytes[16] = {0x18, 0x2e, 0x24, 0x1a, 0x2b, 0x22, 0x68, 0x12, 0x2e, 0x33, 0x2e, 0x24, 0x22, 0x69};
u8 gLineEntry28TextBytes[16] = {0x13, 0x1a, 0x1e, 0x24, 0x28, 0x68, 0x12, 0x2e,
                                0x20, 0x1a, 0x30, 0x1a, 0x2b, 0x1a, 0x69};
u8 gLineEntry93TextBytes[16] = {0x0a, 0x22, 0x26, 0x22, 0x21, 0x1a, 0x2b, 0x2e, 0x68, 7, 0x32, 0x28, 0x1d, 0x28, 0x69};
u8 gLineEntry103TextBytes[16] = {0x0b, 0x0e, 2, 0, 0x0b, 8, 0x19, 0, 0x13, 8, 0x0e, 0x0d, 0x69};
u8 gLineEntry35TextBytes[16] = {0x0c, 0x28, 0x2d, 0x28, 0x1a, 0x24, 0x22, 0x68, 5, 0x2e, 0x24, 0x2e, 0x1d, 0x1a, 0x69};
u8 gLineEntry24TextBytes[16] = {5, 8, 4, 0x0b, 3, 0x68, 3, 4, 0x12, 8, 6, 0x0d, 0x69};
u8 gLineEntry101TextBytes[16] = {0x0d, 0x1a, 0x2d, 0x1e, 0x68, 1, 0x22, 0x21, 0x25, 0x1d, 0x28, 0x2b, 0x1f, 0x1f, 0x69};
u8 gLineEntry23TextBytes[16] = {0x11, 0x32, 0x2e, 0x23, 0x22, 0x68, 0x0a, 0x28,
                                0x1b, 0x1a, 0x32, 0x1a, 0x2c, 0x21, 0x22, 0x69};
u8 gLineEntry106TextBytes[16] = {0x12, 0x0f, 4, 2, 8, 0, 0x0b, 0x68, 0x13, 7, 0, 0x0d, 0x0a, 0x12, 0x69};
u8 gLineEntry63TextBytes[16] = {6, 0x1e, 0x27, 0x2d, 0x1a, 0x2b, 0x28, 0x68, 0x13, 0x1a, 0x24, 0x1a, 0x24, 0x22, 0x69};
u8 gLineEntry67TextBytes[16] = {0x0a, 0x1e, 0x27, 0x33, 0x28, 0x68, 7, 0x1a, 0x32, 0x1a, 0x24, 0x1a, 0x30, 0x1a, 0x69};
u8 gLineEntry82TextBytes[16] = {6, 0x11, 0, 0x0f, 7, 8, 2, 0x68, 0x12, 0x14, 0x0f, 0x0f, 0x0e, 0x11, 0x13, 0x69};
u8 gLineEntry71TextBytes[16] = {0x12, 0x0e, 0x14, 0x0d, 3, 0x68, 3, 8, 0x11, 4, 2, 0x13, 0x0e, 0x11, 0x69};
u8 gLineEntry4TextBytes[16] = {7,    0x22, 0x2b, 0x28, 0x32, 0x2e, 0x24, 0x22,
                               0x68, 0x0a, 0x22, 0x26, 0x2e, 0x2b, 0x1a, 0x69};
u8 gLineEntry2TextBytes[16] = {0x13, 0x1a, 0x24, 0x1a, 0x2c, 0x21, 0x22, 0x68,
                               0x13, 0x1e, 0x33, 0x2e, 0x24, 0x1a, 0x69};
u8 gLineEntry25TextBytes[16] = {0x18, 0x1a, 0x2c, 0x2e, 0x32, 0x28, 0x68, 8, 0x30, 0x1a, 0x30, 0x1a, 0x24, 0x22, 0x69};
u8 gLineEntry90TextBytes[16] = {7, 0x22, 0x2b, 0x28, 0x27, 0x28, 0x1b, 0x2e, 0x68, 0x0a, 0x1a, 0x24, 0x2e, 0x22, 0x69};
u8 gLineEntry29TextBytes[16] = {7,    0x22, 0x2b, 0x28, 0x2d, 0x1a, 0x24, 0x1e,
                                0x68, 0x0e, 0x2d, 0x2c, 0x2e, 0x1b, 0x28, 0x69};
u8 gLineEntry60TextBytes[20] = {0x0c, 0x1a, 0x2c, 0x1a, 0x2b, 0x28, 0x68, 0x12, 0x1a,
                                0x24, 0x1a, 0x24, 0x22, 0x1b, 0x1a, 0x2b, 0x1a, 0x69};
u8 gLineEntry11TextBytes[20] = {0x0c, 0x1a, 0x2c, 0x1a, 0x2d, 0x1a, 0x24, 0x1a, 0x68,
                                0x13, 0x1a, 0x24, 0x1e, 0x26, 0x28, 0x2d, 0x28, 0x69};
u8 gLineEntry8TextBytes[20] = {0x0c, 0x1a, 0x2c, 0x1a, 0x21, 0x22, 0x2b, 0x28, 0x68,
                               8,    0x26, 0x1a, 0x22, 0x33, 0x2e, 0x26, 0x22, 0x69};
u8 gLineEntry12TextBytes[20] = {0x18, 0x1a, 0x2c, 0x2e, 0x21, 0x22, 0x2c, 0x1a, 0x68,
                                0x18, 0x1a, 0x26, 0x1a, 0x26, 0x2e, 0x2b, 0x1a, 0x69};
u8 gLineEntry86TextBytes[20] = {0x13, 0x2c, 0x2e, 0x32, 0x28, 0x2c, 0x21, 0x22, 0x68,
                                0x16, 0x1a, 0x2d, 0x1a, 0x27, 0x1a, 0x1b, 0x1e, 0x69};
u8 gLineEntry89TextBytes[20] = {0x13, 4,    2,    7,    0x0d, 8,    2,    0,    0x0b,
                                0x68, 0x12, 0x14, 0x0f, 0x0f, 0x0e, 0x11, 0x13, 0x69};
u8 gLineEntry32TextBytes[20] = {0x13, 0x1a, 0x24, 0x1a, 0x21, 0x22, 0x2b, 0x28, 0x68, 7,
                                0x1a, 0x26, 0x1a, 0x20, 0x2e, 0x1c, 0x21, 0x22, 0x69};
u8 gLineEntry46TextBytes[20] = {0x0f, 0x0b, 0, 0x18, 4,    0x11, 0x68, 0x0f, 0x11, 0x0e,
                                6,    0x11, 0, 0x0c, 0x0c, 8,    0x0d, 6,    0x69};
u8 gLineEntry66TextBytes[20] = {0x12, 0x18, 0x12, 0x13, 4,    0x0c, 0x68, 0x0f, 0x11, 0x0e,
                                6,    0x11, 0,    0x0c, 0x0c, 8,    0x0d, 6,    0x69};
u8 gLineEntry112TextBytes[20] = {4,    0x17, 4,    2, 0x14, 0x13, 8, 0x15, 4,   0x68,
                                 0x0f, 0x11, 0x0e, 3, 0x14, 2,    4, 0x11, 0x69};
u8 gLineEntry10TextBytes[20] = {0x0c, 0,    0x0f, 0x68, 0x66, 0x68, 0x0b, 4,    0x15, 4,
                                0x0b, 0x68, 3,    4,    0x12, 8,    6,    0x0d, 0x69};
u8 gLineEntry13TextBytes[20] = {0x0c, 0,    0x0f, 0x68, 0x66, 0x68, 0x0b, 4,    0x15, 4,
                                0x0b, 0x68, 3,    4,    0x12, 8,    6,    0x0d, 0x69};
u8 gLineEntry94TextBytes[20] = {0x0d, 0x0e, 0,    0x68, 0x0f, 0x2b, 0x28, 0x1d, 0x2e, 0x1c,
                                0x2d, 0x68, 0x13, 0x1e, 0x2c, 0x2d, 0x22, 0x27, 0x20, 0x69};
u8 gLineEntry68TextBytes[20] = {0x18, 0x28, 0x2c, 0x21, 0x22, 0x2d, 0x1a, 0x24, 0x1a, 0x68,
                                0x13, 0x1a, 0x24, 0x1e, 0x2c, 0x21, 0x22, 0x2d, 0x1a, 0x69};
u8 gLineEntry80TextBytes[20] = {3,    4, 0x0c, 0x0e, 0x68, 0x12, 2,    4,    0x0d, 4,
                                0x68, 3, 8,    0x11, 4,    2,    0x13, 0x0e, 0x11, 0x69};
u8 gLineEntry7TextBytes[20] = {0, 0x12, 0x12, 8, 0x12, 0x13, 0,    0x0d, 0x13, 0x68,
                               3, 8,    0x11, 4, 2,    0x13, 0x0e, 0x11, 0x12, 0x69};
u8 gLineEntry87TextBytes[20] = {0x0f, 0x11, 0x0e, 6, 0x11, 4,    0x12, 0x12, 0x68, 0x0c,
                                0,    0x0d, 0,    6, 4,    0x0c, 4,    0x0d, 0x13, 0x69};
u8 gLineEntry27TextBytes[20] = {0x16, 0x0e, 0x11, 0x0b, 3, 0x68, 0x0c, 0, 0x0f, 0x68, 3, 4, 0x12, 8, 6, 0x0d, 0x69};
u8 gLineEntry96TextBytes[20] = {0x12, 0x14, 0x0f, 4, 0x11, 0x68, 0x0c, 0, 0x11, 8, 0x0e, 0x68, 2, 0x0b, 0x14, 1, 0x69};
u8 gLineEntry40TextBytes[20] = {0x0c, 0x1a, 0x2c, 0x1a, 0x1a, 0x24, 0x22, 0x68, 8,
                                0x2c, 0x21, 0x22, 0x24, 0x1a, 0x30, 0x1a, 0x69};
u8 gLineEntry42TextBytes[20] = {0x13, 0x28, 0x2c, 0x21, 0x22, 0x21, 0x22, 0x24, 0x28,
                                0x68, 0x0d, 0x1a, 0x24, 0x1a, 0x20, 0x28, 0x69};
u8 gLineEntry43TextBytes[20] = {0x0c, 0, 8, 0x0d, 0x68, 0x0f, 0x11, 0x0e, 6, 0x11, 0, 0x0c, 0x0c, 8, 0x0d, 6, 0x69};
u8 gLineEntry51TextBytes[20] = {0x13, 0x1a, 0x2d, 0x2c, 0x2e, 0x28, 0x68, 0x0d, 0x22,
                                0x2c, 0x21, 0x22, 0x32, 0x1a, 0x26, 0x1a, 0x69};
u8 gLineEntry53TextBytes[20] = {0x18, 0x1a, 0x2c, 0x2e, 0x27, 0x1a, 0x2b, 0x22, 0x68,
                                0x12, 0x28, 0x1e, 0x23, 0x22, 0x26, 0x1a, 0x69};
u8 gLineEntry61TextBytes[20] = {7,    0x22, 0x2b, 0x28, 0x26, 0x22, 0x1c, 0x21, 0x22,
                                0x68, 0x0c, 0x22, 0x32, 0x1a, 0x24, 0x1e, 0x69};
u8 gLineEntry111TextBytes[20] = {0x12, 0x21, 0x22, 0x20, 0x1e, 0x2b, 0x2e, 0x68, 0x0c,
                                 0x22, 0x32, 0x1a, 0x26, 0x28, 0x2d, 0x28, 0x69};
u8 gLineEntry1TextBytes[20] = {6, 4, 0x0d, 4, 0x11, 0, 0x0b, 0x68, 0x0f, 0x11, 0x0e, 3, 0x14, 2, 4, 0x11, 0x69};
u8 gLineEntry79TextBytes[20] = {2,    0x21, 0x1a, 0x2b, 0x25, 0x1e, 0x2c, 0x68, 0x0c,
                                0x1a, 0x2b, 0x2d, 0x22, 0x27, 0x1e, 0x2d, 0x69};
u8 gLineEntry20TextBytes[20] = {3,    0x1a, 0x22, 0x2c, 0x2e, 0x24, 0x1e, 0x68, 0x0a,
                                0x1a, 0x20, 0x1e, 0x32, 0x1a, 0x26, 0x1a, 0x69};
u8 gLineEntry22TextBytes[20] = {7,    0x22, 0x2b, 0x28, 0x21, 0x22, 0x2d, 0x28, 0x68,
                                0x12, 0x21, 0x22, 0x27, 0x28, 0x1d, 0x1a, 0x69};
u8 gLineEntry19TextBytes[20] = {2, 7, 0, 0x11, 0, 2, 0x13, 4, 0x11, 0x68, 3, 4, 0x12, 8, 6, 0x0d, 0x69};
u8 gLineEntry37TextBytes[20] = {3, 4, 0x12, 8, 6, 0x0d, 0x68, 0, 0x12, 0x12, 8, 0x12, 0x13, 0, 0x0d, 2, 4, 0x69};
u8 gLineEntry76TextBytes[20] = {0x12, 0x0e, 0x14, 0x0d, 3,    0x68, 0x0f, 0x11, 0x0e,
                                6,    0x11, 0,    0x0c, 0x0c, 8,    0x0d, 6,    0x69};
u8 gLineEntry44TextBytes[20] = {0x0d, 0x28, 0x1b, 0x2e, 0x21, 0x22, 0x24, 0x28, 0x68,
                                0x12, 0x1a, 0x1d, 0x1a, 0x26, 0x28, 0x2d, 0x28, 0x69};
u8 gLineEntry48TextBytes[20] = {5, 8, 4, 0x0b, 3, 0x68, 0x0f, 0x11, 0x0e, 6, 0x11, 0, 0x0c, 0x0c, 8, 0x0d, 6, 0x69};
u8 gLineEntry50TextBytes[20] = {4, 0x0d, 4, 0x0c, 0x18, 0x68, 0x0f, 0x11, 0x0e,
                                6, 0x11, 0, 0x0c, 0x0c, 8,    0x0d, 6,    0x69};
u8 gLineEntry54TextBytes[20] = {4, 0x0d, 4, 0x0c, 0x18, 0x68, 0x0f, 0x11, 0x0e,
                                6, 0x11, 0, 0x0c, 0x0c, 8,    0x0d, 6,    0x69};
u8 gLineEntry55TextBytes[20] = {0x0a, 0x1e, 0x27, 0x22, 0x1c, 0x21, 0x22, 0x68, 0x0d,
                                0x22, 0x2c, 0x21, 0x22, 0x32, 0x1a, 0x26, 0x1a, 0x69};
u8 gLineEntry59TextBytes[20] = {0,    0x2d, 0x2c, 0x2e, 0x2c, 0x21, 0x22, 0x68, 0x0d,
                                0x22, 0x2c, 0x21, 0x22, 0x30, 0x1a, 0x24, 0x22, 0x69};
u8 gLineEntry41TextBytes[24] = {0x0f, 0x11, 0x0e, 6,    0x11, 0, 0x0c, 0x0c, 8,    0x0d, 6,
                                0x68, 3,    8,    0x11, 4,    2, 0x13, 0x0e, 0x11, 0x69};
u8 gLineEntry97TextBytes[24] = {0x0b, 0x0e, 2, 0,    0x0b, 8, 0x19, 0,    0x13, 8,    0x0e, 0x0d,
                                0x68, 0x0c, 0, 0x0d, 0,    6, 4,    0x0c, 4,    0x0d, 0x13, 0x69};
u8 gGlyphLeftShiftsByCode[104] = {3, 3, 3, 3, 3, 4, 3, 3, 5, 3, 4, 3, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
                                  4, 4, 4, 3, 4, 3, 4, 4, 6, 3, 4, 6, 3, 4, 4, 4, 3, 5, 4, 4, 4, 3, 3, 3, 4, 4,
                                  3, 3, 3, 3, 3, 3, 3, 3, 3, 5, 5, 5, 5, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
                                  3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 4, 4, 4, 4, 3, 4, 4, 4, 4, 6, 5, 2, 4, 3, 3, 6};
u8 gGlyphWidthsByCode[104] = {0x0b, 0x0b, 0x0b, 0x0a, 0x0a, 0x0a, 0x0b, 0x0b, 7,    0x0b, 0x0a, 0x0b, 0x0c, 0x0b, 0x0b,
                              0x0a, 0x0c, 0x0b, 0x0b, 0x0b, 0x0b, 0x0c, 0x0c, 0x0c, 0x0c, 0x0a, 9,    9,    9,    9,
                              9,    9,    9,    9,    5,    9,    9,    6,    0x0c, 9,    9,    9,    9,    8,    9,
                              9,    9,    0x0a, 0x0c, 0x0a, 9,    9,    0x0b, 0x0b, 0x0b, 0x0b, 0x0b, 0x0a, 0x0a, 0x0a,
                              0x0a, 7,    7,    7,    7,    0x0b, 0x0b, 0x0b, 0x0b, 0x0b, 0x0b, 0x0b, 0x0b, 0x0b, 0x0a,
                              9,    9,    9,    9,    9,    9,    9,    9,    9,    6,    6,    7,    7,    9,    9,
                              9,    9,    9,    9,    9,    9,    9,    5,    7,    0x0c, 8,    0x0a, 0x0c, 5};
u16 gScreenSubObjPalette[0x100] = {0x6e73, 0xe,    0x1f,   0x1ff,  0x3ff,  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                   0x6e73, 0x10b0, 0x109f, 0x125f, 0x13ff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                   0x6e73, 0x2533, 0x253f, 0x269f, 0x27ff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                   0x6e73, 0x35d5, 0x35bf, 0x36df, 0x37ff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                   0x6e73, 0x4a58, 0x4a5f, 0x4b3f, 0x4bff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                   0x6e73, 0x5ada, 0x5adf, 0x5b7f, 0x5bff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                   0x6e73, 0x6f7d, 0x6f7f, 0x6fbf, 0x6fff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                   0x6e73, 0x7fff, 0x7fff, 0x7fff, 0x7fff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                   0x6e73, 0x4441, 0x7dad, 0x7e94, 0x7f7b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                   0x6e73, 0x4cc5, 0x7e10, 0x7ed6, 0x7f9c, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                   0x6e73, 0x5549, 0x7e52, 0x7ef7, 0x7f9c, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                   0x6e73, 0x5dce, 0x7eb5, 0x7f39, 0x7fbd, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                   0x6e73, 0x6672, 0x7ef7, 0x7f7b, 0x7fde, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                   0x6e73, 0x6ef7, 0x7f5a, 0x7f9c, 0x7fde, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                   0x6e73, 0x777b, 0x7fbd, 0x7fde, 0x7fff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                   0x6e73, 0x7fff, 0x7fff, 0x7fff, 0x7fff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
LineEntry gLineEntries[115] = {{gLineEntry0TextBytes, 0, 88, 0, 0},
                               {gLineEntry1TextBytes, 1, 76, 0, 0},
                               {gLineEntry2TextBytes, 1, 100, 8, 0},
                               {gLineEntry3TextBytes, 2, 76, 0, 0},
                               {gLineEntry4TextBytes, 2, 100, 8, 0},
                               {gLineEntry5TextBytes, 3, 76, 0, 0},
                               {gLineEntry6TextBytes, 3, 100, 8, 0},
                               {gLineEntry7TextBytes, 4, 64, 0, 0},
                               {gLineEntry8TextBytes, 4, 88, 8, 0},
                               {gLineEntry9TextBytes, 4, 112, 8, 0},
                               {gLineEntry10TextBytes, 5, 64, 0, 1},
                               {gLineEntry11TextBytes, 5, 88, 8, 0},
                               {gLineEntry12TextBytes, 5, 112, 8, 0},
                               {gLineEntry13TextBytes, 6, 64, 0, 0},
                               {gLineEntry14TextBytes, 6, 88, 8, 0},
                               {gLineEntry15TextBytes, 6, 112, 8, 0},
                               {gLineEntry16TextBytes, 6, 136, 8, 0},
                               {gLineEntry17TextBytes, 7, 76, 0, 0},
                               {gLineEntry18TextBytes, 7, 100, 8, 0},
                               {gLineEntry19TextBytes, 8, 40, 0, 0},
                               {gLineEntry20TextBytes, 8, 64, 8, 0},
                               {gLineEntry21TextBytes, 8, 88, 8, 0},
                               {gLineEntry22TextBytes, 8, 112, 8, 0},
                               {gLineEntry23TextBytes, 8, 136, 8, 0},
                               {gLineEntry24TextBytes, 9, 64, 0, 0},
                               {gLineEntry25TextBytes, 9, 88, 8, 0},
                               {gLineEntry26TextBytes, 9, 112, 8, 0},
                               {gLineEntry27TextBytes, 10, 64, 0, 0},
                               {gLineEntry28TextBytes, 10, 88, 8, 0},
                               {gLineEntry29TextBytes, 10, 112, 8, 0},
                               {gLineEntry30TextBytes, 11, 64, 0, 0},
                               {gLineEntry31TextBytes, 11, 88, 8, 0},
                               {gLineEntry32TextBytes, 11, 112, 8, 0},
                               {gLineEntry33TextBytes, 12, 52, 0, 0},
                               {gLineEntry34TextBytes, 12, 76, 8, 0},
                               {gLineEntry35TextBytes, 12, 100, 8, 0},
                               {gLineEntry36TextBytes, 12, 124, 8, 0},
                               {gLineEntry37TextBytes, 13, 52, 0, 0},
                               {gLineEntry38TextBytes, 13, 76, 8, 0},
                               {gLineEntry39TextBytes, 13, 100, 8, 0},
                               {gLineEntry40TextBytes, 13, 124, 8, 0},
                               {gLineEntry41TextBytes, 14, 76, 0, 0},
                               {gLineEntry42TextBytes, 14, 100, 8, 0},
                               {gLineEntry43TextBytes, 15, 64, 0, 0},
                               {gLineEntry44TextBytes, 15, 88, 8, 0},
                               {gLineEntry45TextBytes, 15, 112, 8, 0},
                               {gLineEntry46TextBytes, 16, 76, 0, 0},
                               {gLineEntry47TextBytes, 16, 100, 8, 0},
                               {gLineEntry48TextBytes, 17, 76, 0, 0},
                               {gLineEntry49TextBytes, 17, 100, 8, 0},
                               {gLineEntry50TextBytes, 18, 52, 0, 1},
                               {gLineEntry51TextBytes, 18, 76, 8, 0},
                               {gLineEntry52TextBytes, 18, 100, 8, 0},
                               {gLineEntry53TextBytes, 18, 124, 8, 0},
                               {gLineEntry54TextBytes, 19, 52, 0, 0},
                               {gLineEntry55TextBytes, 19, 76, 8, 0},
                               {gLineEntry56TextBytes, 19, 100, 8, 0},
                               {gLineEntry57TextBytes, 20, 40, 0, 1},
                               {gLineEntry58TextBytes, 20, 64, 8, 0},
                               {gLineEntry59TextBytes, 20, 88, 8, 0},
                               {gLineEntry60TextBytes, 20, 112, 8, 0},
                               {gLineEntry61TextBytes, 20, 136, 8, 0},
                               {gLineEntry62TextBytes, 21, 40, 0, 0},
                               {gLineEntry63TextBytes, 21, 64, 8, 0},
                               {gLineEntry64TextBytes, 21, 88, 8, 0},
                               {gLineEntry65TextBytes, 21, 112, 8, 0},
                               {gLineEntry66TextBytes, 22, 40, 0, 0},
                               {gLineEntry67TextBytes, 22, 64, 8, 0},
                               {gLineEntry68TextBytes, 22, 88, 8, 0},
                               {gLineEntry69TextBytes, 22, 112, 8, 0},
                               {gLineEntry70TextBytes, 22, 136, 8, 0},
                               {gLineEntry71TextBytes, 23, 76, 0, 0},
                               {gLineEntry72TextBytes, 23, 100, 8, 0},
                               {gLineEntry73TextBytes, 24, 64, 0, 0},
                               {gLineEntry74TextBytes, 24, 88, 8, 0},
                               {gLineEntry75TextBytes, 24, 112, 8, 0},
                               {gLineEntry76TextBytes, 25, 76, 0, 0},
                               {gLineEntry77TextBytes, 25, 100, 8, 0},
                               {gLineEntry78TextBytes, 26, 76, 0, 0},
                               {gLineEntry79TextBytes, 26, 100, 8, 0},
                               {gLineEntry80TextBytes, 27, 76, 0, 0},
                               {gLineEntry81TextBytes, 27, 100, 8, 0},
                               {gLineEntry82TextBytes, 28, 40, 0, 0},
                               {gLineEntry83TextBytes, 28, 64, 8, 0},
                               {gLineEntry84TextBytes, 28, 88, 8, 0},
                               {gLineEntry85TextBytes, 28, 112, 8, 0},
                               {gLineEntry86TextBytes, 28, 136, 8, 0},
                               {gLineEntry87TextBytes, 29, 76, 0, 0},
                               {gLineEntry88TextBytes, 29, 100, 8, 0},
                               {gLineEntry89TextBytes, 30, 64, 0, 0},
                               {gLineEntry90TextBytes, 30, 88, 8, 0},
                               {gLineEntry91TextBytes, 30, 112, 8, 0},
                               {gLineEntry92TextBytes, 31, 44, 0, 0},
                               {gLineEntry93TextBytes, 31, 68, 8, 0},
                               {gLineEntry94TextBytes, 31, 92, 8, 0},
                               {gLineEntry95TextBytes, 31, 108, 8, 0},
                               {gLineEntry96TextBytes, 31, 132, 8, 0},
                               {gLineEntry97TextBytes, 32, 40, 0, 0},
                               {gLineEntry98TextBytes, 32, 64, 8, 0},
                               {gLineEntry99TextBytes, 32, 88, 8, 0},
                               {gLineEntry100TextBytes, 32, 112, 8, 0},
                               {gLineEntry101TextBytes, 32, 136, 8, 0},
                               {gLineEntry102TextBytes, 33, 56, 0, 0},
                               {gLineEntry103TextBytes, 33, 72, 0, 0},
                               {gLineEntry104TextBytes, 33, 96, 8, 0},
                               {gLineEntry105TextBytes, 33, 120, 8, 0},
                               {gLineEntry106TextBytes, 34, 52, 0, 0},
                               {gLineEntry107TextBytes, 34, 76, 8, 0},
                               {gLineEntry108TextBytes, 34, 100, 8, 0},
                               {gLineEntry109TextBytes, 34, 124, 8, 0},
                               {gLineEntry110TextBytes, 35, 76, 0, 0},
                               {gLineEntry111TextBytes, 35, 100, 8, 0},
                               {gLineEntry112TextBytes, 36, 76, 0, 0},
                               {gLineEntry113TextBytes, 36, 100, 8, 0},
                               {NULL, 0, 0, 0, 0}};
u8 gScreenSubObjGraphics[14336] = {
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,    0,    0,
    0x21, 0,    0,    0x10, 0x21, 0,    0,    0x10, 0x22, 0,    0,    0x11, 0x13, 0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0,    0x22, 0x11, 0,    0,    0x22, 0x12, 1,    0,    0x22,
    0x22, 1,    0,    0x11, 0x33, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0x10, 0x11, 0x11, 0,    0x10, 0x22, 0x22, 0,    0x10, 0x22, 0x22, 0,    0x10, 0x22, 0x11, 0,    0x10, 0x33,
    0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0,    0x22, 0x11,
    0,    0,    0x22, 0x12, 0,    0,    0x21, 0x12, 0,    0,    0x31, 0x11, 0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,    0,    0x10, 0x21, 0,    0,    0x11, 0x22,
    0,    0x10, 0x21, 0x12, 0,    0x10, 0x33, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0x11, 1,    0,    0,    0x22, 0x11, 0,    0,    0x22, 0x12, 1,    0,    0x21, 0x22, 1,    0,    0x11, 0x13,
    1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 0x11, 0,
    0x10, 0x22, 0x22, 0,    0x10, 0x22, 0x22, 0,    0x10, 0x22, 0x11, 0,    0x10, 0x33, 0x11, 0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    1,    0,    0,    0,    0x11, 0,    0,    0,    0x12, 1,    0,
    0,    0x22, 0x11, 0,    0,    0x31, 0x13, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0x10, 0x11, 0x11, 0,    0x10, 0x22, 0x22, 0,    0x10, 0x22, 0x22, 0,    0x10, 0x22, 0x11, 0,
    0x10, 0x33, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,
    0x22, 0x12, 0,    0,    0x22, 0x12, 0,    0,    0x11, 0x11, 0,    0,    0x11, 1,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,    0x21, 0x22, 0,    0,
    0x21, 0x22, 0,    0,    0x21, 0x12, 0,    0,    0x31, 0x13, 0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0x11, 0x11, 1,    0,    0x22, 0x22, 1,    0,    0x22, 0x22, 1,    0,    0x11, 0x11, 1,    0,
    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0x11, 0,    0,    0x10, 0x21, 0,    0,    0x11, 0x22, 0,    0x10, 0x21, 0x12, 0,    0x10, 0x33, 0x11, 0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0,    0x22, 0x11, 0,    0,    0x22,
    0x12, 1,    0,    0x21, 0x22, 1,    0,    0x11, 0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0x10, 0x11, 0x11, 0,    0x10, 0x22, 0x12, 0,    0x10, 0x22, 0x12, 0,    0x10, 0x22,
    0x12, 0,    0x10, 0x33, 0x13, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11,
    1,    0,    0x10, 0x22, 1,    0,    0x10, 0x22, 1,    0,    0x10, 0x22, 1,    0,    0x11, 0x33, 1,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 0,    0,    0x10, 0x22,
    0,    0,    0x10, 0x22, 0,    0,    0x10, 0x22, 0,    0,    0x10, 0x33, 0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0x11, 1,    0,    0,    0x22, 1,    0,    0,    0x22, 1,    0,    0,    0x22, 1,
    0,    0,    0x13, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 1,    0,    0x21, 0x22, 1,
    0,    0x21, 0x22, 1,    0,    0x11, 0x22, 1,    0,    0x10, 0x33, 1,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,    0x21, 0x12, 0,    0,    0x21, 0x12, 0,
    0,    0x21, 0x12, 0,    0,    0x31, 0x33, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0x10, 0x11, 0,    0,    0x11, 0x12, 1,    0,    0x21, 0x22, 1,    0,    0x22, 0x12, 1,    0,    0x33, 0x11, 0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 0,    0,
    0x10, 0x22, 0,    0,    0x10, 0x22, 0,    0,    0x11, 0x22, 0,    0,    0x31, 0x33, 0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    1,    0,    0,    0,    1,    0,    0,    0,    1,    0,    0,    0,
    1,    0,    0,    0,    1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0x10, 0x11, 1,    0,    0x10, 0x22, 1,    0,    0x10, 0x22, 1,    0,    0x10, 0x22, 0x11, 0,    0x10,
    0x33, 0x13, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,    0x21,
    0x12, 0,    0,    0x21, 0x12, 0,    0,    0x21, 0x12, 0,    0,    0x33, 0x13, 0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0x10, 0x21, 0x11, 0,    0x10, 0x22,
    0x12, 0,    0x10, 0x22, 0x22, 0,    0x10, 0x33, 0x33, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0x10, 0x11, 1,    0,    0x10, 0x22, 1,    0,    0x11, 0x22, 1,    0,    0x11, 0x22, 1,    0,    0x13,
    0x33, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11,
    0,    0,    0x10, 0x21, 0,    0,    0x11, 0x22, 0,    0x10, 0x21, 0x12, 0,    0x10, 0x33, 0x11, 0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0,    0x22, 0x11, 0,    0,    0x22, 0x12,
    1,    0,    0x21, 0x22, 1,    0,    0x11, 0x33, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0x10, 0x11, 0x11, 0,    0x10, 0x22, 0x22, 0,    0x10, 0x22, 0x22, 0,    0x10, 0x22, 0x11,
    0,    0x10, 0x33, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,    0,
    0,    0x12, 1,    0,    0,    0x22, 0x11, 0,    0,    0x21, 0x12, 0,    0,    0x31, 0x13, 0,    0,    0,    0,
    0x31, 0x13, 0,    0x10, 0x31, 0x13, 0,    0x10, 0x44, 0x44, 0,    0x10, 0x44, 0x14, 0,    0x10, 0x44, 0x14, 0,
    0x10, 0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x33, 1,    0,    0x11, 0x33, 1,    0,
    0x44, 0x44, 1,    0,    0x41, 0x44, 1,    0,    0x41, 0x44, 1,    0,    0x11, 0x11, 1,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0x10, 0x33, 0x33, 0,    0x10, 0x33, 0x11, 0,    0x10, 0x44, 0x11, 0,    0x10,
    0x44, 0x44, 0,    0x10, 0x44, 0x44, 0,    0x10, 0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x33,
    0x13, 1,    0,    0x31, 0x33, 1,    0,    0x41, 0x44, 1,    0,    0x44, 0x14, 1,    0,    0x44, 0x11, 0,    0,
    0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33, 0x11, 0,    0x10, 0x33,
    0x11, 0,    0x10, 0x44, 0x14, 0,    0x10, 0x41, 0x44, 0,    0,    0x11, 0x44, 0,    0,    0x10, 0x11, 0,    0,
    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,    0x11, 0x13, 1,    0,    0x41, 0x44, 1,    0,    0x44,
    0x14, 1,    0,    0x44, 0x11, 0,    0,    0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0x10, 0x33, 0x11, 0,    0x10, 0x33, 0x11, 0,    0x10, 0x44, 0x41, 0,    0x10, 0x44, 0x44, 0,    0x10, 0x44,
    0x44, 0,    0x10, 0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x33, 0x13,
    0,    0,    0x44, 0x11, 0,    0,    0x14, 1,    0,    0,    0x11, 0,    0,    0,    1,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33, 0x33, 0,    0x10, 0x33, 0x11, 0,    0x10, 0x44, 0x11,
    0,    0x10, 0x44, 0x44, 0,    0x10, 0x44, 0x44, 0,    0x10, 0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,
    0,    0x33, 1,    0,    0,    0x11, 1,    0,    0,    0x11, 0x11, 0,    0,    0x44, 0x14, 0,    0,    0x44, 0x14,
    0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x33, 0,
    0,    0x31, 0x13, 0,    0,    0x41, 0x14, 0,    0,    0x41, 0x14, 0,    0,    0x41, 0x14, 0,    0,    0x11, 0x11,
    0,    0,    0,    0,    0,    0,    0,    0,    0x33, 0x13, 0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0x10, 0x33, 0x11, 0,    0x10, 0x33, 0x11, 0,    0x10, 0x44, 0x14, 0,    0x10, 0x41, 0x44, 0,
    0,    0x11, 0x44, 0,    0,    0x10, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x33, 0x33, 1,    0,
    0x11, 0x33, 1,    0,    0x41, 0x44, 1,    0,    0x44, 0x14, 1,    0,    0x44, 0x11, 0,    0,    0x11, 1,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33, 0x33, 0,    0x10, 0x33, 0x33, 0,    0x10,
    0x44, 0x11, 0,    0x10, 0x44, 1,    0,    0x10, 0x44, 1,    0,    0x10, 0x11, 1,    0,    0,    0,    0,    0,
    0,    0,    0,    0x33, 0x33, 1,    0,    0x33, 0x33, 1,    0,    0x11, 0x44, 1,    0,    0x10, 0x44, 1,    0,
    0x10, 0x44, 1,    0,    0x10, 0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10,
    0x33, 0,    0,    0x10, 0x33, 0,    0,    0x10, 0x44, 0,    0,    0x10, 0x44, 0,    0,    0x10, 0x44, 0,    0,
    0x10, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x13, 0,    0,    0,    0x13, 0,    0,    0,    0x11,
    0,    0,    0,    1,    0,    0,    0,    1,    0,    0,    0,    1,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0x10, 0x31, 0x11, 0,    0x10, 0x44, 0x14, 0,    0x10, 0x41,
    0x44, 0,    0,    0x11, 0x44, 0,    0,    0x10, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33,
    1,    0,    0x11, 0x33, 1,    0,    0x41, 0x44, 1,    0,    0x44, 0x14, 1,    0,    0x44, 0x11, 0,    0,    0x11,
    1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x33, 0,    0,    0x31, 0x33,
    0,    0,    0x41, 0x14, 0,    0,    0x41, 0x14, 0,    0,    0x41, 0x14, 0,    0,    0x11, 0x11, 0,    0,    0,
    0,    0,    0,    0,    0,    0x13, 1,    0,    0,    0x33, 0x11, 0,    0,    0x44, 0x14, 1,    0,    0x41, 0x44,
    1,    0,    0x11, 0x14, 1,    0,    0x10, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0x31, 0x13, 0,    0x10, 0x31, 0x13, 0,    0x10, 0x44, 0x14, 0,    0x10, 0x44, 0x44, 0,    0x10, 0x44, 0x44,
    0,    0x10, 0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    1,    0,    0,    0,    0,    0,    0,
    0,    0x11, 0x11, 1,    0,    0x44, 0x44, 1,    0,    0x44, 0x44, 1,    0,    0x11, 0x11, 1,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33, 0x33, 0,    0x11, 0x33, 0x33, 0,    0x41, 0x14, 0x44, 0,
    0x41, 0x14, 0x41, 0,    0x41, 0x14, 0x11, 0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,
    0x33, 0x13, 0,    0,    0x33, 0x13, 1,    0,    0x14, 0x44, 1,    0,    0x11, 0x44, 1,    0,    0x11, 0x44, 1,
    0,    0x10, 0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33, 0x31, 0,    0x10,
    0x33, 0x11, 0,    0x10, 0x44, 0x11, 0,    0x10, 0x44, 1,    0,    0x10, 0x44, 1,    0,    0x10, 0x11, 1,    0,
    0,    0,    0,    0,    0,    0,    0,    0x33, 0x33, 1,    0,    0x33, 0x33, 1,    0,    0x41, 0x44, 1,    0,
    0x11, 0x44, 1,    0,    0x10, 0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0x10, 0x33, 0x11, 0,    0x10, 0x33, 0x11, 0,    0x10, 0x44, 0x14, 0,    0x10, 0x41, 0x44, 0,    0,
    0x11, 0x44, 0,    0,    0x10, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x33, 1,    0,    0x11,
    0x33, 1,    0,    0x41, 0x44, 1,    0,    0x44, 0x14, 1,    0,    0x44, 0x11, 0,    0,    0x11, 1,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33, 0x11, 0,    0x10, 0x33, 0x33, 0,    0x10, 0x44,
    0x11, 0,    0x10, 0x44, 1,    0,    0x10, 0x44, 1,    0,    0x10, 0x11, 1,    0,    0,    0,    0,    0,    0,
    0,    0,    0x31, 0x13, 0,    0,    0x33, 0x11, 0,    0,    0x11, 1,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 0,    0,    0x11, 0x22, 0,    0x10, 0x21,
    0x22, 0,    0x10, 0x22, 0x12, 0,    0x10, 0x33, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0x11, 1,    0,    0,    0x22, 0x11, 0,    0,    0x22, 0x12, 1,    0,    0x21, 0x22, 1,    0,    0x11,
    0x33, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 0x11,
    0,    0x10, 0x22, 0x22, 0,    0x10, 0x22, 0x22, 0,    0x10, 0x22, 0x11, 0,    0x10, 0x33, 0x11, 0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0,    0x22, 0x11, 0,    0,    0x22, 0x12,
    1,    0,    0x11, 0x22, 1,    0,    0x11, 0x33, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0x10, 0x11, 0,    0,    0x11, 0x22, 0,    0x10, 0x21, 0x22, 0,    0x10, 0x22, 0x12,
    0,    0x10, 0x31, 0x33, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,
    0,    0x22, 0x12, 1,    0,    0x22, 0x22, 1,    0,    0x11, 0x12, 1,    0,    0x11, 0x11, 0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 0x11, 0,    0x10, 0x22, 0x22, 0,
    0x10, 0x22, 0x22, 0,    0x10, 0x11, 0x21, 0,    0,    0,    0x31, 0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0x11, 0x11, 1,    0,    0x22, 0x22, 1,    0,    0x22, 0x22, 1,    0,    0x12, 0x11, 1,
    0,    0x13, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10,
    0x11, 1,    0,    0x10, 0x22, 1,    0,    0x10, 0x22, 1,    0,    0x10, 0x22, 1,    0,    0x10, 0x33, 1,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 1,    0,
    0x10, 0x22, 1,    0,    0x10, 0x22, 1,    0,    0x10, 0x33, 1,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0x10, 0x21, 1,    0,    0x10, 0x22, 0x11, 0,    0x10,
    0x22, 0x12, 0,    0x10, 0x31, 0x13, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0x11, 1,    0,    0,    0x21, 0x11, 0,    0x10, 0x21, 0x12, 0,    0x10, 0x22, 0x12, 0,    0x11, 0x33, 0x11, 0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 1,    0,    0x10, 0x22,
    1,    0,    0x10, 0x22, 1,    0,    0x10, 0x22, 0x11, 0,    0x10, 0x33, 0x11, 0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,    0x21, 0x12, 0,    0,    0x21, 0x12, 0,    0x11,
    0x21, 0x12, 0,    0x13, 0x31, 0x13, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0x11, 1,    0,    0x10, 0x21, 0x11, 0,    0x10, 0x22, 0x12, 0,    0x10, 0x21, 0x22, 0,    0,    0x11,
    0x33, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0x10, 0x21,
    0x11, 0,    0x11, 0x22, 0x12, 0,    0x21, 0x22, 0x11, 0,    0x33, 0x13, 1,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0x10, 0x21, 0x11, 0,    0x10, 0x22, 0x12,
    0,    0x10, 0x21, 0x22, 0,    0,    0x11, 0x33, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0x11, 1,    0,    0x10, 0x21, 0x11, 0,    0x11, 0x22, 0x12, 0,    0x21, 0x22, 0x11, 0,    0x33, 0x13,
    1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 0x11, 0,
    0x10, 0x22, 0x22, 0,    0x10, 0x22, 0x22, 0,    0x10, 0x11, 0x11, 0,    0,    0x10, 0x31, 0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0,    0x22, 0x11, 0,    0,    0x22, 0x12, 0,
    0,    0x22, 0x12, 0,    0,    0x33, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,
    0,    0x31, 0x33, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0,    0x33, 0x11, 0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,    0x21, 0x12, 0,    0,
    0x21, 0x12, 0,    0,    0x21, 0x12, 0,    0,    0x31, 0x33, 0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0,
    0x33, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 0,    0,    0x11, 0x33, 0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0x11, 1,    0,    0,    0x33, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0x10, 0,    0,    0,    0x10, 0,    0,    0,    0x10, 0,    0,    0x11,
    0x11, 0,    0x10, 0x31, 0x33, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 1,
    0,    0,    0x22, 1,    0,    0,    0x22, 1,    0,    0,    0x22, 1,    0,    0,    0x33, 1,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0x10, 0x11, 0,    0,    0x11, 0x33, 0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 1,
    0,    0,    0x33, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0x11, 0,    0,    0x10, 0x21, 0,    0,    0x10, 0x22, 0,    0,    0x10, 0x22, 0,    0x10, 0x11, 0x33,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0,    0x22, 1,    0,
    0,    0x11, 1,    0,    0,    1,    0,    0,    0,    0x11, 1,    0,    0,    0,    0x10, 0x33, 0x11, 0,    0x10,
    0x33, 0x11, 0,    0x10, 0x44, 0x14, 0,    0x10, 0x41, 0x44, 0,    0,    0x11, 0x44, 0,    0,    0x10, 0x11, 0,
    0,    0,    0,    0,    0,    0,    0,    0x11, 0x33, 1,    0,    0x33, 0x33, 1,    0,    0x41, 0x44, 0x11, 0,
    0x44, 0x44, 0x14, 0,    0x44, 0x41, 0x11, 0,    0x11, 0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0x10, 0x33, 0x11, 0,    0x10, 0x33, 0x33, 0,    0x10, 0x44, 0x11, 0,    0x10, 0x44, 0x11, 0,    0x10,
    0x44, 1,    0,    0x10, 0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x13, 1,    0,    0x33,
    0x11, 0,    0,    0x44, 0x14, 1,    0,    0x41, 0x44, 1,    0,    0x11, 0x14, 1,    0,    0x10, 0x11, 0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x31, 0,    0x10, 0x31, 0x11, 0,    0x10, 0x44,
    0x14, 0,    0x10, 0x41, 0x44, 0,    0,    0x11, 0x44, 0,    0,    0x10, 0x11, 0,    0,    0,    0,    0,    0,
    0,    0,    0x33, 0x13, 1,    0,    0x31, 0x33, 1,    0,    0x11, 0x44, 1,    0,    0x44, 0x44, 1,    0,    0x44,
    0x14, 1,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x31,
    0,    0,    0x10, 0x31, 0,    0,    0x10, 0x44, 0,    0,    0x10, 0x44, 0,    0,    0x10, 0x44, 0,    0,    0x10,
    0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x13, 0,    0,    0,    0x13, 0,    0,    0,    0x14, 0,
    0,    0,    0x14, 0,    0,    0,    0x14, 0,    0,    0,    0x11, 0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0x10, 0x33, 1,    0,    0x10, 0x33, 0x11, 0,    0x10, 0x44, 0x14, 0,    0x10, 0x41, 0x44,
    0,    0,    0x11, 0x44, 0,    0,    0x10, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33, 1,
    0,    0x11, 0x33, 1,    0,    0x41, 0x44, 1,    0,    0x44, 0x14, 1,    0,    0x44, 0x11, 0,    0,    0x11, 1,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x33, 0,    0,    0x11, 0x33, 0,
    0,    0x10, 0x44, 0,    0,    0x10, 0x41, 0,    0,    0,    0x41, 0,    0,    0,    0x11, 0,    0,    0,    0,
    0,    0,    0,    0,    0x31, 0x33, 1,    0,    0x31, 0x13, 1,    0,    0x44, 0x14, 0,    0,    0x44, 0x11, 0,
    0,    0x44, 1,    0,    0,    0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10,
    0x33, 0x31, 0,    0x10, 0x33, 0x33, 0,    0x10, 0x41, 0x44, 0,    0,    0x41, 0x14, 0,    0,    0x41, 0x11, 0,
    0,    0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0x33, 0x31, 0x13, 0,    0x33, 0x33, 0x13, 0,
    0x41, 0x44, 0x11, 0,    0x11, 0x44, 1,    0,    0x10, 0x41, 1,    0,    0,    0x11, 1,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0x10, 0x31, 0,    0,    0x11, 0x33, 0,    0x10, 0x41, 0x44, 0,    0x10,
    0x44, 0x14, 0,    0x10, 0x41, 0x11, 0,    0,    0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0x33,
    0x11, 0,    0,    0x33, 0x13, 1,    0,    0x41, 0x44, 0x11, 0,    0x11, 0x44, 0x14, 0,    0x10, 0x41, 0x11, 0,
    0,    0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x31, 0,    0,    0,
    0x31, 0,    0,    0,    0x41, 0,    0,    0,    0x41, 0,    0,    0,    0x41, 0,    0,    0,    0x11, 0,    0,
    0,    0,    0,    0,    0,    0,    0x33, 0x11, 0,    0,    0x33, 1,    0,    0,    0x44, 1,    0,    0,    0x44,
    1,    0,    0,    0x44, 1,    0,    0,    0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0x11, 0x33, 0,    0x10, 0x31, 0x33, 0,    0x10, 0x44, 0x14, 0,    0x10, 0x44, 0x44, 0,    0x10, 0x44,
    0x44, 0,    0x10, 0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x13, 1,    0,    0,    0x11, 0,
    0,    0,    0x11, 0x11, 0,    0,    0x44, 0x14, 0,    0,    0x44, 0x14, 0,    0,    0x11, 0x11, 0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,    0x11, 0x33, 0,    0,    0x41, 0x14,
    0,    0,    0x41, 0x14, 0,    0,    0x11, 0x44, 0,    0,    0x10, 0x11, 0,    0,    0,    0,    0,    0,    0,
    0,    0x31, 0x13, 0,    0,    0x33, 0x13, 0,    0,    0x41, 0x14, 0,    0,    0x41, 0x14, 0,    0,    0x44, 0x14,
    0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x13, 0,
    0,    0x31, 0x13, 0,    0,    0x41, 0x14, 0,    0,    0x41, 0x44, 0,    0,    0x41, 0x44, 0,    0,    0x11, 0x11,
    0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13, 0,    0,    0x41, 0x14, 0,
    0,    0x44, 0x14, 0,    0,    0x44, 0x11, 0,    0,    0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13, 0,    0,    0x41, 0x14, 0,    0,    0x41, 0x44, 0,
    0,    0x11, 0x44, 0,    0,    0x10, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x13, 0,    0,
    0x11, 0x11, 0,    0,    0x41, 0x14, 0,    0,    0x44, 0x14, 0,    0,    0x44, 0x11, 0,    0,    0x11, 1,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33, 0x11, 0,    0x10, 0x33, 0x11, 0,    0x10,
    0x44, 0x11, 0,    0x10, 0x44, 0x44, 0,    0x10, 0x41, 0x44, 0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,
    0,    0,    0,    0x33, 1,    0,    0,    0x33, 1,    0,    0,    0x44, 1,    0,    0,    0x44, 1,    0,    0,
    0x44, 1,    0,    0,    0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x31,
    0x13, 0,    0,    0x31, 0x13, 0,    0,    0x41, 0x44, 0,    0,    0x41, 0x14, 0,    0,    0x11, 0x44, 0,    0,
    0x10, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13, 0,    0,    0x44,
    0x14, 0,    0,    0x11, 0x11, 0,    0,    0x44, 0x14, 0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0x10, 0x33, 0x33, 0,    0x10, 0x11, 0x33, 0,    0,    0x10, 0x44, 0,    0,    0x10,
    0x44, 0,    0,    0x10, 0x44, 0,    0,    0x10, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x33, 1,
    0,    0,    0x11, 1,    0,    0,    1,    0,    0,    0,    1,    0,    0,    0,    1,    0,    0,    0,    1,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10,
    0x11, 0,    0,    0x11, 0x33, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,    0x33, 0x13, 0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,    0x21, 0x12,
    0,    0,    0x21, 0x12, 0,    0,    0x21, 0x12, 0,    0,    0x31, 0x33, 0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 1,
    0,    0,    0x33, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0x11, 0,    0,    0,    0x21, 0,    0,    0,    0x21, 0,    0,    0,    0x11, 0,    0,    0,    0x31,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,    0,    0,    0x12, 0,    0,
    0,    0x12, 0,    0,    0,    0x11, 0,    0,    0,    0x13, 0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,    0,    0,    0x21, 0,    0,    0,    0x21, 0,
    0,    0,    0x11, 0,    0,    0,    0x31, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0x11, 1,    0,    0,    0x22, 1,    0,    0,    0x22, 1,    0,    0,    0x11, 1,    0,    0,    0x33, 1,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,
    0x21, 0x12, 0,    0,    0x21, 0x12, 0,    0,    0x21, 0x12, 0,    0,    0x31, 0x13, 0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0x11, 0x11, 0,    0,    0x31, 0x13, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0x11, 0,    0,    0,    0x21, 0,    0,    0,    0x21, 0,    0,    0,    0x21, 0,    0,
    0,    0x31, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,    0,    0,    0x12,
    0,    0,    0,    0x12, 0,    0,    0,    0x12, 0,    0,    0,    0x13, 0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0x10, 0x11, 0x11, 0,    0x10, 0x33, 0x33, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 1,    0,    0x33,
    0x33, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,    0x31, 0x33, 0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0x11, 1,    0,    0,    0x33, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11,
    0,    0,    0x11, 0x33, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0,    0x33, 0x11, 0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,    0x31, 0x33, 0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 1,    0,
    0,    0x33, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0x10, 0x31, 0x33, 0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0x11, 1,    0,    0,    0x33, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0x10, 0x11, 0,    0,    0x10, 0x33, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,    0x31, 0x13, 0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 0,    0,    0x11, 0x33, 0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11,
    0x11, 0,    0,    0x33, 0x13, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0x11, 0,    0,    0,    0x21, 0,    0,    0x11, 0x21, 0,    0,    0x31,
    0x33, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,
    0,    0,    0x12, 0,    0,    0,    0x12, 0x11, 0,    0,    0x33, 0x13, 0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0x11, 0x11, 0,    0,    0x31, 0x13, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,    0x31, 0x13,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0x10, 0x31, 1,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0x11, 1,    0,    0,    0x31, 0x11, 0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13, 0,    0,
    0x11, 0x44, 0,    0,    0x11, 0x11, 0,    0,    0x41, 0x14, 0,    0,    0x11, 0x44, 0,    0,    0x10, 0x11, 0,
    0,    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13, 0,    0,    0x44, 0x14, 0,    0,    0x41, 0x14, 0,    0,
    0x41, 0x14, 0,    0,    0x44, 0x11, 0,    0,    0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0x31,
    0x33, 0,    0,    0x31, 0x13, 0,    0,    0x41, 0x14, 0,    0,    0x41, 0x14, 0,    0,    0x41, 0x14, 0,    0,
    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x33, 0x13, 0,    0,    0x31, 0x13, 0,    0,    0x41,
    0x14, 0,    0,    0x41, 0x14, 0,    0,    0x41, 0x14, 0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0x31, 0,    0,    0,    0x31, 0,    0,    0,    0x41, 0,    0,    0,
    0x41, 0,    0,    0,    0x41, 0,    0,    0,    0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x13, 0,
    0,    0,    0x13, 0,    0,    0,    0x14, 0,    0,    0,    0x14, 0,    0,    0,    0x14, 0,    0,    0,    0x11,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,    0,    0,    0x10,
    0,    0,    0,    0x10, 0,    0x10, 0x11, 0x11, 0,    0x10, 0x44, 0x11, 0,    0x10, 0x41, 0x44, 0,    0,    0x11,
    0x11, 0,    0,    0,    0,    0x33, 1,    0,    0,    0x33, 1,    0,    0,    0x44, 1,    0,    0,    0x44, 1,
    0,    0,    0x44, 1,    0,    0,    0x14, 1,    0,    0,    0x11, 0,    0,    0,    0,    0,    0,    0,    0,
    0,    0x31, 0x13, 0,    0,    0x31, 0x33, 0,    0,    0x41, 0x44, 0,    0,    0x41, 0x14, 0,    0,    0x41, 0x14,
    0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x33, 0x11, 0,    0,    0x13, 1,    0,
    0,    0x44, 0x11, 0,    0,    0x44, 0x14, 0,    0,    0x41, 0x14, 0,    0,    0x11, 0x11, 0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0,    0,    0,    0x31, 0,    0,    0,    0x41, 0,
    0,    0,    0x41, 0,    0,    0,    0x41, 0,    0,    0,    0x11, 0,    0,    0,    0,    0,    0,    0,    0,
    0x13, 0,    0,    0,    0x13, 0,    0,    0,    0x14, 0,    0,    0,    0x14, 1,    0,    0,    0x44, 1,    0,
    0,    0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33, 0x33, 0,    0x10,
    0x33, 0x11, 0,    0x10, 0x44, 0x11, 0,    0x10, 0x44, 0x11, 0,    0x10, 0x44, 0x11, 0,    0x10, 0x11, 0x11, 0,
    0,    0,    0,    0,    0,    0,    0,    0x33, 0x33, 0x13, 0,    0x13, 0x31, 0x13, 0,    0x14, 0x41, 0x14, 0,
    0x14, 0x41, 0x14, 0,    0x14, 0x41, 0x14, 0,    0x11, 0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0x31, 0x33, 0,    0,    0x31, 0x13, 0,    0,    0x41, 0x14, 0,    0,    0x41, 0x14, 0,    0,
    0x41, 0x14, 0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x33, 0x13, 0,    0,    0x31,
    0x13, 0,    0,    0x41, 0x14, 0,    0,    0x41, 0x14, 0,    0,    0x41, 0x14, 0,    0,    0x11, 0x11, 0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13, 0,    0,    0x41,
    0x14, 0,    0,    0x41, 0x44, 0,    0,    0x11, 0x44, 0,    0,    0x10, 0x11, 0,    0,    0,    0,    0,    0,
    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13, 0,    0,    0x41, 0x14, 0,    0,    0x44, 0x14, 0,    0,    0x44,
    0x11, 0,    0,    0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x13,
    0,    0,    0x31, 0x13, 0,    0,    0x41, 0x14, 0,    0,    0x41, 0x44, 0,    0,    0x41, 0x14, 0,    0,    0x41,
    0x14, 0,    0,    0x11, 0x11, 0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13, 0,    0,    0x41, 0x14,
    0,    0,    0x44, 0x11, 0,    0,    0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0x10, 0x33, 0x11, 0,    0x10, 0x33, 0x11, 0,    0x10, 0x44, 0x11, 0,    0x10, 0x41, 0x44,
    0,    0,    0x11, 0x11, 0,    0,    0,    0x10, 0,    0,    0,    0x10, 0,    0,    0,    0,    0x33, 1,    0,
    0,    0x33, 1,    0,    0,    0x44, 1,    0,    0,    0x44, 1,    0,    0,    0x44, 1,    0,    0,    0x44, 1,
    0,    0,    0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33, 0,    0,    0x10, 0x33, 0,
    0,    0x10, 0x44, 0,    0,    0x10, 0x44, 0,    0,    0x10, 0x44, 0,    0,    0x10, 0x11, 0,    0,    0,    0,
    0,    0,    0,    0,    0x33, 0x11, 0,    0,    0x13, 1,    0,    0,    0x11, 0,    0,    0,    1,    0,    0,
    0,    1,    0,    0,    0,    1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0x31, 0x13, 0,    0,    0x11, 0x33, 0,    0,    0x11, 0x11, 0,    0,    0x41, 0x14, 0,    0,    0x11, 0x44, 0,
    0,    0x10, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,    0x33, 0x11, 0,    0,
    0x41, 0x14, 0,    0,    0x41, 0x14, 0,    0,    0x44, 0x11, 0,    0,    0x11, 1,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0x11, 0x31, 0,    0,    0,    0x31, 0,    0,    0,    0x41, 0,    0,
    0,    0x41, 0,    0,    0,    0x41, 0,    0,    0,    0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x13,
    0x11, 0,    0,    0x13, 0,    0,    0,    0x14, 0,    0,    0,    0x14, 0,    0,    0,    0x14, 0,    0,    0,
    0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x31,
    0x13, 0,    0,    0x41, 0x14, 0,    0,    0x41, 0x44, 0,    0,    0x11, 0x44, 0,    0,    0x10, 0x11, 0,    0,
    0,    0,    0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13, 0,    0,    0x41, 0x14, 0,    0,    0x44,
    0x14, 0,    0,    0x41, 0x14, 0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0x10, 0x33, 0x11, 0,    0x10, 0x33, 0x13, 0,    0x10, 0x41, 0x44, 0,    0,    0x11, 0x44, 0,    0,    0x10,
    0x41, 0,    0,    0,    0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x33, 0x13,
    0,    0,    0x44, 0x11, 0,    0,    0x14, 1,    0,    0,    0x11, 0,    0,    0,    1,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 1,    0,    0x10, 0x33,
    0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0x11, 0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0x10, 0x11, 1,    0,    0x10, 0x33, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,    0x31, 0x13,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,    0x31, 0x13, 0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0x11, 0x11, 0,    0,    0x31, 0x13, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,
    0,    0x31, 0x33, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,    0x33, 0x13, 0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,    0,    0,    0x21, 0,    0,    0,    0x11, 0,    0,
    0,    0x11, 0,    0,    0x10, 0x21, 0,    0,    0x10, 0x33, 0,    0,    0,    0,    0,    0,    0,    0,    0x11,
    0,    0,    0,    0x12, 1,    0,    0,    0x22, 1,    0,    0,    0x11, 1,    0,    0,    0x22, 0x11, 0,    0,
    0x33, 0x13, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0,    0,    0,
    0x11, 0,    0,    0,    0x21, 0,    0,    0,    0x11, 0,    0,    0x10, 0x21, 0,    0,    0x10, 0x33, 0,    0,
    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0,    0x22, 1,    0,    0,    0x12, 1,    0,    0,    0x11,
    1,    0,    0,    0x22, 0x11, 0,    0,    0x33, 0x13, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0x10, 0,    0,    0,    0x11, 0,    0,    0,    0x21, 0,    0,    0,    0x11, 0,    0,    0x10,
    0x21, 0,    0,    0x10, 0x33, 0,    0,    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0,    0x22, 0x11,
    0,    0,    0x21, 0x12, 0,    0,    0x11, 0x11, 0,    0,    0x22, 0x11, 0,    0,    0x33, 0x13, 1,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 0,    0,    0x10, 0x12,
    0,    0,    0x10, 0x11, 0,    0,    0x10, 0x21, 0,    0,    0x10, 0x33, 0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0x11, 1,    0,    0,    0x21, 1,    0,    0,    0x11, 1,    0,    0,    0x22, 0x11,
    0,    0,    0x33, 0x13, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0x10, 0x11, 0,    0,    0x11, 0x22, 0,    0x10, 0x21, 0x12, 0,    0x10, 0x22, 0x11, 0,    0x10, 0x33, 0x11,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,    0x22, 0x12, 1,
    0,    0x21, 0x22, 1,    0,    0x11, 0x12, 1,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0x10, 0x11, 0,    0,    0x10, 0x22, 0,    0,    0x10, 0x21, 0,    0x10, 0x11, 0x11, 0,
    0x10, 0x22, 0x22, 0,    0x10, 0x33, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    1,    0,    0,    0,
    0x11, 0,    0,    0,    0x12, 0,    0,    0,    0x11, 0x11, 0,    0,    0x22, 0x12, 0,    0,    0x11, 0x11, 0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,    0,    0x10, 0x21, 0,    0,
    0x10, 0x22, 0,    0x10, 0x11, 0x11, 0,    0x10, 0x22, 0x22, 0,    0x10, 0x33, 0x11, 0,    0,    0,    0,    0,
    0,    0,    0,    0x11, 0,    0,    0,    0x12, 0,    0,    0,    0x11, 0,    0,    0,    0x11, 0x11, 0,    0,
    0x22, 0x12, 0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0x11, 0,    0,    0x10, 0x21, 0,    0,    0x10, 0x12, 0,    0x10, 0x11, 0x11, 0,    0x10, 0x22, 0x22, 0,    0x10,
    0x33, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,    0,    0,    0x12, 1,    0,    0,    0x22,
    1,    0,    0,    0x11, 0x11, 0,    0,    0x22, 0x12, 0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 0,    0,    0x10, 0x12, 0,    0x10, 0x11,
    0x11, 0,    0x10, 0x22, 0x22, 0,    0x10, 0x33, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0x11, 0,    0,    0,    0x12, 0,    0,    0,    0x11, 0x11, 0,    0,    0x22, 0x12, 0,    0,    0x11,
    0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 0,    0,    0x10, 0x22,
    0,    0,    0x10, 0x21, 0,    0,    0x10, 0x11, 0,    0,    0x10, 0x22, 0,    0,    0x10, 0x33, 0,    0,    0,
    0,    0,    0,    0,    0,    1,    0,    0,    0,    0x11, 0,    0,    0,    0x12, 0,    0,    0,    0x11, 1,
    0,    0,    0x22, 1,    0,    0,    0x13, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0x10, 0,    0,    0,    0x11, 0,    0,    0,    0x21, 0,    0,    0x10, 0x11, 0,    0,    0x10, 0x22,
    0,    0,    0x10, 0x33, 0,    0,    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0,    0x22, 1,    0,
    0,    0x12, 1,    0,    0,    0x11, 1,    0,    0,    0x22, 1,    0,    0,    0x13, 1,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,    0,    0x10, 0x21, 0,    0,    0x10, 0x12, 0,
    0,    0x10, 0x11, 0,    0,    0x10, 0x22, 0,    0,    0x10, 0x33, 0,    0,    0,    0,    0,    0,    0,    0,
    0x11, 0,    0,    0,    0x12, 1,    0,    0,    0x22, 1,    0,    0,    0x11, 1,    0,    0,    0x22, 1,    0,
    0,    0x13, 1,    0,    0,    0,    0x10, 0x33, 0x11, 0,    0x10, 0x33, 0x11, 0,    0x10, 0x44, 0x11, 0,    0x10,
    0x44, 0x44, 0,    0x10, 0x41, 0x44, 0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x13,
    0x31, 0x13, 0,    0x13, 0x31, 0x13, 0,    0x14, 0x41, 0x14, 0,    0x44, 0x44, 0x14, 0,    0x41, 0x44, 0x11, 0,
    0x11, 0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x31, 0x13, 0,    0,    0x11,
    0x33, 0,    0,    0x11, 0x44, 0,    0x10, 0x41, 0x14, 0,    0x10, 0x44, 0x11, 0,    0x10, 0x11, 1,    0,    0,
    0,    0,    0,    0,    0,    0,    0x33, 0x11, 0,    0,    0x13, 1,    0,    0,    0x14, 1,    0,    0,    0x44,
    0x11, 0,    0,    0x41, 0x14, 0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13, 0,    0,    0x11, 0x44, 0,    0,    0x11, 0x11, 0,    0,    0x41,
    0x14, 0,    0,    0x11, 0x44, 0,    0,    0x10, 0x11, 0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13,
    0,    0,    0x44, 0x14, 0,    0,    0x41, 0x14, 0,    0,    0x41, 0x14, 0,    0,    0x44, 0x11, 0,    0,    0x11,
    1,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,    0x10, 0x31, 0,    0,    0x11, 0x44,
    0,    0,    0x41, 0x44, 0,    0,    0x41, 0x44, 0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,
    0,    0x33, 0x11, 0,    0,    0x13, 1,    0,    0,    0x11, 0x11, 0,    0,    0x44, 0x14, 0,    0,    0x44, 0x14,
    0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x13, 0,
    0,    0x31, 0x13, 0,    0x10, 0x41, 0x44, 0,    0x10, 0x44, 0x14, 0,    0x10, 0x44, 0x14, 0,    0x10, 0x11, 0x11,
    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x33, 1,    0,    0x11, 0x33, 1,    0,    0x44, 0x44, 1,
    0,    0x41, 0x44, 1,    0,    0x41, 0x44, 1,    0,    0x11, 0x11, 1,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0x11, 0x13, 0,    0,    0x31, 0x13, 0,    0x10, 0x41, 0x44, 0,    0x10, 0x44, 0x14, 0,
    0x10, 0x44, 0x14, 0,    0x10, 0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x33, 1,    0,
    0x11, 0x33, 1,    0,    0x44, 0x44, 1,    0,    0x41, 0x44, 1,    0,    0x41, 0x44, 1,    0,    0x11, 0x11, 1,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x13, 0,    0,    0x31, 0x13, 0,    0x10,
    0x41, 0x44, 0,    0x10, 0x44, 0x14, 0,    0x10, 0x44, 0x14, 0,    0x10, 0x11, 0x11, 0,    0,    0,    0,    0,
    0,    0,    0,    0x11, 0x33, 1,    0,    0x11, 0x33, 1,    0,    0x44, 0x44, 1,    0,    0x41, 0x44, 1,    0,
    0x41, 0x44, 1,    0,    0x11, 0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11,
    0x13, 0,    0,    0x31, 0x13, 0,    0x10, 0x41, 0x44, 0,    0x10, 0x44, 0x14, 0,    0x10, 0x44, 0x14, 0,    0x10,
    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x33, 1,    0,    0x11, 0x33, 1,    0,    0x44,
    0x44, 1,    0,    0x41, 0x44, 1,    0,    0x41, 0x44, 1,    0,    0x11, 0x11, 1,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0x10, 0x33, 0x11, 0,    0x10, 0x33, 0x11, 0,    0x10, 0x41, 0x14, 0,    0,    0x11,
    0x44, 0,    0,    0x10, 0x11, 0,    0,    0x10, 0x44, 0,    0,    0x10, 0x11, 0,    0,    0,    0,    0x11, 0x11,
    0,    0,    0x11, 0x13, 1,    0,    0x41, 0x44, 1,    0,    0x44, 0x14, 1,    0,    0x14, 0x11, 0,    0,    0x11,
    0,    0,    0,    1,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33, 0x33, 0,    0x10, 0x33, 0x11,
    0,    0x10, 0x44, 0x11, 0,    0x10, 0x44, 0x44, 0,    0x10, 0x44, 0x44, 0,    0x10, 0x11, 0x11, 0,    0,    0,
    0,    0,    0,    0,    0,    0x33, 1,    0,    0,    0x11, 1,    0,    0,    0x11, 0x11, 0,    0,    0x44, 0x14,
    0,    0,    0x44, 0x14, 0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0x10, 0x33, 0x33, 0,    0x10, 0x33, 0x11, 0,    0x10, 0x44, 0x11, 0,    0x10, 0x44, 0x44, 0,    0x10, 0x44, 0x44,
    0,    0x10, 0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x33, 1,    0,    0,    0x11, 1,    0,
    0,    0x11, 0x11, 0,    0,    0x44, 0x14, 0,    0,    0x44, 0x14, 0,    0,    0x11, 0x11, 0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33, 0x33, 0,    0x10, 0x33, 0x11, 0,    0x10, 0x44, 0x11, 0,
    0x10, 0x44, 0x44, 0,    0x10, 0x44, 0x44, 0,    0x10, 0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,
    0x33, 1,    0,    0,    0x11, 1,    0,    0,    0x11, 0x11, 0,    0,    0x44, 0x14, 0,    0,    0x44, 0x14, 0,
    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33, 0x33, 0,    0x10,
    0x33, 0x11, 0,    0x10, 0x44, 0x11, 0,    0x10, 0x44, 0x44, 0,    0x10, 0x44, 0x44, 0,    0x10, 0x11, 0x11, 0,
    0,    0,    0,    0,    0,    0,    0,    0x33, 1,    0,    0,    0x11, 1,    0,    0,    0x11, 0x11, 0,    0,
    0x44, 0x14, 0,    0,    0x44, 0x14, 0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0x10, 0x33, 0,    0,    0x10, 0x33, 0,    0,    0x10, 0x44, 0,    0,    0x10, 0x44, 0,    0,
    0x10, 0x44, 0,    0,    0x10, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x13, 0,    0,    0,    0x13,
    0,    0,    0,    0x11, 0,    0,    0,    1,    0,    0,    0,    1,    0,    0,    0,    1,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33, 0,    0,    0x10, 0x33, 0,    0,    0x10,
    0x44, 0,    0,    0x10, 0x44, 0,    0,    0x10, 0x44, 0,    0,    0x10, 0x11, 0,    0,    0,    0,    0,    0,
    0,    0,    0x13, 0,    0,    0,    0x13, 0,    0,    0,    0x11, 0,    0,    0,    1,    0,    0,    0,    1,
    0,    0,    0,    1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33,
    0,    0,    0x10, 0x33, 0,    0,    0x10, 0x44, 0,    0,    0x10, 0x44, 0,    0,    0x10, 0x44, 0,    0,    0x10,
    0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x13, 0,    0,    0,    0x13, 0,    0,    0,    0x11, 0,
    0,    0,    1,    0,    0,    0,    1,    0,    0,    0,    1,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11,
    0,    0,    0x10, 0x12, 0,    0,    0x10, 0x11, 0,    0,    0x10, 0x22, 0,    0,    0x10, 0x33, 0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0,    0x21, 1,    0,    0,    0x11, 1,
    0,    0,    0x22, 1,    0,    0,    0x13, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0x10, 0x11, 0,    0,    0x11, 0x22, 0,    0,    0x21, 0x12, 0,    0,    0x11, 0x11, 0,    0x10, 0x21, 0x12,
    0,    0x10, 0x33, 0x33, 0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,    0x21, 0x12, 0,
    0,    0x22, 0x11, 0,    0,    0x11, 0x11, 1,    0,    0x11, 0x22, 1,    0,    0x11, 0x33, 1,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 0,    0,    0x10, 0x22, 0,    0,    0x10, 0x21, 0,
    0,    0x10, 0x11, 0,    0,    0x11, 0x22, 0,    0x10, 0x31, 0x13, 0,    0,    0,    0,    0,    0,    0,    0,
    1,    0,    0,    0,    0x11, 0,    0,    0,    0x12, 0,    0,    0,    0x11, 1,    0,    0,    0x22, 0x11, 0,
    0,    0x31, 0x13, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0,    0,
    0,    0x11, 0,    0,    0,    0x21, 0,    0,    0x10, 0x11, 0,    0,    0x11, 0x22, 0,    0x10, 0x31, 0x13, 0,
    0,    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0,    0x22, 1,    0,    0,    0x12, 1,    0,    0,
    0x11, 1,    0,    0,    0x22, 0x11, 0,    0,    0x31, 0x13, 1,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0x11, 0,    0,    0x10, 0x21, 0,    0,    0x10, 0x12, 0,    0,    0x10, 0x11, 0,    0,
    0x11, 0x22, 0,    0x10, 0x31, 0x13, 0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,    0,    0,    0x12,
    1,    0,    0,    0x22, 1,    0,    0,    0x11, 1,    0,    0,    0x22, 0x11, 0,    0,    0x31, 0x13, 1,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 0,    0,    0x10,
    0x12, 0,    0,    0x10, 0x11, 0,    0,    0x11, 0x22, 0,    0x10, 0x31, 0x13, 0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0,    0x21, 1,    0,    0,    0x11, 1,    0,    0,    0x22,
    0x11, 0,    0,    0x31, 0x13, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11,
    0,    0,    0x10, 0x22, 0,    0x10, 0x11, 0x21, 0,    0x10, 0x22, 0x11, 0,    0x10, 0x22, 1,    0,    0x10, 0x33,
    1,    0,    0,    0,    0,    0,    0,    0,    0,    1,    0,    0,    0,    0x11, 0,    0,    0,    0x12, 0,
    0,    0,    0x11, 0x11, 1,    0,    0x10, 0x22, 1,    0,    0x10, 0x33, 1,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0x10, 0,    0,    0,    0x11, 0,    0x10, 0x11, 0x21, 0,    0x10, 0x22, 0x11,
    0,    0x10, 0x22, 1,    0,    0x10, 0x33, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 1,    0,
    0,    0x22, 1,    0,    0,    0x12, 1,    0,    0,    0x11, 0x11, 1,    0,    0x10, 0x22, 1,    0,    0x10, 0x33,
    1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,    0,    0x10, 0x21, 0,
    0x10, 0x11, 0x12, 0,    0x10, 0x12, 0x11, 0,    0x10, 0x22, 1,    0,    0x10, 0x33, 1,    0,    0,    0,    0,
    0,    0,    0,    0,    0x11, 0,    0,    0,    0x12, 1,    0,    0,    0x22, 1,    0,    0,    0x11, 0x11, 1,
    0,    0x10, 0x22, 1,    0,    0x10, 0x33, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0x10, 0x11, 0,    0x10, 0x11, 0x12, 0,    0x10, 0x12, 0x11, 0,    0x10, 0x22, 1,    0,
    0x10, 0x33, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0,
    0x21, 1,    0,    0,    0x11, 0x11, 1,    0,    0x10, 0x22, 1,    0,    0x10, 0x33, 1,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 0,    0,    0x11, 0x22, 0,    0,
    0x21, 0x12, 0,    0,    0x21, 0x11, 0,    0,    0x31, 0x31, 0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0x11, 1,    0,    0,    0x22, 0x11, 0,    0,    0x21, 0x12, 0,    0,    0x21, 0x12, 0,    0,
    0x33, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11,
    0x11, 0,    0,    0x21, 0x12, 0,    0,    0x11, 0x22, 0,    0x10, 0x11, 0x11, 0,    0x10, 0x33, 0x33, 0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    1,    0,    0,    0,    1,
    0,    0,    0,    0x11, 0,    0,    0,    0x13, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0x11, 0,    0,    0x10, 0x21, 0,    0,    0x10, 0x22, 0,    0x10, 0x11,
    0x11, 0,    0x10, 0x33, 0x33, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,
    0,    0,    0x12, 0,    0,    0,    0x11, 0,    0,    0,    0x11, 0,    0,    0,    0x13, 1,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 0,    0,    0x11, 0x22,
    0,    0,    0x21, 0x21, 0,    0x10, 0x11, 0x11, 0,    0x10, 0x33, 0x33, 0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    1,    0,    0,    0,    0x11, 0,    0,    0,    0x12, 0,    0,    0,    0x11, 0,
    0,    0,    0x13, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,    0x21, 0x11, 0,    0x10, 0x11, 0x11, 0,    0x10, 0x33, 0x33,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,    0,
    0,    0x12, 0,    0,    0,    0x11, 0,    0,    0,    0x13, 1,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0x11, 0x11, 0,    0x10, 0x31, 0x33, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,    0,    0,    0x13, 1,    0,
    0,    0,    0,    0x10, 0x33, 0,    0,    0x10, 0x33, 0,    0,    0x10, 0x44, 0,    0,    0x10, 0x44, 0,    0,
    0x10, 0x44, 0,    0,    0x10, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x13, 0,    0,    0,    0x13,
    0,    0,    0,    0x11, 0,    0,    0,    1,    0,    0,    0,    1,    0,    0,    0,    1,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33, 0x33, 0,    0x10, 0x33, 0x31, 0,    0x10, 0x44,
    0x11, 0,    0x10, 0x44, 0x11, 0,    0x10, 0x44, 1,    0,    0x10, 0x11, 1,    0,    0,    0,    0,    0,    0,
    0,    0,    0x13, 0x33, 1,    0,    0x33, 0x33, 1,    0,    0x44, 0x44, 1,    0,    0x41, 0x44, 1,    0,    0x11,
    0x44, 1,    0,    0x10, 0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33, 0x11,
    0,    0x10, 0x33, 0x11, 0,    0x10, 0x44, 0x14, 0,    0x10, 0x41, 0x44, 0,    0,    0x11, 0x44, 0,    0,    0x10,
    0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x33, 1,    0,    0x11, 0x33, 1,    0,    0x41, 0x44,
    1,    0,    0x44, 0x14, 1,    0,    0x44, 0x11, 0,    0,    0x11, 1,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0x10, 0x33, 0x11, 0,    0x10, 0x33, 0x11, 0,    0x10, 0x44, 0x14, 0,    0x10, 0x41, 0x44,
    0,    0,    0x11, 0x44, 0,    0,    0x10, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x33, 1,
    0,    0x11, 0x33, 1,    0,    0x41, 0x44, 1,    0,    0x44, 0x14, 1,    0,    0x44, 0x11, 0,    0,    0x11, 1,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33, 0x11, 0,    0x10, 0x33, 0x11, 0,
    0x10, 0x44, 0x14, 0,    0x10, 0x41, 0x44, 0,    0,    0x11, 0x44, 0,    0,    0x10, 0x11, 0,    0,    0,    0,
    0,    0,    0,    0,    0x11, 0x33, 1,    0,    0x11, 0x33, 1,    0,    0x41, 0x44, 1,    0,    0x44, 0x14, 1,
    0,    0x44, 0x11, 0,    0,    0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10,
    0x33, 0x11, 0,    0x10, 0x33, 0x11, 0,    0x10, 0x44, 0x14, 0,    0x10, 0x41, 0x44, 0,    0,    0x11, 0x44, 0,
    0,    0x10, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x33, 1,    0,    0x11, 0x33, 1,    0,
    0x41, 0x44, 1,    0,    0x44, 0x14, 1,    0,    0x44, 0x11, 0,    0,    0x11, 1,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0x10, 0x33, 1,    0,    0x10, 0x33, 0x11, 0,    0x10, 0x44, 0x14, 0,    0x10,
    0x41, 0x44, 0,    0,    0x11, 0x44, 0,    0,    0x10, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x10,
    0x33, 1,    0,    0x11, 0x33, 1,    0,    0x41, 0x44, 1,    0,    0x44, 0x14, 1,    0,    0x44, 0x11, 0,    0,
    0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33, 1,    0,    0x10, 0x33,
    0x11, 0,    0x10, 0x44, 0x14, 0,    0x10, 0x41, 0x44, 0,    0,    0x11, 0x44, 0,    0,    0x10, 0x11, 0,    0,
    0,    0,    0,    0,    0,    0,    0x10, 0x33, 1,    0,    0x11, 0x33, 1,    0,    0x41, 0x44, 1,    0,    0x44,
    0x14, 1,    0,    0x44, 0x11, 0,    0,    0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0x10, 0x33, 1,    0,    0x10, 0x33, 0x11, 0,    0x10, 0x44, 0x14, 0,    0x10, 0x41, 0x44, 0,    0,    0x11,
    0x44, 0,    0,    0x10, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33, 1,    0,    0x11, 0x33,
    1,    0,    0x41, 0x44, 1,    0,    0x44, 0x14, 1,    0,    0x44, 0x11, 0,    0,    0x11, 1,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33, 1,    0,    0x10, 0x33, 0x11, 0,    0x10, 0x44, 0x14,
    0,    0x10, 0x41, 0x44, 0,    0,    0x11, 0x44, 0,    0,    0x10, 0x11, 0,    0,    0,    0,    0,    0,    0,
    0,    0x10, 0x33, 1,    0,    0x11, 0x33, 1,    0,    0x41, 0x44, 1,    0,    0x44, 0x14, 1,    0,    0x44, 0x11,
    0,    0,    0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x31, 0x11, 0,
    0x10, 0x33, 0x11, 0,    0x10, 0x44, 0x41, 0,    0x10, 0x44, 0x41, 0,    0x10, 0x44, 0x11, 0,    0x10, 0x11, 1,
    0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13, 0,    0,    0x44, 0x14, 0,
    0,    0x44, 0x11, 0,    0,    0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0x10, 0x11, 0x11, 0,    0x10, 0x31, 0x33, 0,    0x10, 0x44, 0x11, 0,    0x10, 0x44, 0x11, 0,
    0x10, 0x41, 0x44, 0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x33, 1,    0,    0,
    0x33, 1,    0,    0,    0x44, 1,    0,    0,    0x44, 1,    0,    0,    0x44, 1,    0,    0,    0x11, 1,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 0x11, 0,    0x10, 0x31, 0x33, 0,    0x10,
    0x44, 0x11, 0,    0x10, 0x44, 0x11, 0,    0x10, 0x41, 0x44, 0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,
    0,    0,    0,    0x33, 1,    0,    0,    0x33, 1,    0,    0,    0x44, 1,    0,    0,    0x44, 1,    0,    0,
    0x44, 1,    0,    0,    0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11,
    0x11, 0,    0x10, 0x31, 0x33, 0,    0x10, 0x44, 0x11, 0,    0x10, 0x44, 0x11, 0,    0x10, 0x41, 0x44, 0,    0,
    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x33, 1,    0,    0,    0x33, 1,    0,    0,    0x44,
    1,    0,    0,    0x44, 1,    0,    0,    0x44, 1,    0,    0,    0x11, 1,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0x10, 0x11, 0x11, 0,    0x10, 0x31, 0x33, 0,    0x10, 0x44, 0x11, 0,    0x10, 0x44,
    0x11, 0,    0x10, 0x41, 0x44, 0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x33, 1,
    0,    0,    0x33, 1,    0,    0,    0x44, 1,    0,    0,    0x44, 1,    0,    0,    0x44, 1,    0,    0,    0x11,
    1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33, 0x11, 0,    0x10, 0x33, 0x11,
    0,    0x10, 0x44, 0x11, 0,    0x10, 0x41, 0x44, 0,    0,    0x11, 0x41, 0,    0,    0x41, 0x14, 0,    0,    0x11,
    0x11, 0,    0,    0,    0,    0x33, 1,    0,    0,    0x11, 1,    0,    0,    0x44, 1,    0,    0,    0x14, 1,
    0,    0,    0x11, 0,    0,    0,    1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 0,    0,    0x10, 0x22,
    0,    0,    0x10, 0x21, 0,    0,    0x10, 0x11, 0,    0,    0x11, 0x33, 0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    1,    0,    0,    0,    0x11, 0,    0,    0,    0x12, 0,    0,    0,    0x11, 1,
    0,    0,    0x33, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0x10, 0,    0,    0,    0x11, 0,    0,    0,    0x21, 0,    0,    0x10, 0x11, 0,    0,    0x11, 0x33,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0,    0x22, 1,    0,
    0,    0x12, 1,    0,    0,    0x11, 1,    0,    0,    0x33, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,    0,    0x10, 0x21, 0,    0,    0x10, 0x12, 0,
    0,    0x10, 0x11, 0,    0,    0x11, 0x33, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0x11, 0,    0,    0,    0x12, 1,    0,    0,    0x22, 1,    0,    0,    0x11, 1,    0,    0,    0x33, 0x11, 0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0x10, 0x11, 0,    0,    0x10, 0x12, 0,    0,    0x10, 0x11, 0,    0,    0x11, 0x33, 0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0,    0x21, 1,    0,    0,
    0x11, 1,    0,    0,    0x33, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0x10, 0x11, 0,    0,    0x10, 0x22, 0,    0,    0x10, 0x21, 0,    0,    0,    0x11, 0,    0,
    0,    0x31, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    1,    0,    0,    0,    0x11,
    0,    0,    0,    0x12, 0,    0,    0,    0x11, 0,    0,    0,    0x13, 0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,    0,    0x10, 0x21, 0,    0,    0x10,
    0x22, 0,    0,    0x10, 0x11, 0,    0,    0x10, 0x33, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0x11, 0,    0,    0,    0x12, 0,    0,    0,    0x11, 0,    0,    0,    1,    0,    0,    0,    1,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11,
    0,    0,    0x10, 0x21, 0,    0,    0x10, 0x12, 0,    0,    0x10, 0x11, 0,    0,    0,    0x31, 0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,    0,    0,    0x12, 1,    0,    0,    0x22, 1,
    0,    0,    0x11, 1,    0,    0,    0x13, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 0,    0,    0x10, 0x12, 0,    0,    0x10, 0x11,
    0,    0,    0,    0x31, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0x11, 1,    0,    0,    0x21, 1,    0,    0,    0x11, 1,    0,    0,    0x13, 0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 0,    0,    0x11, 0x22, 0,
    0,    0x21, 0x12, 0,    0,    0x11, 0x11, 0,    0,    0x31, 0x33, 0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0x11, 0x11, 0,    0,    0x12, 0x12, 0,    0,    0x22, 0x11, 0,    0,    0x11, 1,    0,
    0,    0x33, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0x10, 0x11, 0,    0,    0x10, 0x22, 0,    0,    0x10, 0x21, 0,    0,    0x10, 0x11, 0,    0,    0x11, 0x33, 0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    1,    0,    0,    0,    0x11, 0,    0,    0,
    0x12, 0,    0,    0,    0x11, 1,    0,    0,    0x33, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0,    0,    0,    0x11, 0,    0,    0,    0x21, 0,    0,
    0x10, 0x11, 0,    0,    0x11, 0x33, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11,
    1,    0,    0,    0x22, 1,    0,    0,    0x12, 1,    0,    0,    0x11, 1,    0,    0,    0x33, 0x11, 0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,    0,    0x10,
    0x21, 0,    0,    0x10, 0x12, 0,    0,    0x10, 0x11, 0,    0,    0x11, 0x33, 0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0x11, 0,    0,    0,    0x12, 1,    0,    0,    0x22, 1,    0,    0,    0x11,
    1,    0,    0,    0x33, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,    0x21, 0x11, 0,    0,    0x11, 0x11, 0,    0x10, 0x31,
    0x33, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,
    0,    0,    0x12, 0,    0,    0,    0x11, 0,    0,    0,    0x13, 1,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 0,    0,    0x10, 0x22, 0,    0,    0x10, 0x21,
    0,    0,    0x11, 0x11, 0,    0,    0x31, 0x13, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    1,    0,    0,    0,    0x11, 0,    0,    0,    0x12, 0,    0,    0,    0x11, 0x11, 0,    0,    0x31, 0x13,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0,
    0,    0,    0x11, 0,    0,    0,    0x21, 0,    0,    0x11, 0x11, 0,    0,    0x31, 0x13, 0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0,    0x22, 1,    0,    0,    0x12, 1,    0,
    0,    0x11, 0x11, 0,    0,    0x31, 0x13, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0x11, 0,    0,    0x10, 0x21, 0,    0,    0x10, 0x12, 0,    0,    0x11, 0x11, 0,
    0,    0x31, 0x13, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,    0,    0,
    0x12, 1,    0,    0,    0x22, 1,    0,    0,    0x11, 0x11, 0,    0,    0x31, 0x13, 0,    0,    0,    0,    0x31,
    0x13, 0,    0,    0x31, 0x13, 0,    0,    0x41, 0x44, 0,    0,    0x41, 0x14, 0,    0,    0x11, 0x44, 0,    0,
    0x10, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13, 0,    0,    0x44,
    0x14, 0,    0,    0x11, 0x11, 0,    0,    0x44, 0x14, 0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13, 0,    0,    0x41, 0x44, 0,    0,    0x41,
    0x14, 0,    0,    0x11, 0x44, 0,    0,    0x10, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x13,
    0,    0,    0x31, 0x13, 0,    0,    0x44, 0x14, 0,    0,    0x11, 0x11, 0,    0,    0x44, 0x14, 0,    0,    0x11,
    0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13,
    0,    0,    0x41, 0x44, 0,    0,    0x41, 0x14, 0,    0,    0x11, 0x44, 0,    0,    0x10, 0x11, 0,    0,    0,
    0,    0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13, 0,    0,    0x44, 0x14, 0,    0,    0x11, 0x11,
    0,    0,    0x44, 0x14, 0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0x31, 0x13, 0,    0,    0x31, 0x13, 0,    0,    0x41, 0x44, 0,    0,    0x41, 0x14, 0,    0,    0x11, 0x44,
    0,    0,    0x10, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13, 0,
    0,    0x44, 0x14, 0,    0,    0x11, 0x11, 0,    0,    0x44, 0x14, 0,    0,    0x11, 0x11, 0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0,    0,    0,    0x31, 0,    0,    0,    0x41, 0,
    0,    0,    0x41, 0,    0,    0,    0x41, 0,    0,    0,    0x11, 0,    0,    0,    0,    0,    0,    0,    0,
    0x13, 0,    0,    0,    0x13, 0,    0,    0,    0x14, 0,    0,    0,    0x14, 0,    0,    0,    0x14, 0,    0,
    0,    0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33, 0,    0,
    0x10, 0x33, 0,    0,    0x10, 0x44, 0,    0,    0x10, 0x44, 0,    0,    0x10, 0x44, 0,    0,    0x10, 0x11, 0,
    0,    0,    0,    0,    0,    0,    0,    1,    0,    0,    0,    1,    0,    0,    0,    1,    0,    0,    0,
    1,    0,    0,    0,    1,    0,    0,    0,    1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0x31, 0,    0,    0,    0x31, 0,    0,    0,    0x41, 0,    0,    0,    0x41, 0,    0,
    0,    0x41, 0,    0,    0,    0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x13, 0,    0,    0,    0x13,
    0,    0,    0,    0x14, 0,    0,    0,    0x14, 0,    0,    0,    0x14, 0,    0,    0,    0x11, 0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0,    0,    0,    0x31, 0,    0,    0,
    0x41, 0,    0,    0,    0x41, 0,    0,    0,    0x41, 0,    0,    0,    0x11, 0,    0,    0,    0,    0,    0,
    0,    0,    0x13, 0,    0,    0,    0x13, 0,    0,    0,    0x14, 0,    0,    0,    0x14, 0,    0,    0,    0x14,
    0,    0,    0,    0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x33,
    0,    0,    0x31, 0x13, 0,    0,    0x41, 0x14, 0,    0,    0x41, 0x14, 0,    0,    0x41, 0x14, 0,    0,    0x11,
    0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x33, 0x13, 0,    0,    0x31, 0x13, 0,    0,    0x41, 0x14,
    0,    0,    0x41, 0x14, 0,    0,    0x41, 0x14, 0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13, 0,    0,    0x41, 0x14, 0,    0,    0x41, 0x44,
    0,    0,    0x11, 0x44, 0,    0,    0x10, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x13, 0,
    0,    0x31, 0x13, 0,    0,    0x41, 0x14, 0,    0,    0x44, 0x14, 0,    0,    0x44, 0x11, 0,    0,    0x11, 1,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13, 0,
    0,    0x41, 0x14, 0,    0,    0x41, 0x44, 0,    0,    0x11, 0x44, 0,    0,    0x10, 0x11, 0,    0,    0,    0,
    0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13, 0,    0,    0x41, 0x14, 0,    0,    0x44, 0x14, 0,
    0,    0x44, 0x11, 0,    0,    0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0x31, 0x13, 0,    0,    0x31, 0x13, 0,    0,    0x41, 0x14, 0,    0,    0x41, 0x44, 0,    0,    0x11, 0x44, 0,
    0,    0x10, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13, 0,    0,
    0x41, 0x14, 0,    0,    0x44, 0x14, 0,    0,    0x44, 0x11, 0,    0,    0x11, 1,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0x10, 0x33, 0x11, 0,    0x10, 0x33, 0x11, 0,    0x10, 0x44, 0x11, 0,    0x10,
    0x44, 0x44, 0,    0x10, 0x41, 0x44, 0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x33,
    1,    0,    0,    0x33, 1,    0,    0,    0x44, 1,    0,    0,    0x44, 1,    0,    0,    0x14, 1,    0,    0,
    0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x31,
    0x13, 0,    0,    0x41, 0x14, 0,    0,    0x41, 0x44, 0,    0,    0x11, 0x44, 0,    0,    0x10, 0x11, 0,    0,
    0,    0,    0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13, 0,    0,    0x41, 0x14, 0,    0,    0x44,
    0x14, 0,    0,    0x41, 0x14, 0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13, 0,    0,    0x41, 0x14, 0,    0,    0x41, 0x44, 0,    0,    0x11,
    0x44, 0,    0,    0x10, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13,
    0,    0,    0x41, 0x14, 0,    0,    0x44, 0x14, 0,    0,    0x41, 0x14, 0,    0,    0x11, 0x11, 0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13, 0,    0,    0x41, 0x14,
    0,    0,    0x41, 0x44, 0,    0,    0x11, 0x44, 0,    0,    0x10, 0x11, 0,    0,    0,    0,    0,    0,    0,
    0,    0x31, 0x13, 0,    0,    0x31, 0x13, 0,    0,    0x41, 0x14, 0,    0,    0x44, 0x14, 0,    0,    0x41, 0x14,
    0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 0,    0,    0x10, 0x12,
    0,    0,    0x11, 0x11, 0,    0,    0x31, 0x13, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0x11, 1,    0,    0,    0x21, 1,    0,    0,    0x11, 0x11, 0,    0,    0x31, 0x13,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,
    0,    0x10, 0x31, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,    0,    0,    0x13, 1,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0x11, 0x11, 0x11, 0,    0x31, 0x33, 0x33, 0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 1,    0,
    0x33, 0x33, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 0x11, 0,    0x10, 0x33,
    0x33, 0,    0x10, 0x44, 0x44, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0x11, 0x11, 0,    0,    0x33, 0x13, 0,    0,    0x44, 0x14, 0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x11, 0,    0,    0x11, 0x22, 0,    0,    0x21, 0x12,
    0,    0,    0x21, 0x12, 0,    0,    0x11, 0x22, 0,    0x10, 0x31, 0x13, 0,    0,    0,    0,    0,    0,    0,
    0,    0x11, 1,    0,    0,    0x22, 0x11, 0,    0,    0x21, 0x12, 0,    0,    0x21, 0x12, 0,    0,    0x22, 0x11,
    1,    0,    0x33, 0x31, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,
    0,    0,    0x31, 0,    0,    0,    0x31, 0,    0,    0,    0x11, 0,    0,    0,    0x31, 0,    0,    0,    0x11,
    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,    0,    0,    0x13, 0,    0,    0,    0x13, 0,    0,
    0,    0x13, 0,    0,    0,    0x11, 0,    0,    0,    1,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x31,
    0x13, 0,    0,    0x41, 0x14, 0,    0,    0x41, 0x44, 0,    0,    0x11, 0x44, 0,    0,    0x10, 0x11, 0,    0,
    0,    0,    0,    0,    0,    0,    0x31, 0x13, 0,    0,    0x31, 0x13, 0,    0,    0x41, 0x14, 0,    0,    0x44,
    0x14, 0,    0,    0x41, 0x14, 0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x11, 0,    0,    0,    0x41, 0,    0,    0,
    0x41, 0,    0,    0,    0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0x11, 0,    0,    0,    0x14, 0,    0,    0,    0x14, 0,    0,    0,    0x11, 0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33, 0,    0,    0x10, 0x33, 0,    0,    0x10, 0x41,
    0,    0,    0,    0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0x33, 1,    0,    0,    0x33, 1,    0,    0,    0x14, 1,    0,    0,    0x11, 0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x41, 0x44, 0x44, 0,
    0x11, 0x44, 0x44, 0,    0x10, 0x11, 0x11, 0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0x44, 0x44, 1,    0,    0x44, 0x14, 1,    0,    0x11, 0x11, 0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0x31, 0x33, 0,    0,    0x41, 0x44, 0,    0,    0x11, 0x11, 0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x33, 1,    0,    0,
    0x44, 1,    0,    0,    0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x44, 0x44, 0,    0x10, 0x11, 0x11, 0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0x44, 0x11, 0,    0,    0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x10, 0x33,
    0x11, 0,    0x10, 0x33, 0x11, 0,    0x10, 0x41, 0x14, 0,    0,    0x11, 0x44, 0,    0,    0x10, 0x11, 0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0x31, 0x33, 0x13, 0,    0x31, 0x33, 0x11, 0,    0x44,
    0x44, 0x14, 0,    0x14, 0x41, 0x11, 0,    0x11, 0x11, 1,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0};

u8 gFlyOffStage __attribute__((aligned(4)));
u8 gIsSubBlendFadeRequested __attribute__((aligned(4)));
u16 gMainBgPaletteValue __attribute__((aligned(4)));
s32 gAddedLineCount;
s32 gPrevLineFrameSum;
s32 gFadeFrames;
s32 gLineEntryCount;
s32 gGlyphCount;
s32 gSubScreenStateCounter;
s32 gGroupCount;
s32 gScaledFramesPerLine;
s32 gGroupIndex;
s32 gStateTimer;
s32 gSubScreenState;
GlyphLine gGlyphLines[6];
u8 gGlyphReachTimers[0x80];
u8 gGlyphLevels[0x80];
u8 gGlyphLineBytes[0x80];
u16 gGlyphAngles[0x80];
s32 gGlyphTileIndices[0x80];
s32 gGlyphWavePhaseOrSpeed[0x80];
s32 gGlyphHomeX[0x80];
s32 gGlyphHomeY[0x80];
s32 gGlyphOffsetY[0x80];
s32 gGlyphDistances[0x80];
s32 gGlyphRippleOffsetX[0x80];
s32 gGlyphRippleOffsetY[0x80];
s32 gGlyphWavePeriods[0x80];
s32 gGlyphOffsetX[0x80];
u16 gRippleGlyphAngles[4][0x80];
s32 gRippleGlyphDisplacements[4][0x80];
s32 gRippleGlyphSpeeds[4][0x80];

s32 GetGlyphLeftShift(u32 code) {
    if (code >= 104) {
        return 0;
    }
    return gGlyphLeftShiftsByCode[code];
}

s32 GetGlyphWidth(u32 code) {
    if (code > 104) {
        return 0;
    }
    if (code == 104) {
        return 8;
    }
    return gGlyphWidthsByCode[code];
}

s32 ComputeTextWidth(u8 *text, s32 count) {
    s32 width = 0;
    for (s32 i = 0; i < count; i++) {
        if (text[i] >= 105) {
            return width;
        }
        width += GetGlyphWidth(text[i]);
    }
    return width;
}

void ResetGlyphState(void) {
    gGlyphCount = 0;
    gGroupIndex = 0;
    gStateTimer = 0;
    gSubScreenState = 0;
    s32 i;
    for (i = 0; i < 6; i++) {
        gGlyphLines[i].mLineState = 0;
    }
    gLineEntryCount = 0;
    gGroupCount = 0;
    for (i = 0; i >= 0; i++) {
        gLineEntryCount++;
        if (gLineEntries[i].mTextBytes == NULL) {
            gGroupCount++;
            break;
        }
        if (gLineEntries[i].mGroupIndex > gGroupCount) {
            gGroupCount = gLineEntries[i].mGroupIndex;
        }
    }
    gScaledFramesPerLine = ((0x3f07 - (gGroupCount - 1) * 155) << 6) / (gLineEntryCount - 1);
    gPrevLineFrameSum = 0;
    gAddedLineCount = 0;
}

void DrawGlyphs(void) {
    BOOL isAllAdded = TRUE;
    s32 level;
    s32 levelOffset;
    s32 glyphIndex;
    GlyphLine *glyphLine;
    u8 *reachTimer;
    u8 *glyphLevel;
    s32 lineIndex;
    glyphLine = gGlyphLines;
    for (lineIndex = 0; lineIndex < 6; lineIndex++, glyphLine++) {
        if (glyphLine->mLineState == 0) {
            continue;
        }
        glyphIndex = glyphLine->mFirstGlyphIndex;
        if (glyphIndex > glyphLine->mLastGlyphIndex) {
            continue;
        }
        reachTimer = gGlyphReachTimers + glyphIndex;
        glyphLevel = gGlyphLevels + glyphIndex;
        do {
            gGlyphOamSource.mTileBits = gGlyphOamSource.mTileBits & ~TILE_BITS_INDEX_MASK |
                                        (u16) gGlyphTileIndices[glyphIndex] & TILE_BITS_INDEX_MASK;
            level = (*reachTimer >> 2) + *glyphLevel;
            levelOffset = glyphLine->mLevelOffset;
            if (level >= 7) {
                level = 7;
            }
            if (IsGlyphBlinkOnInAnyRipple(glyphIndex) != 0) {
                if (levelOffset == 0) {
                    levelOffset = 8;
                } else {
                    levelOffset = 0;
                }
            }
            isAllAdded &= AddSubOamEntriesUnscaled(
                &gGlyphOamSource,
                gGlyphHomeX[glyphIndex] + (gGlyphOffsetX[glyphIndex] >> 4) + (gGlyphRippleOffsetX[glyphIndex] >> 8),
                gGlyphHomeY[glyphIndex] + (gGlyphOffsetY[glyphIndex] >> 4) + (gGlyphRippleOffsetY[glyphIndex] >> 8), 4,
                level + levelOffset, 0, 0);
            glyphIndex++;
            reachTimer++;
            glyphLevel++;
        } while (glyphIndex <= glyphLine->mLastGlyphIndex);
    }
}

void AddLineGlyphs(s32 homeY, u8 *text, s32 unusedValue) {
    s32 glyphX = 128 - (ComputeTextWidth(text, 40) >> 1);
    s32 rowDistance = homeY - 88;
    s32 i;
    if (rowDistance < 0) {
        rowDistance = -rowDistance;
    }
    for (i = 0; i < 40; i++) {
        if (text[i] >= 105) {
            return;
        }
        if (text[i] != 104) {
            s32 glyphIndex = gGlyphCount;
            if (glyphIndex >= 128) {
                return;
            }
            gGlyphHomeX[glyphIndex] = glyphX - GetGlyphLeftShift(text[i]);
            gGlyphHomeY[glyphIndex] = homeY;
            gGlyphTileIndices[glyphIndex] = ((text[i] & 15) << 1) + ((text[i] & 0x70) << 2);
            gGlyphLineBytes[glyphIndex] = text[i];
            if (gGlyphHomeX[glyphIndex] > 124) {
                gGlyphOffsetX[gGlyphCount] = ((rowDistance + (gGlyphHomeX[glyphIndex] - 124)) * 2 + 80) << 4;
            } else {
                gGlyphOffsetX[gGlyphCount] = ((rowDistance + (124 - gGlyphHomeX[glyphIndex])) * 2 + 80) << 4;
            }
            gGlyphDistances[gGlyphCount] = gGlyphOffsetX[gGlyphCount];
            gGlyphWavePhaseOrSpeed[gGlyphCount] = (AdvanceRandomAndCount() & 0x7c) >> 2;
            gGlyphWavePeriods[gGlyphCount] = ((AdvanceRandomAndCount() & 0x7c) >> 2) + 10;
            gGlyphOffsetY[gGlyphCount] = 0;
            gGlyphRippleOffsetX[gGlyphCount] = 0;
            gGlyphRippleOffsetY[gGlyphCount] = 0;
            for (s32 j = 0; j < 4; j++) {
                gRippleGlyphDisplacements[j][gGlyphCount] = 0;
                gRippleGlyphSpeeds[j][gGlyphCount] = 0;
            }
            glyphIndex = gGlyphCount;
            u16 angle = FX_Atan2Idx(gGlyphHomeY[glyphIndex] - 96, gGlyphHomeX[glyphIndex] - 124);
            gGlyphLevels[glyphIndex] = 7;
            gGlyphAngles[glyphIndex] = angle;
            gGlyphCount = gGlyphCount + 1;
        }
        glyphX += GetGlyphWidth(text[i]);
    }
}

void StartGroupLines(s32 groupIndex) {
    s32 entryIndex = -1;
    s32 entryCount = gLineEntryCount;
    s32 i;
    for (i = 0; i < entryCount; i++) {
        if (groupIndex == gLineEntries[i].mGroupIndex) {
            entryIndex = i;
            break;
        }
    }
    if (entryIndex == -1) {
        return;
    }
    s32 lineCount = 0;
    GlyphLine *line = gGlyphLines;
    for (i = 0; i < 6; i++, line++) {
        if (groupIndex != gLineEntries[entryIndex].mGroupIndex) {
            break;
        }
        lineCount++;
        if (line->mLineState == 0) {
            line->mHomeY = gLineEntries[entryIndex].mHomeY;
            line->mLevelOffset = gLineEntries[entryIndex].mLevelOffset;
            line->mFirstGlyphIndex = gGlyphCount;
            AddLineGlyphs(line->mHomeY, gLineEntries[entryIndex].mTextBytes, 0);
            line->mLastGlyphIndex = gGlyphCount - 1;
            line->mWaveFrames = 0;
        }
        if (gLineEntries[entryIndex].mIsKept != 0) {
            line->mLineState = GLYPH_LINE_STATE_KEPT;
        } else {
            line->mLineState = 1;
        }
        entryIndex++;
    }
    s32 scaledLineFrames = (gScaledFramesPerLine * (lineCount + gAddedLineCount)) >> 6;
    gStateTimer = scaledLineFrames - gPrevLineFrameSum + 90;
    if (groupIndex == 0) {
        gStateTimer = 0x1be;
    }
    gPrevLineFrameSum = scaledLineFrames;
    gAddedLineCount = gAddedLineCount + lineCount;
    gSubScreenState = SUB_SCREEN_STATE_UNTIL_LINES_AT_HOME;
}

BOOL AdvanceToNextGroup(void) {
    gGroupIndex = gGroupIndex + 1;
    if (gGroupIndex >= gGroupCount) {
        gSubScreenState = SUB_SCREEN_STATE_UNTIL_BLEND_REQUEST;
        return FALSE;
    }
    gGlyphCount = 0;
    for (s32 i = 0; i < 6; i++) {
        GlyphLine *line = &gGlyphLines[i];
        if (line->mLineState == 1) {
            CombineLineIntoAllReachedMasks(i);
            line->mLineState = 0;
        } else if (line->mLineState == GLYPH_LINE_STATE_KEPT) {
            gGlyphCount = line->mLastGlyphIndex + 1;
        }
    }
    StartGroupLines(gGroupIndex);
    return TRUE;
}

// Adds a sine of the line's wave frames to the y offset of glyphs with distance above 0 (at most 0x400 if limited).
void AddSineToLineGlyphOffsetY(s32 lineIndex, s32 isDistanceLimited) {
    s32 glyphIndex = gGlyphLines[lineIndex].mFirstGlyphIndex;
    s32 lastGlyphIndex = gGlyphLines[lineIndex].mLastGlyphIndex;
    if (glyphIndex > lastGlyphIndex) {
        return;
    }
    do {
        s32 distance = gGlyphDistances[glyphIndex];
        if (distance > 0) {
            if (isDistanceLimited == 0 || distance <= 0x400) {
                s32 sineScale = distance >> 6;
                if (sineScale > 8) {
                    sineScale = 8;
                }
                s32 wavePhase =
                    (((PTR_AT(GlyphLine, gGlyphLines, lineIndex * 12)->mWaveFrames % gGlyphWavePeriods[glyphIndex])
                      << 16) /
                     gGlyphWavePeriods[glyphIndex]) &
                    0xffff;
                s32 sineOffset = (FX_SinCosTable_[((wavePhase >> 4) << 1) + 1] + 0x1000) * sineScale >> 9;
                sineOffset -= sineScale << 3;
                gGlyphOffsetY[glyphIndex] += sineOffset;
            }
        }
        glyphIndex++;
    } while (glyphIndex <= PTR_AT(GlyphLine, gGlyphLines, lineIndex * 12)->mLastGlyphIndex);
}

void UpdateGlyphOffsetsAndLevel(s32 glyphIndex) {
    s32 tableIndex = gGlyphAngles[glyphIndex] >> 4 << 1;
    s32 xFactor = FX_SinCosTable_[tableIndex + 1];
    s32 yFactor = FX_SinCosTable_[tableIndex];
    s32 distance = gGlyphDistances[glyphIndex];
    s32 scaledX = distance * xFactor;
    gGlyphOffsetX[glyphIndex] = scaledX >> 12;
    gGlyphOffsetY[glyphIndex] = distance * yFactor >> 12;
    if (distance >= 0x400) {
        gGlyphLevels[glyphIndex] = 7;
    } else {
        gGlyphLevels[glyphIndex] = distance >> 7 & 7;
    }
}

BOOL AdvanceLineGlyphsToHome(s32 lineIndex) {
    gGlyphLines[lineIndex].mWaveFrames = (gGlyphLines[lineIndex].mWaveFrames + 1) & 0x3f;
    s32 glyphIndex = gGlyphLines[lineIndex].mFirstGlyphIndex;
    s32 lastGlyphIndex = gGlyphLines[lineIndex].mLastGlyphIndex;
    BOOL isFinished = TRUE;
    if (glyphIndex <= lastGlyphIndex) {
        u8 *level = gGlyphLevels + glyphIndex;
        do {
            s32 distance = gGlyphDistances[glyphIndex];
            if (distance == 0) {
                *level = 0;
            } else {
                isFinished = FALSE;
                s32 tableIndex =
                    (((gGlyphWavePhaseOrSpeed[glyphIndex] + gGlyphLines[lineIndex].mWaveFrames) & 31) << 11) >> 4;
                s32 stepDistance = 80;
                stepDistance -= ((FX_SinCosTable_[(tableIndex << 1) + 1] + 0x1000) >> 9);
                if (stepDistance < 16) {
                    stepDistance = 16;
                }
                if (distance <= stepDistance) {
                    gGlyphDistances[glyphIndex] = 0;
                    gGlyphOffsetX[glyphIndex] = 0;
                    gGlyphOffsetY[glyphIndex] = 0;
                    *level = 0;
                } else {
                    gGlyphDistances[glyphIndex] = gGlyphDistances[glyphIndex] - stepDistance;
                    UpdateGlyphOffsetsAndLevel(glyphIndex);
                }
            }
            level++;
            glyphIndex++;
        } while (glyphIndex <= gGlyphLines[lineIndex].mLastGlyphIndex);
    }
    if (isFinished == 0) {
        AddSineToLineGlyphOffsetY(lineIndex, 0);
    }
    return isFinished;
}

BOOL AdvanceLinesToHome(void) {
    s32 i;
    BOOL isFinished = TRUE;
    for (i = 0; i < 6; i++) {
        if (gGlyphLines[i].mLineState != 0) {
            isFinished &= AdvanceLineGlyphsToHome(i);
        }
    }
    return isFinished;
}

// Sets |home y - 88| + |home x - 124| as each glyph's distance, clears its offsets and level; returns the largest.
s32 ResetLineGlyphsAndGetMaxDistance(s32 lineIndex) {
    s32 glyphIndex;
    s32 rowDistance = gGlyphLines[lineIndex].mHomeY - 88;
    s32 maxDistance = 0;
    if (rowDistance < 0) {
        rowDistance = -rowDistance;
    }
    glyphIndex = gGlyphLines[lineIndex].mFirstGlyphIndex;
    u16 lastGlyphIndex = gGlyphLines[lineIndex].mLastGlyphIndex;
    if (glyphIndex <= lastGlyphIndex) {
        u8 *level = gGlyphLevels + glyphIndex;
        do {
            s32 homeX = gGlyphHomeX[glyphIndex];
            if (homeX > 124) {
                gGlyphDistances[glyphIndex] = rowDistance + (homeX - 124);
            } else {
                gGlyphDistances[glyphIndex] = rowDistance + (124 - homeX);
            }
            gGlyphWavePhaseOrSpeed[glyphIndex] = 0;
            if (gGlyphDistances[glyphIndex] > maxDistance) {
                maxDistance = gGlyphDistances[glyphIndex];
            }
            gGlyphOffsetX[glyphIndex] = 0;
            gGlyphOffsetY[glyphIndex] = 0;
            glyphIndex++;
            *(level++) = 0;
        } while (glyphIndex <= lastGlyphIndex);
    }
    return maxDistance;
}

void ReduceLineGlyphDistances(s32 lineIndex, s32 amount) {
    s32 glyphIndex = gGlyphLines[lineIndex].mFirstGlyphIndex;
    s32 lastGlyphIndex = gGlyphLines[lineIndex].mLastGlyphIndex;
    if (glyphIndex > lastGlyphIndex) {
        return;
    }
    do {
        gGlyphDistances[glyphIndex] = gGlyphDistances[glyphIndex] - amount;
        glyphIndex++;
    } while (glyphIndex <= lastGlyphIndex);
}

// Resets the distances of the state 1 lines, subtracts 224 from them, sets sub screen state 4 and the timer to 0x41.
void StartLinesFlyOff(void) {
    s32 i;
    s32 maxDistance = 0;
    for (i = 0; i < 6; i++) {
        if (gGlyphLines[i].mLineState == 1) {
            s32 lineMaxDistance = ResetLineGlyphsAndGetMaxDistance(i);
            if (maxDistance < lineMaxDistance) {
                maxDistance = lineMaxDistance;
            }
        }
    }
    for (i = 0; i < 6; i++) {
        if (gGlyphLines[i].mLineState == 1) {
            ReduceLineGlyphDistances(i, 224);
        }
    }
    gSubScreenState = SUB_SCREEN_STATE_LINES_FLY_OFF;
    gStateTimer = 0x41;
}

BOOL AdvanceLineGlyphsFlyOff(s32 lineIndex) {
    BOOL isFinished = TRUE;
    s32 glyphIndex = gGlyphLines[lineIndex].mFirstGlyphIndex;
    s32 lastGlyphIndex = gGlyphLines[lineIndex].mLastGlyphIndex;
    if (glyphIndex <= lastGlyphIndex) {
        u8 *level = gGlyphLevels + glyphIndex;
        do {
            s32 distance = gGlyphDistances[glyphIndex];
            if (distance >= 0x400) {
                *level = 7;
            } else {
                if (distance <= 0) {
                    distance += 5;
                    if (distance > 0) {
                        gGlyphDistances[glyphIndex] = 1;
                        gGlyphWavePhaseOrSpeed[glyphIndex] = distance << 3;
                    } else {
                        gGlyphDistances[glyphIndex] = distance;
                    }
                } else {
                    gGlyphDistances[glyphIndex] = gGlyphDistances[glyphIndex] + gGlyphWavePhaseOrSpeed[glyphIndex];
                    gGlyphWavePhaseOrSpeed[glyphIndex] = gGlyphWavePhaseOrSpeed[glyphIndex] + 12;
                    UpdateGlyphOffsetsAndLevel(glyphIndex);
                }
                isFinished = FALSE;
            }
            glyphIndex++;
            level++;
        } while (glyphIndex <= gGlyphLines[lineIndex].mLastGlyphIndex);
    }
    if (isFinished == 0) {
        AddSineToLineGlyphOffsetY(lineIndex, 1);
    }
    return isFinished;
}

BOOL AdvanceLinesFlyOff(void) {
    s32 i;
    BOOL isFinished = TRUE;
    for (i = 0; i < 6; i++) {
        if (gGlyphLines[i].mLineState == 1) {
            isFinished &= AdvanceLineGlyphsFlyOff(i);
        }
    }
    return isFinished;
}

void StartSubBlendFade(void) {
    G2x_SetBlendAlpha_(&reg_G2S_DB_BLDCNT, 1, 32, 0, 16);
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x100;
    gSubScreenState = SUB_SCREEN_STATE_BLEND_FADE_UNTIL_FRAMES;
    gFadeFrames = 0;
}

void LoadScreenGraphics(void) {
    GXS_LoadOBJ(gScreenSubObjGraphics, 0, 0x3800);
    GXS_LoadOBJPltt(gScreenSubObjPalette, 0, 0x200);
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & ~3) | 1;
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & 0x43) | 0xf00;
    void *fileBuffer = LoadFileToHeapAndStoreCache(FILE_ENDING_UI_CREDIT_NCG_BIN);
    GXS_LoadBG0Char(fileBuffer, 0, 0x6000);
    FreeBlockIfNotNull(fileBuffer);
    LoadSubBgPalette(0x4a4, 0);
    fileBuffer = LoadFileToHeapAndStoreCache(FILE_ENDING_UI_CREDIT_NSC_BIN);
    GXS_LoadBG0Scr(fileBuffer, 0, 0x800);
    FreeBlockIfNotNull(fileBuffer);
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x1000;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & ~3) | 2;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & 0x43) | 0xf80;
    reg_G2_BG1OFS = 0;
    fileBuffer = LoadFileToHeapAndStoreCache(FILE_ENDING_UI_KOOPA_NCG_BIN);
    GX_LoadBG1Char(fileBuffer, 0, 0x5000);
    FreeBlockIfNotNull(fileBuffer);
    LoadMainBgPalette(0x4a7, 0, 0);
    fileBuffer = LoadFileToHeapAndStoreCache(FILE_ENDING_UI_KOOPA_NSC_BIN);
    GX_LoadBG1Scr(fileBuffer, 0, 0x800);
    FreeBlockIfNotNull(fileBuffer);
    u32 layerBits = gDispcntLayerBits | 2;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x1f00) | (layerBits << 8);
    gDispcntLayerBits = layerBits;
    GXS_LoadBGPltt(gSubBgPaletteValues, 0, 2);
    GX_LoadBGPltt(&gMainBgPaletteValue, 0, 2);
    ResetGlyphState();
    for (s32 i = 0; i < 4; i++) {
        gTouchRipples[i].ResetState();
    }
    u8 *reachTimer = gGlyphReachTimers;
    for (s32 i = 0; i < 128; i++) {
        *reachTimer++ = 0;
    }
    gFlyOffStage = 0;
    gIsSubBlendFadeRequested = 0;
}

void AdvanceSubScreenState(void) {
    switch (gSubScreenState) {
        case 0:
            gSubScreenState = 1;
            break;
        case 1:
            if (gScreenTransitionHolder.mScreenTransition.IsAnySlotNotFadingIn() != 0) {
                StartSeqUnlessCurrent(BGM_ENDING, 0);
                GXS_LoadOBJPltt(gScreenSubObjPalette, 0, 0x200);
                ResetGlyphState();
                StartGroupLines(0);
                AdvanceLinesToHome();
                gSubScreenStateCounter = 0;
            }
            break;
        case SUB_SCREEN_STATE_UNTIL_LINES_AT_HOME:
            if (AdvanceLinesToHome() != 0) {
                gSubScreenState = SUB_SCREEN_STATE_UNTIL_TIMER_FLY_OFF;
            }
            if (gStateTimer > 0) {
                gStateTimer--;
            }
            break;
        case SUB_SCREEN_STATE_UNTIL_TIMER_FLY_OFF:
            if (gStateTimer > 0) {
                gStateTimer--;
                break;
            }
            StartLinesFlyOff();
            break;
        case SUB_SCREEN_STATE_LINES_FLY_OFF:
            if (gFlyOffStage == 0) {
                gFlyOffStage = 1;
            } else if (gFlyOffStage == 1) {
                if (gGroupIndex >= gGroupCount - 1) {
                    StopSeqAndClearRequest(300);
                    gFlyOffStage = 2;
                }
            }
            if (AdvanceLinesFlyOff() != 0) {
                gSubScreenState = SUB_SCREEN_STATE_UNTIL_TIMER_NEXT_GROUP;
            }
            if (gStateTimer > 0) {
                gStateTimer--;
            }
            break;
        case SUB_SCREEN_STATE_UNTIL_TIMER_NEXT_GROUP:
            if (gStateTimer > 0) {
                gStateTimer--;
                break;
            }
            if (AdvanceToNextGroup() != 0) {
                AdvanceLinesToHome();
            }
            break;
        case SUB_SCREEN_STATE_UNTIL_BLEND_REQUEST:
            if (gIsSubBlendFadeRequested != 0) {
                StartSubBlendFade();
            }
            break;
        case SUB_SCREEN_STATE_BLEND_FADE_UNTIL_FRAMES:
            gFadeFrames++;
            if (gFadeFrames >= 60) {
                reg_G2S_DB_BLDCNT = 0;
                gSubScreenState = SUB_SCREEN_STATE_AFTER_BLEND_FADE;
            } else {
                s32 alpha = (gFadeFrames * 16) / 60;
                G2x_SetBlendAlpha_(&reg_G2S_DB_BLDCNT, 1, 32, alpha, 16 - alpha);
            }
            break;
        case SUB_SCREEN_STATE_AFTER_BLEND_FADE:
            break;
    }
    gSubScreenStateCounter++;
    if (gSubScreenState < 6) {
        AdvanceTouchRipples();
    }
}

TouchRipple gTouchRipples[4];
