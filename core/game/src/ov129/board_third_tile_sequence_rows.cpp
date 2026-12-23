#include "main/sub_oam_entries.h"
#include "ov130/model_render_default_scale.h"
#include "ov129/board_third_tile_sequence_rows.h"

OamSourceEntry gThirdTileSequenceFrame1Image[1] = {{0x401000e8, 0xffffb19b}};
OamSourceEntry gThirdTileSequenceFrame0Image[2] = {{0x401000e8, 0xb1da}, {0x2080e8, 0xffff61dc}};
FrameSequenceRow gThirdTileSequenceRows[2] = {gThirdTileSequenceFrame0Image, 4, 0, gThirdTileSequenceFrame1Image, 4, 0};
