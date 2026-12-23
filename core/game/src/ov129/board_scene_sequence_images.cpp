#include "main/sub_oam_entries.h"
#include "ov129/board_scene_sequence_images.h"
#include "ov129/board_scene.h"
#include "ov129/board_elimination_drop_queue_images.h"
#include "ov129/board_tile_sequence_tables.h"
#include "ov129/board_frame_sequence_entries.h"
#include "ov129/board_placed_cell_marker_images.h"
#include "ov129/board_piece_kind_images.h"
#include "ov129/board_hint_marker_image.h"
#include "ov129/board_queue_piece_images_by_kind.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/entries_and_counters.h"
#include "ov129/player_cycle.h"
#include "ov130/model_render_default_scale.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "model_draw_state.h"

OamSourceEntry gBoardSceneSequenceFrame0Image[1] = {{0x41f800f8, 0xffff4056}};
FrameSequenceTable gBoardSceneSequenceTable = {gBoardSceneSequenceRows, 6};
OamSourceEntry gBoardSceneSequenceFrame1Image[4] = {
    {0x70000000, 0x4019}, {0x61f00000, 0x4019}, {0x500000f0, 0x4019}, {0x41f000f0, 0xffff4019}};
OamSourceEntry gBoardSceneSequenceFrame2Image[9] = {
    {0x31ec4005, 0x409c}, {0x20054007, 0x409c}, {0x1ee80f0, 0x409a},  {0x440ef, 0x409c},      {0x81f000f0, 0x401c},
    {0x1f840eb, 0x401d},  {0x21f9400c, 0x401d}, {0x100e80f7, 0x405a}, {0x1ea80f8, 0xffff405a}};
FrameSequenceRow gBoardSceneSequenceRows[6] = {gBoardSceneSequenceFrame0Image,
                                               4,
                                               0,
                                               gBoardSceneSequenceFrame1Image,
                                               4,
                                               0,
                                               gBoardSceneSequenceFrame2Image,
                                               4,
                                               0,
                                               gBoardSceneSequenceFrame3Image,
                                               4,
                                               0,
                                               gBoardSceneSequenceFrame4Image,
                                               4,
                                               0,
                                               0,
                                               4,
                                               0};
OamSourceEntry gBoardSceneSequenceFrame3Image[15] = {
    {0x21fc4016, 0x409c}, {0x1f940e4, 0x409c},  {0x1e780ed, 0x409a},  {0x1f700e8, 0x409b},  {0x840e9, 0x409c},
    {0x1300fb, 0x40bb},   {0x31e940e8, 0x40fb}, {0x1200f5, 0x40dc},   {0x11e400fa, 0x40dc}, {0x10118008, 0x40da},
    {0x74012, 0x40fb},    {0x1f50018, 0x409b},  {0x21f30015, 0x40db}, {0x1e88009, 0x40da},  {0x31e60001, 0xffff40bb}};
OamSourceEntry gBoardSceneSequenceFrame4Image[17] = {
    {0x1fc00da, 0x40bc},  {0x40015, 0x40fd},       {0x1dd00fa, 0x40db}, {0x1a00ff, 0x40dc},  {0x1e800de, 0x40db},
    {0x900dd, 0x40bc},    {0x1100df, 0x40dc},      {0x120010, 0x40fd},  {0x1ec0016, 0x40bc}, {0x2016000b, 0x40dc},
    {0x1e000ee, 0x40db},  {0x1a00f2, 0x40dc},      {0x1de0007, 0x40fd}, {0x1f000dc, 0x40bc}, {0x101900e8, 0x40db},
    {0x21f90016, 0x40db}, {0x31e3000f, 0xffff40db}};
