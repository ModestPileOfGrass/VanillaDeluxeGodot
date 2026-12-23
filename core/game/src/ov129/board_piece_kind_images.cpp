#include "main/sub_oam_entries.h"
#include "ov129/board_piece_kind_images.h"
#include "ov129/board_scene.h"
#include "ov129/board_scene_sequence_images.h"
#include "ov129/board_elimination_drop_queue_images.h"
#include "ov129/board_tile_sequence_tables.h"
#include "ov129/board_frame_sequence_entries.h"
#include "ov129/board_placed_cell_marker_images.h"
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

OamSourceEntry gPieceKind0Frame0Image[1] = {{0x81f880e8, 0xffff0010}};
OamSourceEntry gPieceKind1Frame0Image[1] = {{0x81f880e8, 0xffff1010}};
OamSourceEntry gPieceKind1Frame1Image[1] = {{0x81f880e8, 0xffff1012}};
OamSourceEntry gPieceKind2Frame0Image[1] = {{0x81f880e8, 0xffff2010}};
OamSourceEntry gPieceKind0Frame1Image[1] = {{0x81f880e8, 0xffff0012}};
OamSourceEntry gPieceKind2Frame1Image[1] = {{0x81f880e8, 0xffff2012}};
OamSourceEntry gPieceImageKind3Row0Entries[1] = {{0x81f880e8, 0xffff3010}};
OamSourceEntry gPieceImageKind3Row1Entries[1] = {{0x81f880e8, 0xffff3012}};
OamSourceEntry gPieceKind4Frame0Image[1] = {{0x81f880e8, 0xffff6010}};
OamSourceEntry gPieceKind4Frame1Image[1] = {{0x81f880e8, 0xffff6012}};
OamSourceEntry gHintMarkerFrame0Image[1] = {{0x41f800f8, 0xffff20de}};
OamSourceEntry gHintMarkerFrame1Image[1] = {{0x41f800f8, 0xffff40de}};
FrameSequenceRow gPieceImageRowsOfKind3[2] = {gPieceImageKind3Row0Entries, 0xa, 0, gPieceImageKind3Row1Entries, 0xa, 0};
FrameSequenceRow gPieceImageRowsOfKind4[2] = {gPieceKind4Frame0Image, 0xa, 0, gPieceKind4Frame1Image, 0xa, 0};
FrameSequenceRow gHintMarkerImageRows[2] = {gHintMarkerFrame0Image, 0x32, 0, gHintMarkerFrame1Image, 0x32, 0};
FrameSequenceRow gPieceImageRowsOfKind1[2] = {gPieceKind1Frame0Image, 0xa, 0, gPieceKind1Frame1Image, 0xa, 0};
FrameSequenceRow gPieceImageRowsOfKind0[2] = {gPieceKind0Frame0Image, 0xa, 0, gPieceKind0Frame1Image, 0xa, 0};
FrameSequenceRow gPieceImageRowsOfKind2[2] = {gPieceKind2Frame0Image, 0xa, 0, gPieceKind2Frame1Image, 0xa, 0};
FrameSequenceTable gPieceImagesByKind[5] = {gPieceImageRowsOfKind0, 2, gPieceImageRowsOfKind1, 2,
                                            gPieceImageRowsOfKind2, 2, gPieceImageRowsOfKind3, 2,
                                            gPieceImageRowsOfKind4, 2};
