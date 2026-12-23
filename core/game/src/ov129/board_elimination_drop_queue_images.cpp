#include "main/sub_oam_entries.h"
#include "ov129/board_queue_kind_elimination_drop_frame_images.h"
#include "ov129/board_elimination_drop_queue_images.h"
#include "ov129/board_scene.h"
#include "ov129/board_scene_sequence_images.h"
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

FrameSequenceTable gEliminationDropImage = {gEliminationDropRows, 8};
OamSourceEntry gQueueKind0Frame5Image[5] = {
    {0x41fc00ea, 0x404e}, {0x400700f1, 0x6}, {0x81ee00ed, 0x0}, {0x41f00006, 0xc}, {0x41ff00fe, 0xffff000e}};
OamSourceEntry gQueueKind0Frame6Image[5] = {
    {0x41fc00e9, 0x404e}, {0x400700f1, 0x44}, {0x81ee00ec, 0x0}, {0x41f20004, 0x48}, {0x41fe00ff, 0xffff004a}};
OamSourceEntry gQueueKind1Frame0Image[5] = {
    {0x400600f1, 0x1004}, {0x41fc00e9, 0x404e}, {0x81ee00ec, 0x1000}, {0x41fc0000, 0x100a}, {0x41ed00fe, 0xffff1008}};
OamSourceEntry gQueueKind0Frame1Image[5] = {
    {0x41fc00ea, 0x404e}, {0x400700f1, 0x6}, {0x81ee00ed, 0x0}, {0x41ff0001, 0xe}, {0x41ef0001, 0xffff000c}};
FrameSequenceRow gQueuePieceImagesByKind3[8] = {gQueueKind3Frame0Image, 4, 0, gQueueKind3Frame1Image, 4, 0,
                                                gQueueKind3Frame2Image, 4, 0, gQueueKind3SharedImage, 4, 0,
                                                gQueueKind3Frame4Image, 4, 0, gQueueKind3Frame5Image, 4, 0,
                                                gQueueKind3Frame6Image, 4, 0, gQueueKind3SharedImage, 4, 0};
FrameSequenceRow gEliminationDropRows[8] = {gEliminationDropFrame0Image, 4, 0, gEliminationDropFrame1Image, 4, 0,
                                            gEliminationDropFrame2Image, 4, 0, gEliminationDropSharedImage, 4, 0,
                                            gEliminationDropFrame4Image, 4, 0, gEliminationDropFrame5Image, 4, 0,
                                            gEliminationDropFrame6Image, 4, 0, gEliminationDropSharedImage, 4, 0};
FrameSequenceRow gQueuePieceImagesByKind2[8] = {gQueueKind2Frame0Image, 4, 0, gQueueKind2Frame1Image, 4, 0,
                                                gQueueKind2Frame2Image, 4, 0, gQueueKind2SharedImage, 4, 0,
                                                gQueueKind2Frame4Image, 4, 0, gQueueKind2Frame5Image, 4, 0,
                                                gQueueKind2Frame6Image, 4, 0, gQueueKind2SharedImage, 4, 0};
FrameSequenceRow gQueuePieceImagesByKind0[8] = {gQueueKind0Frame0Image, 4, 0, gQueueKind0Frame1Image, 4, 0,
                                                gQueueKind0Frame2Image, 4, 0, gQueueKind0SharedImage, 4, 0,
                                                gQueueKind0Frame4Image, 4, 0, gQueueKind0Frame5Image, 4, 0,
                                                gQueueKind0Frame6Image, 4, 0, gQueueKind0SharedImage, 4, 0};
FrameSequenceRow gQueuePieceImagesByKind1[8] = {gQueueKind1Frame0Image, 4, 0, gQueueKind1Frame1Image, 4, 0,
                                                gQueueKind1Frame2Image, 4, 0, gQueueKind1SharedImage, 4, 0,
                                                gQueueKind1Frame4Image, 4, 0, gQueueKind1Frame5Image, 4, 0,
                                                gQueueKind1Frame6Image, 4, 0, gQueueKind1SharedImage, 4, 0};
