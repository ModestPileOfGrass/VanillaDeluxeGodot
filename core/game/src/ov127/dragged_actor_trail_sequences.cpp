#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/dragged_actor_trail_sequences.h"
#include "ov130/model_render_default_scale.h"
#include "types.h"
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

OamSourceEntry *gDraggedActorSingleEntryPointer = gDraggedActorSingleEntry;
OamSourceEntry gDraggedActorSingleEntry[1] = {{0x1fc00fc, 0xffff509c}};
OamSourceEntry gTrailSequenceTable1Row4OamEntries[1] = {{0x1f84000, 0xffff5088}};
OamSourceEntry gTrailSequenceTable4Row2OamEntries[1] = {{0x11f84000, 0xffff5084}};
OamSourceEntry gTrailSequenceTable1Row2OamEntries[1] = {{0x1f84000, 0xffff5084}};
OamSourceEntry gTrailSequenceTable1Row3OamEntries[1] = {{0x1f84000, 0xffff5086}};
OamSourceEntry gTrailSequence3Row1Entries[1] = {{0x11f80000, 0xffff508b}};
OamSourceEntry gTrailSequenceTable4Row0OamEntries[1] = {{0x11f84000, 0xffff5080}};
OamSourceEntry gTrailSequenceTable4Row1OamEntries[1] = {{0x11f84000, 0xffff5082}};
OamSourceEntry gTrailSequenceTable1Row0OamEntries[1] = {{0x1f84000, 0xffff5080}};
OamSourceEntry gTrailSequenceTable4Row3OamEntries[1] = {{0x11f84000, 0xffff5086}};
OamSourceEntry gTrailSequenceTable4Row4OamEntries[1] = {{0x11f84000, 0xffff5088}};
OamSourceEntry gTrailSequenceTable1Row1OamEntries[1] = {{0x1f84000, 0xffff5082}};
OamSourceEntry gTrailSequence0Row1Entries[1] = {{0x0, 0xffff508b}};
FrameSequenceRow gTrailSequenceTable3Rows[2] = {{NULL, 4, 0}, {gTrailSequence3Row1Entries, 4, 0}};
FrameSequenceRow gTrailSequenceTable0Rows[2] = {{NULL, 4, 0}, {gTrailSequence0Row1Entries, 4, 0}};
FrameSequenceRow gTrailSequenceTable5Rows[2] = {{gTrailSequence3Row1Entries, 4, 0}, {NULL, 4, 0}};
FrameSequenceRow gTrailSequenceTable2Rows[2] = {{gTrailSequence0Row1Entries, 4, 0}, {NULL, 4, 0}};
FrameSequenceTable gTrailSequenceTables[6] = {{gTrailSequenceTable0Rows, 2}, {gTrailSequenceTable1Rows, 5},
                                              {gTrailSequenceTable2Rows, 2}, {gTrailSequenceTable3Rows, 2},
                                              {gTrailSequenceTable4Rows, 5}, {gTrailSequenceTable5Rows, 2}};
FrameSequenceRow gTrailSequenceTable4Rows[5] = {{gTrailSequenceTable4Row0OamEntries, 2, 0},
                                                {gTrailSequenceTable4Row1OamEntries, 1, 0},
                                                {gTrailSequenceTable4Row2OamEntries, 3, 0},
                                                {gTrailSequenceTable4Row3OamEntries, 2, 0},
                                                {gTrailSequenceTable4Row4OamEntries, 2, 0}};
FrameSequenceRow gTrailSequenceTable1Rows[5] = {{gTrailSequenceTable1Row0OamEntries, 2, 0},
                                                {gTrailSequenceTable1Row1OamEntries, 1, 0},
                                                {gTrailSequenceTable1Row2OamEntries, 3, 0},
                                                {gTrailSequenceTable1Row3OamEntries, 2, 0},
                                                {gTrailSequenceTable1Row4OamEntries, 2, 0}};
