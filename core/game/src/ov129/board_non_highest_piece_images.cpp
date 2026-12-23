#include "main/sub_oam_entries.h"
#include "ov129/board_non_highest_piece_images.h"
#include "ov129/multi_grid_scene.h"
#include "types.h"
#include "ov129/board_scene.h"
#include "ov129/board_scene_sequence_images.h"
#include "ov129/board_elimination_drop_queue_images.h"
#include "ov129/board_tile_sequence_tables.h"
#include "ov129/board_frame_sequence_entries.h"
#include "ov129/board_placed_cell_marker_images.h"
#include "ov129/board_piece_kind_images.h"
#include "ov129/board_hint_marker_image.h"
#include "ov129/board_queue_piece_images_by_kind.h"

FrameSequenceTable gNonHighestPieceImage = {gNonHighestPieceImageRows, 6};
OamSourceEntry gNonHighestPieceImageRow0Entries[1] = {{0x41f800f8, 0xffff4056}};
OamSourceEntry gNonHighestPieceImageRow2Entries[1] = {{0x81f000f0, 0xffff401c}};
OamSourceEntry gNonHighestPieceImageRow1Entries[4] = {
    {0x41f000f0, 0x4058}, {0x500000f0, 0x4058}, {0x61f00000, 0x4058}, {0x70000000, 0xffff4058}};
FrameSequenceRow gNonHighestPieceImageRows[6] = {gNonHighestPieceImageRow0Entries,
                                                 4,
                                                 0,
                                                 gNonHighestPieceImageRow1Entries,
                                                 4,
                                                 0,
                                                 gNonHighestPieceImageRow2Entries,
                                                 4,
                                                 0,
                                                 gNonHighestPieceImageRow3Entries,
                                                 4,
                                                 0,
                                                 gNonHighestPieceImageRow4Entries,
                                                 4,
                                                 0,
                                                 0,
                                                 4,
                                                 0};
OamSourceEntry gNonHighestPieceImageRow3Entries[15] = {
    {0x21fa4013, 0x409c}, {0x1fc40e7, 0x409c},  {0x1ec80ee, 0x409a},  {0x1f800e8, 0x409b},  {0x640ed, 0x409c},
    {0x1100fc, 0x40bb},   {0x31ed40eb, 0x40fb}, {0xf00f6, 0x40dc},    {0x11ea00fa, 0x40dc}, {0x100e8004, 0x40da},
    {0x3400e, 0x40fb},    {0x1f60017, 0x409b},  {0x21f60010, 0x40db}, {0x1ec8007, 0x40da},  {0x31e90001, 0xffff40bb}};
OamSourceEntry gNonHighestPieceImageRow4Entries[17] = {
    {0x1ff00e6, 0x40bc},  {0x16, 0x40fd},          {0x1e400fe, 0x40db}, {0x150002, 0x40dc},  {0x1ee00ea, 0x40db},
    {0x900e8, 0x40bc},    {0xf00ed, 0x40dc},       {0xb0012, 0x40fd},   {0x1ef0014, 0x40bc}, {0x20100009, 0x40dc},
    {0x1e700f3, 0x40db},  {0x1500f9, 0x40dc},      {0x1e40005, 0x40fd}, {0x1f500e7, 0x40bc}, {0x101200f4, 0x40db},
    {0x21f80016, 0x40db}, {0x31e8000c, 0xffff40db}};
