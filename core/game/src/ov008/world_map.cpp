#include "coop.h"  // PORT: coop
#include "ov008/world_map.h"
#include "main/save_blocks.h"
#include "ov008/common.h"
#include "main/kind_overlays.h"
#include "types.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "ov054/world_map_oam_entries.h"
#include "main/file_slot.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_3/sound_request_state_and_build_time_text.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "main/screen_transition.h"
#include "main/file_slot_loading.h"
#include "main/sound_requests.h"
#include "main/text_reader_and_canvas.h"
#include "texture_vram_key_and_range_save.h"
#include "main/rect_records.h"
#include "main/emitter_managers.h"
#include "ov000/reactive_object.h"
#include "ov000/tile_map_view_ov000.h"
#include "fixed12.h"
#include "ov008/world_map_scene.h"
#include "ov008/world_select_camera.h"
#include "ov008/world_select_ring.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "main/sub_screen_animation.h"
#include "main/second_startup_screen.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov008/world_map_camera.h"
#include "matrix_4x3_basic_2.h"
#include "heap_block_free_and_resize.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "model_material_set.h"
#include "formatted_text_to_buffer.h"
#include "flush_memcmp_raise_and_string_copy.h"
#include "main/input_repeat.h"
#include "ov000/camera_process.h"
#include "main/sound_ids.h"

enum {
    HANDLER_NOP_ENTER_SCROLL_VIEW,
    HANDLER_NOP_ENTER_APPROACH_CURSOR,
    HANDLER_ENTER_BRIDGE,
    HANDLER_ADVANCE_APPROACH_CURSOR,
    HANDLER_ENTER_REMOVE_KINOKO,
    HANDLER_ENTER_SCRIPTED_TRAVEL_TIMER,
    HANDLER_ENTER_REMOVE_DRAGON,
    HANDLER_ENTER_SCRIPTED_CURSOR,
    HANDLER_ADVANCE_INPUT,
    HANDLER_ADVANCE_REQUIREMENT_MESSAGE,
    HANDLER_ADVANCE_LEAVE_TIMER,
    HANDLER_ADVANCE_TRAVEL2,
    HANDLER_ADVANCE_TRAVEL,
    HANDLER_ADVANCE_SCRIPTED_TRAVEL,
    HANDLER_ENTER_APPEAR_KINOKO,
    HANDLER_ADVANCE_SCRIPTED_CURSOR,
    HANDLER_ENTER_REQUIREMENT_MESSAGE,
    HANDLER_ADVANCE_SCRIPTED_TRAVEL_TIMER,
    HANDLER_ADVANCE_REVEAL_PATHS,
    HANDLER_ADVANCE_REMOVE_KINOKO,
    HANDLER_ADVANCE_REMOVE_ROAMING,
    HANDLER_ADVANCE_REMOVE_DRAGON,
    HANDLER_ADVANCE_SCROLL_VIEW,
};

s32 gKinokoFileColumns[4] = {15, 13, 12, 14};
s32 gCharacterScaleByPower[7] = {0x1000, 0x1800, 0x1800, 0x8000, 0xa00, 0x1800, 0x1800};
s32 gCurveYValues[36] = {0,     0x10f, 0x236,  0x36f,  0x4b7,  0x607,  0x760,  0x8b8,  0xa0e,  0xb5c,  0xca0,  0xdd3,
                         0xef2, 0xff9, 0x10e3, 0x11ac, 0x1250, 0x12cc, 0x1319, 0x1332, 0x12b2, 0x1182, 0x1016, 0xee5,
                         0xe65, 0xebb, 0xf87,  0x1078, 0x1144, 0x119a, 0x117b, 0x1131, 0x10cb, 0x105e, 0x1000, -1};
s32 gObjectKindsByWorld[8][2] = {{-1, -1}, {15, -1}, {-1, -1}, {8, -1}, {0x10, -1}, {-1, -1}, {-1, -1}, {0x12, 7}};
u32 gKinokoEmitterKinds[3][3] = {{0x1b, 0x1c, 0}, {0x17, 0x18, 0}, {10, 11, 0}};
u32 gExitDirectionBits[4] = {0x80, 0x10, 0x40, 0x20};
ProcessKindRecord gWorldMapRecord = {{CreateWorldMap, 0x13f, 0x125}, 0};
s32 gMapEmitterKindByWorld[8] = {-1, -1, -1, 9, 0x11, -1, -1, 0x13};
u32 gOnGroundObjectKinds[2] = {0x15, 0x16};
s32 gFacingAxes[4][9] = {{0x1000, 0, 0, 0, 0x1000, 0, 0, 0, 0x1000},
                         {0, 0, -0x1000, 0, 0x1000, 0, 0x1000, 0, 0},
                         {-0x1000, 0, 0, 0, 0x1000, 0, 0, 0, -0x1000},
                         {0, 0, 0x1000, 0, 0x1000, 0, -0x1000, 0, 0}};
u32 gBuildingEmitterKinds[4] = {0x14, 0x14, 12, 12};
s32 gCurveHorizontalValues[36] = {0,     0xc2,   0x194,  0x271,  0x356,  0x445,  0x539,  0x631,  0x72b,
                                  0x825, 0x91d,  0xa12,  0xb00,  0xbe5,  0xcc2,  0xd94,  0xe56,  0xf0b,
                                  0xfac, 0x103a, 0x10b3, 0x1115, 0x115d, 0x1189, 0x119a, 0x1144, 0x1078,
                                  0xf87, 0xebb,  0xe65,  0xe84,  0xece,  0xf34,  0xfa1,  0x1000, -1};
const u8 gBridgeBlockedNodes[8] = {7, 8, 9, 10, 11};
u32 gBridgeEmitterKinds[8] = {0x1d, 0x1e, 0x1f, 0x20, 0x21, 0x22, 0x23, 0x24};
u32 gFixedObjectKinds[3] = {4, 5, 6};
u32 gAnimationFrameSoundByWorld[8] = {0x12, 0x14, 0x12, 0x12, 0x15, 0x12, 0x12, 0x12};
s32 gKinokoRemoveScales[11] = {0x1000, 0x1200, 0x1199, 0xa00, 0, 0, 0, 0, 0, 0, -1};
u32 gInAirEmitterKinds[2] = {0xd, 0xe};
const u8 gPathRevealAlphas[16] = {8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 0, 0, 0, 0};
Vector gFixedObjectPositions[2] = {
    Vector(0x40c000, 0x8000, 0xc000),
    Vector(0x434000, 0x8000, 0xc000),
};
const u8 *gMaterialNames[2][2] = {{(const u8 *) "mat_move00", (const u8 *) "mat_move0A"},
                                  {(const u8 *) "mat_move010", (const u8 *) "mat_move0B"}};
WorldMapFn gWorldMapStateEnterFuncs[] = {
    &WorldMap::EnterInput,
    &WorldMap::EnterLeaveTimer,
    &WorldMap::EnterTravel,
    &WorldMap::EnterTravel,
    &WorldMap::EnterScriptedTravel,
    &WorldMap::EnterBuildingEntry,
    &WorldMap::EnterNodeOpen,
    &WorldMap::EnterRoamingMove,
    &WorldMap::EnterRemoveRoaming,
    &WorldMap::EnterRevealPaths,
    WorldMap::HandlerFor(HANDLER_ENTER_REMOVE_KINOKO),
    WorldMap::HandlerFor(HANDLER_ENTER_APPEAR_KINOKO),
    WorldMap::HandlerFor(HANDLER_NOP_ENTER_SCROLL_VIEW),
    WorldMap::HandlerFor(HANDLER_NOP_ENTER_APPROACH_CURSOR),
    WorldMap::HandlerFor(HANDLER_ENTER_SCRIPTED_CURSOR),
    WorldMap::HandlerFor(HANDLER_ENTER_SCRIPTED_TRAVEL_TIMER),
    WorldMap::HandlerFor(HANDLER_ENTER_REMOVE_DRAGON),
    WorldMap::HandlerFor(HANDLER_ENTER_REQUIREMENT_MESSAGE),
    WorldMap::HandlerFor(HANDLER_ENTER_BRIDGE),
    &WorldMap::EnterBlinkFanfareAndPulseScale,
};
inline WorldMapFn WorldMap::HandlerFor(s32 use) {
    return use == HANDLER_ADVANCE_SCROLL_VIEW             ? &WorldMap::AdvanceScrollView
           : use == HANDLER_ADVANCE_REMOVE_DRAGON         ? &WorldMap::AdvanceRemoveDragon
           : use == HANDLER_ADVANCE_REMOVE_ROAMING        ? &WorldMap::AdvanceRemoveRoaming
           : use == HANDLER_ADVANCE_REMOVE_KINOKO         ? &WorldMap::AdvanceRemoveKinoko
           : use == HANDLER_ADVANCE_REVEAL_PATHS          ? &WorldMap::AdvanceRevealPaths
           : use == HANDLER_ADVANCE_SCRIPTED_TRAVEL_TIMER ? &WorldMap::AdvanceScriptedTravelTimer
           : use == HANDLER_ENTER_REQUIREMENT_MESSAGE     ? &WorldMap::EnterRequirementMessage
           : use == HANDLER_ADVANCE_SCRIPTED_CURSOR       ? &WorldMap::AdvanceScriptedCursor
           : use == HANDLER_ENTER_APPEAR_KINOKO           ? &WorldMap::EnterAppearKinoko
           : use == HANDLER_ADVANCE_SCRIPTED_TRAVEL       ? &WorldMap::AdvanceScriptedTravel
           : use == HANDLER_ADVANCE_TRAVEL                ? &WorldMap::AdvanceTravel
           : use == HANDLER_ADVANCE_TRAVEL2               ? &WorldMap::AdvanceTravel
           : use == HANDLER_ADVANCE_LEAVE_TIMER           ? &WorldMap::AdvanceLeaveTimer
           : use == HANDLER_ADVANCE_REQUIREMENT_MESSAGE   ? &WorldMap::AdvanceRequirementMessage
           : use == HANDLER_ADVANCE_INPUT                 ? &WorldMap::AdvanceInput
           : use == HANDLER_ENTER_SCRIPTED_CURSOR         ? &WorldMap::EnterScriptedCursor
           : use == HANDLER_ENTER_REMOVE_DRAGON           ? &WorldMap::EnterRemoveDragon
           : use == HANDLER_ENTER_SCRIPTED_TRAVEL_TIMER   ? &WorldMap::EnterScriptedTravelTimer
           : use == HANDLER_ENTER_REMOVE_KINOKO           ? &WorldMap::EnterRemoveKinoko
           : use == HANDLER_ADVANCE_APPROACH_CURSOR       ? &WorldMap::AdvanceApproachCursor
           : use == HANDLER_ENTER_BRIDGE                  ? &WorldMap::EnterBridge
           : use == HANDLER_NOP_ENTER_SCROLL_VIEW         ? &WorldMap::NopEnterScrollView
                                                          : &WorldMap::NopEnterApproachCursor;
}
WorldMapFn gWorldMapStateAdvanceFuncs[] = {
    WorldMap::HandlerFor(HANDLER_ADVANCE_INPUT),
    WorldMap::HandlerFor(HANDLER_ADVANCE_LEAVE_TIMER),
    WorldMap::HandlerFor(HANDLER_ADVANCE_TRAVEL2),
    WorldMap::HandlerFor(HANDLER_ADVANCE_TRAVEL),
    WorldMap::HandlerFor(HANDLER_ADVANCE_SCRIPTED_TRAVEL),
    &WorldMap::AdvanceBuildingEntry,
    &WorldMap::AdvanceNodeOpen,
    &WorldMap::AdvanceRoamingMove,
    WorldMap::HandlerFor(HANDLER_ADVANCE_REMOVE_ROAMING),
    WorldMap::HandlerFor(HANDLER_ADVANCE_REVEAL_PATHS),
    WorldMap::HandlerFor(HANDLER_ADVANCE_REMOVE_KINOKO),
    &WorldMap::AdvanceAppearKinoko,
    WorldMap::HandlerFor(HANDLER_ADVANCE_SCROLL_VIEW),
    WorldMap::HandlerFor(HANDLER_ADVANCE_APPROACH_CURSOR),
    WorldMap::HandlerFor(HANDLER_ADVANCE_SCRIPTED_CURSOR),
    WorldMap::HandlerFor(HANDLER_ADVANCE_SCRIPTED_TRAVEL_TIMER),
    WorldMap::HandlerFor(HANDLER_ADVANCE_REMOVE_DRAGON),
    WorldMap::HandlerFor(HANDLER_ADVANCE_REQUIREMENT_MESSAGE),
    &WorldMap::AdvanceBridge,
    &WorldMap::AdvanceBlinkFanfareAndPulseScale,
};
Process *CreateWorldMap(void) {
    return new WorldMap();
}

BOOL WorldMapNodeExit::IsDestinationNodeBitsMatching() {
    u16 nodeBits = gCurrentNodes[mDestinationNodeIndex].mBits;
    if ((u16) (nodeBits & WORLD_MAP_NODE_BIT_DRAWS_MAP_POINT) == 0) {
        return FALSE;
    }
    if ((u16) (nodeBits & WORLD_MAP_NODE_BIT_HAS_COURSE_BITS) == 0) {
        return FALSE;
    }
    if ((u16) (nodeBits & WORLD_MAP_NODE_BIT_SECOND_SCRIPT) != 0 ||
        (u16) (nodeBits & WORLD_MAP_NODE_BIT_FOURTH_SCRIPT) != 0) {
        return FALSE;
    }
    return TRUE;
}

BOOL WorldMapNodeExit::IsExitAndPathBitsMatching() {
    if ((mExitBits & WORLD_MAP_EXIT_BIT_NOT_RANDOM_CHOICE) != 0) {
        return FALSE;
    }
    if ((u8) (gSaveCache.mSecondEntryFlags.mFlagsByEntry[gSaveCache.mWorldIndex][mPathIndex] & 0x40) == 0) {
        if ((u8) (gCurrentPaths[mPathIndex].mBits & WORLD_MAP_PATH_BIT_ZERO_ALPHA) != 0) {
            return FALSE;
        }
    }
    return TRUE;
}

BOOL IsNodeOfOtherRoaming(s32 node, s32 roamingIndex, s32 *roamingNodes) {
    s32 index;

    for (index = 0; index < 2; index++) {
        if (index != roamingIndex) {
            if (node == roamingNodes[index]) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

s32 ComputeExitTableIndex(s32 roamingIndex, s32 recordedExitIndex, s32 pairIndex) {
    return pairIndex + (roamingIndex * 12 + recordedExitIndex) * 2;
}

void WriteRoamingExit(u8 *exitIndices, s32 roamingIndex, s32 recordedExitIndex, u8 *exitTable, u8 *recordedExitNodes,
                      s32 *roamingNodes, s32 avoidOtherRoaming) {
    s32 node;
    s32 pairIndex;

    node = recordedExitNodes[recordedExitIndex];
    if (node == 0xff) {
        return;
    }
    if (avoidOtherRoaming != 0) {
        if (IsNodeOfOtherRoaming(node, roamingIndex, roamingNodes) != 0) {
            return;
        }
    }
    for (pairIndex = 0; pairIndex < 2; pairIndex++) {
        exitIndices[pairIndex] = exitTable[ComputeExitTableIndex(roamingIndex, recordedExitIndex, pairIndex)];
    }
    roamingNodes[roamingIndex] = node;
}

void PickRandomRoamingExit(u8 *exitIndices, s32 roamingIndex, u8 *exitTable, u8 *recordedExitNodes, s32 *roamingNodes,
                           s32 avoidOtherRoaming) {
    s32 filterIndex;
    s32 count;
    s32 countIndex;
    s32 exitsToSkip;
    s32 scanIndex;

    if (avoidOtherRoaming != 0) {
        for (filterIndex = 0; filterIndex < 12; filterIndex++) {
            if (recordedExitNodes[filterIndex] != 0xff) {
                if (IsNodeOfOtherRoaming(recordedExitNodes[filterIndex], roamingIndex, roamingNodes) != 0) {
                    recordedExitNodes[filterIndex] = 0xff;
                }
            }
        }
    }
    count = 0;
    for (countIndex = 0; countIndex < 12; countIndex++) {
        if (recordedExitNodes[countIndex] != 0xff) {
            count++;
        }
    }
    if (count == 0) {
        return;
    }
    exitsToSkip = (count * (AdvanceRandomAndSetCaller() & 0x7fff)) >> 15;
    for (scanIndex = 0; scanIndex < 12; scanIndex++) {
        if (recordedExitNodes[scanIndex] != 0xff) {
            if (exitsToSkip > 0) {
                exitsToSkip--;
            } else {
                WriteRoamingExit(exitIndices, roamingIndex, scanIndex, exitTable, recordedExitNodes, roamingNodes, 0);
                return;
            }
        }
    }
}

void WorldMap::PickRoamingExits() {
    WorldMapNodeExit *exitRecord;
    s32 worldIndex;
    s32 roamingNode;
    s32 secondPairIndex;
    s32 savedNodes[2];
    s32 roamingNodes[2];
    s32 recordedExitCounts[2];
    u8 exitTable[48];
    u8 recordedExitNodes[2][12];
    s32 i;
    u8 *tableCursor;
    s32 nodeIndex;
    s32 exitIndex;
    s32 roamingIndex;
    gWorldMapFlags = gWorldMapFlags | 0x40;
    worldIndex = gSaveCache.mWorldIndex;
    tableCursor = exitTable;
    for (i = 0; i < 2; i++) {
        for (nodeIndex = 0; nodeIndex < 12; nodeIndex++) {
            for (exitIndex = 0; exitIndex < 2; exitIndex++) {
                *(tableCursor++) = 0xff;
            }

            recordedExitNodes[i][nodeIndex] = 0xff;
        }

        for (nodeIndex = 0; nodeIndex < 2; nodeIndex++) {
            mRoamingExitIndices[i][nodeIndex] = 0xff;
        }

        recordedExitCounts[i] = 0;
    }

    secondPairIndex = 1;
    for (i = 0; i < 2; i++) {
        savedNodes[i] = gSaveCache.mRoamingEntries.mEntries[worldIndex][i][0];
        s32 savedNode = savedNodes[i];
        roamingNodes[i] = savedNode;
        roamingNode = savedNode;
        if (roamingNode != 0xff) {
            exitRecord = gCurrentNodes[roamingNode].mRecords;
            nodeIndex = 0;
            for (exitIndex = 0; exitIndex < 4; exitRecord++, exitIndex++) {
                if (exitRecord->mDestinationNodeIndex == WORLD_MAP_NODE_EXIT_LIST_END) {
                    break;
                }
                if (exitRecord->IsExitAndPathBitsMatching() != 0) {
                    if (exitRecord->IsDestinationNodeBitsMatching() != 0) {
                        exitTable[ComputeExitTableIndex(i, nodeIndex, 0)] = exitIndex;
                        recordedExitNodes[i][nodeIndex] = exitRecord->mDestinationNodeIndex;
                        nodeIndex++;
                    } else {
                        WorldMapNodeExit *destinationExit = gCurrentNodes[exitRecord->mDestinationNodeIndex].mRecords;
                        s32 destinationRecordIndex;
                        for (destinationRecordIndex = 0; destinationRecordIndex < 4;
                             destinationExit++, destinationRecordIndex++) {
                            if (destinationExit->mDestinationNodeIndex == WORLD_MAP_NODE_EXIT_LIST_END) {
                                break;
                            }
                            if (destinationExit->IsExitAndPathBitsMatching() != 0 &&
                                destinationExit->IsDestinationNodeBitsMatching() != 0 &&
                                destinationExit->mDestinationNodeIndex != roamingNode) {
                                exitTable[ComputeExitTableIndex(i, nodeIndex, 0)] = exitIndex;
                                exitTable[ComputeExitTableIndex(i, nodeIndex, secondPairIndex)] =
                                    destinationRecordIndex;
                                recordedExitNodes[i][nodeIndex] = destinationExit->mDestinationNodeIndex;
                                nodeIndex++;
                            }
                        }
                    }
                }
            }

            recordedExitCounts[i] = nodeIndex;
        }
    }

    if (recordedExitCounts[0] == 0 || recordedExitCounts[1] == 0) {
        roamingIndex = -1;
        for (i = 0; i < 2; i++) {
            if (recordedExitCounts[i] > 0) {
                roamingIndex = i;
                break;
            }
        }

        if (roamingIndex == -1) {
            return;
        }
        PickRandomRoamingExit(mRoamingExitIndices[roamingIndex], roamingIndex, exitTable,
                              recordedExitNodes[roamingIndex], roamingNodes, 1);
        return;
    }
    if (recordedExitCounts[0] == 1 && recordedExitCounts[1] == 1) {
        for (i = 0; i < 2; i++) {
            WriteRoamingExit(mRoamingExitIndices[i], i, 0, exitTable, recordedExitNodes[i], roamingNodes, i != 0);
        }

        return;
    }
    if (recordedExitCounts[0] == 1 || recordedExitCounts[1] == 1) {
        roamingIndex = -1;
        for (i = 0; i < 2; i++) {
            if (recordedExitCounts[i] == 1) {
                roamingIndex = i;
                break;
            }
        }

        WriteRoamingExit(mRoamingExitIndices[roamingIndex], roamingIndex, 0, exitTable, recordedExitNodes[roamingIndex],
                         roamingNodes, 0);
        roamingIndex = roamingIndex == 0;
        PickRandomRoamingExit(mRoamingExitIndices[roamingIndex], roamingIndex, exitTable,
                              recordedExitNodes[roamingIndex], roamingNodes, 1);
        return;
    }
    for (i = 0; i < 2; i++) {
        PickRandomRoamingExit(mRoamingExitIndices[i], i, exitTable, recordedExitNodes[i], roamingNodes, i != 0);
    }
}

BOOL IsExitDestinationEligible(s32 worldIndex, WorldMapNodeExit *worldMapNodeExit) {
    if (GetEntryBits(worldIndex, worldMapNodeExit->mDestinationNodeIndex, 8) == 0) {
        return TRUE;
    }
    if (GetEntryBits(worldIndex, worldMapNodeExit->mDestinationNodeIndex, 1) == 0) {
        return FALSE;
    }
    if (GetEntryBits(worldIndex, worldMapNodeExit->mDestinationNodeIndex, 4) != 0 ||
        GetEntryBits(worldIndex, worldMapNodeExit->mDestinationNodeIndex, 64) != 0) {
        return FALSE;
    }
    return TRUE;
}

BOOL IsExitEligibleForRandomChoice(s32 worldIndex, WorldMapNodeExit *worldMapNodeExit) {
    if ((worldMapNodeExit->mExitBits & WORLD_MAP_EXIT_BIT_NOT_RANDOM_CHOICE) != 0) {
        return FALSE;
    }
    if ((u8) (gSaveCache.mSecondEntryFlags.mFlagsByEntry[worldIndex][worldMapNodeExit->mPathIndex] & 0x40) == 0) {
        if (GetPathBits(worldIndex, worldMapNodeExit->mPathIndex, 1) != 0) {
            return FALSE;
        }
    }
    return IsExitDestinationEligible(worldIndex, worldMapNodeExit);
}

BOOL IsEntryEligibleForRandomChoice(s32 currentWorldIndex, s32 worldIndex, s32 entryIndex) {
    if (GetEntryBits(worldIndex, entryIndex, 1) == 0 || GetEntryBits(worldIndex, entryIndex, 4) != 0 ||
        GetEntryBits(worldIndex, entryIndex, 64) != 0) {
        return FALSE;
    }
    if (worldIndex == 7 && (u8) (gSaveCache.mFirstEntryFlags.mFlagsByEntry[worldIndex][6] & 0x80) == 0) {
        for (const u8 *blockedNode = gBridgeBlockedNodes; blockedNode < gBridgeBlockedNodes + 5; blockedNode++) {
            if (*blockedNode == entryIndex) {
                return FALSE;
            }
        }
    }
    BOOL isRoamingEntry = FALSE;
    for (s32 roamingIndex = 0; roamingIndex < 2; roamingIndex++) {
        if (entryIndex == gSaveCache.mRoamingEntries.mEntries[worldIndex][roamingIndex][0]) {
            isRoamingEntry = TRUE;
            break;
        }
    }
    if (isRoamingEntry != 0) {
        return FALSE;
    }
    if (currentWorldIndex == worldIndex) {
        s32 distance = (gCurrentNodePositionsAndReveals[entryIndex].mPosX << 12) - gClampedCameraHorizontal;
        if (distance < 0) {
            distance = -distance;
        }
        if (distance < 0xc0000) {
            return FALSE;
        }
    }
    WorldMapNodeExit *records = GetEntryRecords(worldIndex, entryIndex);
    s32 acceptedRecordCount = 0;
    for (u32 recordIndex = 0; recordIndex < 4; recordIndex++, records++) {
        if (records->mDestinationNodeIndex == WORLD_MAP_NODE_EXIT_LIST_END) {
            break;
        }
        if (IsExitEligibleForRandomChoice(worldIndex, records) != 0) {
            acceptedRecordCount++;
        }
    }
    if (acceptedRecordCount == 0) {
        return FALSE;
    }
    return TRUE;
}

u8 ComputeRandomChoice(void) {
    u8 worldIndex = gSaveCache.mWorldIndex;
    u8 prevWorldIndex = gSaveCache.mPrevWorldIndex;
    s32 nodeCount = GetWorldNodeCount(prevWorldIndex);
    u32 eligibleMask = 0;
    u32 eligibleCount = 0;
    u32 entryIndex = 0;
    for (; entryIndex < nodeCount; entryIndex++) {
        if (IsEntryEligibleForRandomChoice(worldIndex, (s64) prevWorldIndex, entryIndex) != 0) {
            eligibleMask = eligibleMask | 1 << entryIndex;
            eligibleCount++;
        }
    }

    if (eligibleCount != 0) {
        u32 pickIndex = eligibleCount * (AdvanceRandomAndSetCaller() & 0x7fff) >> 15;
        u32 eligibleSeen = 0;
        for (u32 bitIndex = 0; bitIndex < nodeCount; bitIndex++) {
            if ((eligibleMask >> bitIndex & 1) != 0) {
                if (pickIndex == eligibleSeen) {
                    return bitIndex;
                }
                eligibleSeen++;
            }
        }
    }
    return 0xff;
}

u8 WorldMap::ComputeRandomChoiceWrapper() {
    return ComputeRandomChoice();
}

WorldMap::WorldMap() {}

WorldMap::~WorldMap() {}

s32 WorldMap::TryInitOnCreate() {
    s32 worldIndex;
    u8 courseIndex;
    s32 i;
    s32 j;
    s32 prevWorldIndex;
    u8 nodeIndex;
    s32 roamingRowIndex;
    s32 kinokoNodeOrCounter;
    u8 nameBuffer[16];
    worldIndex = gSaveCache.mWorldIndex;
    if (TryCreateFittedHeap(0, gProcessHeap) == 0) {
        return 0;
    }
    courseIndex = gSaveCache.mCourseIndex;
    mDestinationNode = courseIndex;
    mPos.x = 0;
    mPos.y = 0;
    mPos.z = 0;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = 0;
    mRotation.mAngleZ = 0;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mUnk_20e0 = 1;
    mScrollApproachSpeed.x = 0x4400;
    mScrollApproachSpeed.y = 0x200;
    mScrollApproachSpeed.z = 0x10000;
    mApproachSpeed.x = 0x200;
    mApproachSpeed.y = 0x8000;
    mApproachSpeed.z = 0x1000;
    mWindowScaleAndAlpha.x = 400;
    mWindowScaleAndAlpha.y = 400;
    mWindowScaleAndAlpha.z = 288;
    mIsPathRevealPending = 0;
    mIsKinokoRemovePending = 0;
    mIsKinokoAppearPending = 0;
    mHasPendingMessage = 0;
    gCameraHorizontal = 0;
    mCameraDepth = 0;
    for (i = 0; i < 2; i++) {
        mObjectIds[i] = 0;
        mObjectKinds[i] = gObjectKindsByWorld[worldIndex][i];
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 3; j++) {
            mFixedObjectIds[i][j] = 0;
        }
    }
    mFacingIndex = 0;
    mIsMusicPending = 1;
    mUnk_22f5 = 0;
    mIsTreeAnimationPaused = 0;
    mUnk_2224 = 0;
    mUnk_22f7 = 0;
    mScrollIndicatorFlags = 0;
    mScrollIndicatorOffset.mX = 0x1000;
    mScrollIndicatorOffset.mY = 0x1000;
    mScrollIndicatorAngle = 0;
    mIsScriptedTravelPending = 0;
    if ((u16) (gCurrentNodes[gSaveCache.mCourseIndex].mBits & WORLD_MAP_NODE_BITS_ANY_SCRIPT) != 0 &&
        (gWorldMapFlags & 0x80) != 0) {
        mIsScriptedTravelPending = 1;
        gIsCharacterModelDrawn = 0;
        u16 nodeBits = gCurrentNodes[gSaveCache.mCourseIndex].mBits;
        if ((u16) (nodeBits & WORLD_MAP_NODE_BIT_FIRST_SCRIPT) != 0) {
            mScriptIndex = 1;
        } else if ((u16) (nodeBits & WORLD_MAP_NODE_BIT_SECOND_SCRIPT) != 0) {
            mScriptIndex = 2;
        } else if ((u16) (nodeBits & WORLD_MAP_NODE_BIT_THIRD_SCRIPT) != 0) {
            mScriptIndex = 3;
        } else if ((u16) (nodeBits & WORLD_MAP_NODE_BIT_FOURTH_SCRIPT) != 0) {
            mScriptIndex = 4;
        }
    }
    if (gMapEmitterKindByWorld[worldIndex] != -1) {
        CreateEmitterAt(gMapEmitterKindByWorld[worldIndex], &mPos);
    }
    if ((gSceneStateFlags & 0x10) != 0) {
        mHasPendingMessage = 4;
    }
    NNS_G3dMdlSetMdlPolygonIDAll(mWindowNsbmd.mModelResource, 14);
    if (mMapNsbtpFileId != 0) {
        mMapNsbtp.StartAnimation(0, 0, 0x1000, 0);
    }
    mMapNsbmdPtr = &mMapNsbmd;
    NNS_G3dMdlSetMdlPolygonIDAll(mMapNsbmd.mModelResource, 3);
    mPathPolygonIds[0] = 3;
    mPathPolygonIds[1] = 4;
    mPathPolygonIds[2] = 3;
    mPathPolygonIds[3] = 3;
    mMapNsbmd.mRenderObject.mPtrUser = this;
    mMapNsbmd.SetRenderObjectCallback(ApplyPathAlphaAndPolygonIdWrapper, NULL, 4, 1);
    mCharacterIndex = gCharacterIndex;
    mCharacterModels[mCharacterIndex].StartAnimation(0, 0);
    s32 characterScale = gCharacterScaleByPower[GetSlotPower(0)];
    mCharacterScale.x = characterScale;
    mCharacterScale.y = characterScale;
    mCharacterScale.z = characterScale;
    mIsTiny = 0;
    if (GetSlotPower(0) == 4) {
        mIsTiny = 1;
    }
    mPlayerCursorNsbmdAndMoveNsbca.StartAnimation(
        gCurrentPaths[gCurrentNodes[gSaveCache.mCourseIndex].mRecords->mPathIndex].mAnimationIndex, 0x40000000, 0x1000,
        0);
    mPlayerCursorNsbmdAndMoveNsbca.mRenderObject.mFlag |= 4;
    mCursorReversed = 0;
    mCursorFrame = 0;
    if ((gCurrentNodes[gSaveCache.mCourseIndex].mRecords->mExitBits & WORLD_MAP_EXIT_BIT_CURSOR_REVERSED) != 0) {
        mCursorFrame = mPlayerCursorNsbmdAndMoveNsbca.mFrameIndexCounter.GetFrameCount() << 12;
    }
    mCharacterAnimationSpeed = 0x2e20;
    mAnimationFreezeFlags = 0;
    mDirectionHoldTimer = 16;
    mCharacterHorizontalScale = 0xb00;
    s32 scoreSubtractCount = 0;
    s32 runningScore = gSaveCache.mRunningScore;
    for (i = 0; i < 2; i++) {
        if (runningScore >= 50000) {
            runningScore -= 50000;
            scoreSubtractCount++;
        }
    }
    gSaveCache.mRunningScore = runningScore % 50000;
    for (i = 0; i < 2; i++) {
        prevWorldIndex = gSaveCache.mPrevWorldIndex;
        if (gSaveCache.mRoamingEntries.mEntries[prevWorldIndex][i][0] == 0xff && scoreSubtractCount != 0) {
            scoreSubtractCount--;
            nodeIndex = ComputeRandomChoiceWrapper();
            if (nodeIndex != 0xff) {
                gSaveCache.mRoamingEntries.mEntries[prevWorldIndex][i][0] = nodeIndex;
            }
        }
    }
    for (i = 0; i < 2; i++) {
        nodeIndex = gSaveCache.mRoamingEntries.mEntries[worldIndex][i][0];
        roamingRowIndex = gCurrentRoamingEntries[i][1];
        if (nodeIndex != 0xff) {
            mRoamingModels[i].StartAnimations(1);
            mRoamingCursorNsbmdAndMoveNsbca[i].StartAnimation(
                gCurrentPaths[gCurrentNodes[nodeIndex].mRecords->mPathIndex].mAnimationIndex, 0x40000000, 0x1000, 0);
            mRoamingCursorNsbmdAndMoveNsbca[i].mRenderObject.mFlag |= 4;
            mRoamingReversedOrAbsent[i] = 0;
            mRoamingFrame[i] = 0;
            if ((gCurrentNodes[nodeIndex].mRecords->mExitBits & WORLD_MAP_EXIT_BIT_CURSOR_REVERSED) != 0) {
                mRoamingFrame[i] = mRoamingCursorNsbmdAndMoveNsbca[i].mFrameIndexCounter.GetFrameCount() << 12;
            }
            mRoamingEndFrame[i] = mRoamingFrame[i];
            mIsRoamingMoving[i] = 0;
            mRoamingOffset[i] = GetRoamingOffset(roamingRowIndex);
            mRoamingExtraOffset[i].x = 0;
            mRoamingExtraOffset[i].y = 0;
            mRoamingExtraOffset[i].z = 0;
            if (roamingRowIndex == 0) {
                mRoamingExtraSpeedPerCall[i] = 0xc00;
                mRoamingFacingAngle[i] = 0x4000;
                mUnk_2298[i] = 0;
            } else {
                mRoamingFacingAngle[i] = 0;
                mUnk_2298[i] = 0x2000;
            }
        } else {
            mRoamingReversedOrAbsent[i] = -1;
        }
    }
    gSaveCache.mPrevWorldIndex = gSaveCache.mWorldIndex;
    mUnk_1e9c.mAngleX = 0;
    mUnk_1e9c.mAngleY = 0;
    mUnk_1e9c.mAngleZ = 0;
    for (i = 0; i < 4; i++) {
        u8 initialRevealPathIndex = gCurrentNodePositionsAndReveals->mRevealPathIndices[0][i];
        if (initialRevealPathIndex == 0) {
            break;
        }
        u8 initialPathFlags = gSaveCache.mSecondEntryFlags.mFlagsByEntry[worldIndex][initialRevealPathIndex];
        if ((u8) (initialPathFlags & 0x80) == 0) {
            gSaveCache.mSecondEntryFlags.mFlagsByEntry[worldIndex][initialRevealPathIndex] = initialPathFlags | 0xc0;
        }
    }
    for (i = 0; i < 8; i++) {
        mKinokoFlags[i] = 0;
    }
    mCurveScale.x = 0x1000;
    mCurveScale.y = 0x1000;
    mCurveScale.z = 0x1000;
    for (i = 0; i < 8; i++) {
        kinokoNodeOrCounter = gCurrentKinokoPositions[i].mNodeIndex;
        if (kinokoNodeOrCounter == -1) {
            break;
        }
        if (kinokoNodeOrCounter != 0) {
            u8 kinokoNodeIndex = kinokoNodeOrCounter;
            if (gCurrentNodes[kinokoNodeOrCounter].mKind == WORLD_MAP_NODE_KIND_CHOICE_GATED_KINOKO) {
                if ((gSaveCache.mProgressFlags & PROGRESS_FLAG_CHOICE_STARTED) != 0) {
                    mKinokoFlags[i] = 34;
                    gSaveCache.mFirstEntryFlags.mFlagsByEntry[0][17] |= 0xc0;
                    gSaveCache.mSecondEntryFlags.mFlagsByEntry[0][21] |= 0xc0;
                }
            } else {
                if ((gSaveCache.mProgressFlags & PROGRESS_FLAG_FIRST_NODES_HIGH_SET) == 0 &&
                    (u8) (gSaveCache.mFirstEntryFlags.mFlagsByEntry[worldIndex][kinokoNodeIndex] & 0x80) != 0) {
                    if ((u8) (gSaveCache.mFirstEntryFlags.mFlagsByEntry[worldIndex][kinokoNodeIndex] & 0x40) != 0) {
                        mKinokoFlags[i] = 2;
                    } else {
                        gSaveCache.mFirstEntryFlags.mFlagsByEntry[worldIndex][kinokoNodeIndex] |= 0x20;
                        mKinokoFlags[i] = 7;
                        mIsKinokoRemovePending = 1;
                    }
                } else {
                    mKinokoFlags[i] = 3;
                }
            }
        } else {
            mKinokoIndex = kinokoNodeOrCounter;
            u16 kinokoSetFlag = gSaveCache.mWorldFlags.mWords[worldIndex] & WORLD_FLAG_KINOKO_SET;
            if (kinokoSetFlag != 0) {
                if ((gWorldMapFlags & 0x100) != 0 && courseIndex == 0) {
                    mKinokoFlags[i] = 15;
                    mIsKinokoRemovePending = 1;
                    gSaveCache.mWorldFlags.mWords[worldIndex] &= ~WORLD_FLAG_KINOKO_SET;
                } else {
                    mKinokoFlags[i] = 27;
                }
            } else if ((gWorldMapFlags & 0x100) != 0) {
                u16 hasCourseBits = gCurrentNodes[gSaveCache.mCourseIndex].mBits & WORLD_MAP_NODE_BIT_HAS_COURSE_BITS;
                if (hasCourseBits != 0) {
                    s32 valueMod100 = gTimeRemainingRoundedUp % 100;
                    for (kinokoNodeOrCounter = 1; kinokoNodeOrCounter < 10; kinokoNodeOrCounter++) {
                        if (kinokoNodeOrCounter * 11 == valueMod100) {
                            u8 kinokoModelIndex;
                            if (kinokoNodeOrCounter < 4) {
                                kinokoModelIndex = 0;
                            } else if (kinokoNodeOrCounter < 7) {
                                kinokoModelIndex = 1;
                            } else {
                                kinokoModelIndex = 2;
                            }
                            gSaveCache.mWorldFlags.mWords[worldIndex] |= WORLD_FLAG_KINOKO_SET;
                            gSaveCache.mFirstEntryFlags.mFlagsByEntry[worldIndex][0] = kinokoModelIndex;
                            mKinokoFlags[i] = 7;
                            mCurveScale.x = 0;
                            mCurveScale.y = 0;
                            mCurveScale.z = 0;
                            mIsKinokoAppearPending = 1;
                            break;
                        }
                    }
                }
            }
        }
        mKinokoPos[i].x = gCurrentKinokoPositions[i].mPosX;
        mKinokoPos[i].y = gCurrentKinokoPositions[i].mPosY;
        mKinokoPos[i].z = gCurrentKinokoPositions[i].mPosZ;
    }
    mUnk_22eb = 0;
    mIsBuildingAnimationDone = 1;
    for (i = 0; i < 4; i++) {
        mBuildingFlags[i] = 0;
    }
    for (i = 0; i < 4; i++) {
        s32 buildingNodeIndex = gCurrentBuildingPositions[i].mNodeIndex;
        if (buildingNodeIndex == -1) {
            break;
        }
        s32 buildingIndex = -1;
        switch (gCurrentNodes[buildingNodeIndex].mKind) {
            case WORLD_MAP_NODE_KIND_TOWER_FIRST:
                if (mTowerNsbmdFileId != 0) {
                    buildingIndex = 0;
                }
                break;
            case WORLD_MAP_NODE_KIND_TOWER_SECOND:
                if (mTowerNsbmdFileId != 0) {
                    buildingIndex = 1;
                }
                break;
            case WORLD_MAP_NODE_KIND_CASTLE_FIRST:
                if (mCastleNsbmdFileId != 0) {
                    buildingIndex = 2;
                }
                break;
            case WORLD_MAP_NODE_KIND_CASTLE_SECOND:
                if (mCastleNsbmdFileId != 0) {
                    buildingIndex = 3;
                }
                break;
        }
        if (buildingIndex != -1) {
            mBuildingFlags[buildingIndex] = 1;
            mBuildingPos[buildingIndex].x = gCurrentBuildingPositions[i].mPosX;
            mBuildingPos[buildingIndex].y = gCurrentBuildingPositions[i].mPosY;
            mBuildingPos[buildingIndex].z = gCurrentBuildingPositions[i].mPosZ;
            u8 buildingNodeFlags = gSaveCache.mFirstEntryFlags.mFlagsByEntry[worldIndex][(u8) buildingNodeIndex];
            if ((u8) (buildingNodeFlags & 0x80) != 0) {
                if ((u8) (buildingNodeFlags & 0x10) != 0) {
                    mBuildings[buildingIndex].StartAnimation(1, 0, 0x1000, 0);
                    mBuildingFlags[buildingIndex] |= 0x44;
                } else if ((u16) (gCurrentNodes[gSaveCache.mCourseIndex].mBits & WORLD_MAP_NODE_BITS_ANY_SCRIPT) != 0 &&
                           (gWorldMapFlags & 0x100) != 0 && gRevealSetIndices[0] == 0) {
                    mBuildings[buildingIndex].StartAnimation(0, 0x40000000, 0x1000, 0);
                    mBuildingFlags[buildingIndex] |= 0x62;
                    mUnk_22eb = 1;
                    mIsBuildingAnimationDone = 0;
                    gWorldMapFlags |= 0x200;
                    mHasPendingMessage |= 0x10;
                }
            }
        }
    }
    if ((gWorldMapFlags & 0x100) != 0 && gRevealSetIndices[0] == 0) {
        gSaveCache.mFirstEntryFlags.mFlagsByEntry[worldIndex][courseIndex] |= 0x10;
    }
    if (mBridgeFlags != 0) {
        mBridgePos.x = 0x13c000;
        mBridgePos.y = 0;
        mBridgePos.z = 0;
        mBridgeNsbmdAndNsbca.StartAnimation(0, 0x40000000, 0x1000, 0);
        if ((u8) (gSaveCache.mFirstEntryFlags.mFlagsByEntry[7][6] & 0x40) != 0) {
            mBridgeNsbmdAndNsbca.mFrameIndexCounter.mFramePosition =
                mBridgeNsbmdAndNsbca.mFrameIndexCounter.GetFrameCount() << 12;
        }
        i = 0;
        if ((u8) (gSaveCache.mFirstEntryFlags.mFlagsByEntry[7][6] & 0x80) != 0) {
            mBridgeFlags |= 2;
            i = 1;
        }
        SetTrackMuteByFlag(i);
    }
    RefreshNodePointIndices(0);
    mUnk_22e2 = 0;
    for (i = 0; i < gCurrentNodeCount; i++) {
        u8 nodeFlags = gSaveCache.mFirstEntryFlags.mFlagsByEntry[worldIndex][(u8) i];
        if ((u8) (nodeFlags & 0x80) != 0 && (u8) (nodeFlags & 0x40) == 0) {
            gSaveCache.mFirstEntryFlags.mFlagsByEntry[worldIndex][(u8) i] = nodeFlags | 0x40;
            mUnk_22e2 = 1;
        }
    }
    SetNodeKindFromNode(this, courseIndex);
    if ((gWorldMapFlags & 0x100) != 0 &&
        (u8) (gSaveCache.mFirstEntryFlags.mFlagsByEntry[worldIndex][courseIndex] & 0x80) != 0) {
        for (i = 0; i < 4; i++) {
            u8 revealPathIndex =
                gCurrentNodePositionsAndReveals[courseIndex].mRevealPathIndices[gRevealSetIndices[0]][i];
            if (revealPathIndex == 0) {
                break;
            }
            if ((u8) (gCurrentPaths[revealPathIndex].mBits & WORLD_MAP_PATH_BIT_COUNT_GATED) == 0) {
                u8 pathFlags = gSaveCache.mSecondEntryFlags.mFlagsByEntry[worldIndex][revealPathIndex];
                if ((u8) (pathFlags & 0x80) == 0) {
                    gSaveCache.mSecondEntryFlags.mFlagsByEntry[worldIndex][revealPathIndex] = pathFlags | 0x80;
                    mIsPathRevealPending = 1;
                }
            }
        }
        if (mIsPathRevealPending != 0) {
            mFocusNodeIndex =
                gCurrentNodePositionsAndReveals[courseIndex].mRevealFocusNodeIndices[gRevealSetIndices[0]];
        }
    }
    for (i = 0; i < 30; i++) {
        mPathNodeIndices[i] = -1;
    }
    for (i = 0; i < gCurrentPathCount; i++) {
        for (s32 byteIndex = 0; byteIndex < 16; byteIndex++) {
            nameBuffer[byteIndex] = 0;
        }
        OS_SPrintf((char *) nameBuffer, "move%02d", i);
        s32 pathNodeIndex = mMapNsbmdPtr->GetNodeIndexByName(nameBuffer);
        mPathNodeIndices[i] = pathNodeIndex;
        if (pathNodeIndex >= 0) {
            if ((u8) (gSaveCache.mSecondEntryFlags.mFlagsByEntry[worldIndex][(u8) i] & 0x40) != 0) {
                mPathAlphas[i] = 30;
            } else {
                if ((u8) (gCurrentPaths[(u8) i].mBits & WORLD_MAP_PATH_BIT_ZERO_ALPHA) != 0) {
                    mPathAlphas[i] = 0;
                } else {
                    mPathAlphas[i] = 8;
                }
                if ((u8) (gSaveCache.mSecondEntryFlags.mFlagsByEntry[worldIndex][(u8) i] & 0x80) != 0) {
                    gSaveCache.mSecondEntryFlags.mFlagsByEntry[worldIndex][(u8) i] |= 0x20;
                    mIsPathRevealPending = 1;
                }
            }
        }
    }
    for (i = 0; i < 2; i++) {
        mPathMaterialIndices[i] = -1;
        for (j = 0; j < 2; j++) {
            for (kinokoNodeOrCounter = 0; kinokoNodeOrCounter < 16; kinokoNodeOrCounter++) {
                nameBuffer[kinokoNodeOrCounter] = 0;
            }
            strcpy(nameBuffer, gMaterialNames[i][j]);
            s32 materialIndex = mMapNsbmdPtr->GetMatIndexByName(nameBuffer);
            if (materialIndex >= 0) {
                mPathMaterialIndices[i] = materialIndex;
                break;
            }
        }
    }
    for (i = 0; i < 5; i++) {
        mDragonVisible[i] = 0;
    }
    for (i = 0; i < 5; i++) {
        if (gCurrentDragonPositions[i].mPathIndex == 0) {
            break;
        }
        if ((u8) (gSaveCache.mSecondEntryFlags.mFlagsByEntry[worldIndex][(u8) gCurrentDragonPositions[i].mPathIndex] &
                  0x80) == 0) {
            mDragonVisible[i] = 1;
            mDragonPos[i].x = gCurrentDragonPositions[i].mPosX;
            mDragonPos[i].y = gCurrentDragonPositions[i].mPosY;
            mDragonPos[i].z = gCurrentDragonPositions[i].mPosZ;
            mDragonRotation[i].mAngleX = -3640;
            mDragonRotation[i].mAngleY = 0;
            mDragonRotation[i].mAngleZ = 0;
            mMapDragonNsbca[i].StartAnimation(0, 0x40000000, 0x1000, 0);
            mMapDragonNsbtp[i].StartAnimation(0, 0x40000000, 0x1000, 0);
            mMapDragonNsbtp[i].SetFrameIndex(0);
        }
    }
    if (TryEnterBlinkFanfareAndPulseScale() == 0 && TryEnterScriptedCursorOrTravelTimer() == 0 &&
        TryEnterRemoveKinokoState() == 0 && TryEnterRevealPathsState(0) == 0 && TryEnterRoamingMoveState() == 0 &&
        TryEnterAppearKinokoState() == 0) {
        if (StartPendingMessage() == 0) {
            mUnk_22f5 = 1;
        }
        if (TryEnterScriptedTravelState() == 0) {
            SetState(WORLD_MAP_STATE_INPUT);
        }
    }
    if (mUnk_22f5 == 0) {
        mUnk_2210 = 0;
        if (mTreeNsbcaFileId != 0) {
            mTreeNsbca.StartAnimation(0, 0x40000000, 0x1000, 0);
        }
        if (mTreeNsbtpFileId != 0) {
            mTreeNsbtp.StartAnimation(0, 0x40000000, 0x1000, 0);
        }
    } else {
        mIsTreeAnimationPaused = 1;
    }
    gSceneStateFlags = 0;
    gRevealSetIndices[0] = 0;
    return 1;
}

static inline NNSG3dRenderObj *GetRenderObject(ModelRender *modelRender) {
    return &modelRender->mRenderObject;
}

BOOL WorldMap::TryCreateModelsOrLocateTexture() {
    s32 worldIndex = gSaveCache.mWorldIndex;
    s32 mapNsbmdFileId = GetWorldFileId(worldIndex, 0);
    s32 moveNsbcaFileId = GetWorldFileId(worldIndex, 1);
    mMapAnimationFileId = GetWorldFileId(worldIndex, 2);
    mMapNsbtaFileId = GetWorldFileId(worldIndex, 3);
    mMapNsbtpFileId = GetWorldFileId(worldIndex, 4);
    mTreeNsbmdFileId = GetWorldFileId(worldIndex, 5);
    mTreeNsbcaFileId = GetWorldFileId(worldIndex, 6);
    mTreeNsbtpFileId = GetWorldFileId(worldIndex, 7);
    mTowerNsbmdFileId = GetWorldFileId(worldIndex, 8);
    s32 towerAnimationFileId = GetWorldFileId(worldIndex, 9);
    mCastleNsbmdFileId = GetWorldFileId(worldIndex, 10);
    s32 castleAnimationFileId = GetWorldFileId(worldIndex, 11);
    if (mMapNsbmd.InitModelRenderObject(FindSlotFileData(mapNsbmdFileId), 0, 0) == 0) {
        return FALSE;
    }
    if (mMapAnimationFileId != 0) {
        if (mMapAnimation.InitAnimationObjectAndCounter(&mMapNsbmd.mRenderObject, FindSlotFileData(mMapAnimationFileId),
                                                        0, NULL) == 0) {
            return FALSE;
        }
    }
    if (mMapNsbtaFileId != 0) {
        if (mMapNsbta.InitAnimationObjectAndCounter(&mMapNsbmd.mRenderObject, FindSlotFileData(mMapNsbtaFileId), 0,
                                                    NULL) == 0) {
            return FALSE;
        }
    }
    if (mMapNsbtpFileId != 0) {
        if (mMapNsbtp.InitAnimationObjectAndCounter(&mMapNsbmd.mRenderObject, FindSlotFileData(mMapNsbtpFileId), 0,
                                                    mMapNsbmd.mTextureResource) == 0) {
            return FALSE;
        }
    }
    s32 index;
    for (index = 0; index < 2; index++) {
        if (mCharacterModels[index].TryInitModel(index, GetSlotPower(coop_campaign() ? index : 0), 1) == 0) {
            return FALSE;
        }
    }
    if (mPlayerCursorNsbmdAndMoveNsbca.TryInitModelAndAnm(FindSlotFileData(FILE_MAP_PLAYER_CURSOR_NSBMD),
                                                          FindSlotFileData(moveNsbcaFileId), 0, 0, 0) == 0) {
        return FALSE;
    }
    for (index = 0; index < 2; index++) {
        s32 roamingKind = gCurrentRoamingEntries[index][1];
        mRoamingKind[index] = roamingKind;
        if (mRoamingModels[index].TryInitModelsAndAnimations(roamingKind) == 0) {
            return FALSE;
        }
        if (mRoamingCursorNsbmdAndMoveNsbca[index].TryInitModelAndAnm(
                FindSlotFileData(FILE_MAP_PLAYER_CURSOR_NSBMD), FindSlotFileData(moveNsbcaFileId), 0, 0, 0) == 0) {
            return FALSE;
        }
    }
    if (mTreeNsbmdFileId != 0) {
        if (mTreeNsbmd.InitModelRenderObject(FindSlotFileData(mTreeNsbmdFileId), 0, 0) == 0) {
            return FALSE;
        }
        if (mTreeNsbcaFileId != 0) {
            if (mTreeNsbca.InitAnimationObjectAndCounter(&mTreeNsbmd.mRenderObject, FindSlotFileData(mTreeNsbcaFileId),
                                                         0, NULL) == 0) {
                return FALSE;
            }
        }
        if (mTreeNsbtpFileId != 0) {
            if (mTreeNsbtp.InitAnimationObjectAndCounter(&mTreeNsbmd.mRenderObject, FindSlotFileData(mTreeNsbtpFileId),
                                                         0, mTreeNsbmd.mTextureResource) == 0) {
                return FALSE;
            }
        }
    }
    if (mTowerNsbmdFileId != 0) {
        for (index = 0; index < 2; index++) {
            if (mBuildings[index].TryInitModelAndAnm(FindSlotFileData(mTowerNsbmdFileId),
                                                     FindSlotFileData(towerAnimationFileId), 0, 0, 0) == 0) {
                return FALSE;
            }
        }
    }
    if (mCastleNsbmdFileId != 0) {
        for (index = 2; index < 4; index++) {
            if (index == 3 && worldIndex == 7) {
                if (mBuildings[index].TryInitModelAndAnm(FindSlotFileData(FILE_MAP_W8_KOPPAC_NSBMD),
                                                         FindSlotFileData(FILE_MAP_W8_KOPPAC_NSBCA), 0, 0, 0) == 0) {
                    return FALSE;
                }
            } else {
                if (mBuildings[index].TryInitModelAndAnm(FindSlotFileData(mCastleNsbmdFileId),
                                                         FindSlotFileData(castleAnimationFileId), 0, 0, 0) == 0) {
                    return FALSE;
                }
            }
        }
    }
    for (index = 0; index < 4; index++) {
        if (mMapPointNsbmd[index].InitModelRenderObject(FindSlotFileData(FILE_MAP_MAP_POINT_NSBMD), 0, 0) == 0) {
            return FALSE;
        }
        if (mMapPointNsbtp[index].InitAnimationObjectAndCounter(GetRenderObject(&mMapPointNsbmd[index]),
                                                                FindSlotFileData(FILE_MAP_MAP_POINT_NSBTP), index,
                                                                mMapPointNsbmd[index].mTextureResource) == 0) {
            return FALSE;
        }
    }
    for (index = 0; index < 5; index++) {
        if (mMapDragonNsbmd[index].InitModelRenderObject(FindSlotFileData(FILE_MAP_MAP_DRAGON_NSBMD), 0, 0) == 0) {
            return FALSE;
        }
        if (mMapDragonNsbca[index].InitAnimationObjectAndCounter(
                GetRenderObject(&mMapDragonNsbmd[index]), FindSlotFileData(FILE_MAP_MAP_DRAGON_NSBCA), 0, NULL) == 0) {
            return FALSE;
        }
        if (mMapDragonNsbtp[index].InitAnimationObjectAndCounter(GetRenderObject(&mMapDragonNsbmd[index]),
                                                                 FindSlotFileData(FILE_MAP_MAP_DRAGON_NSBTP), 0,
                                                                 mMapDragonNsbmd[index].mTextureResource) == 0) {
            return FALSE;
        }
    }
    for (index = 0; index < 4; index++) {
        if (mKinokoNsbmd[index].InitModelRenderObject(
                FindSlotFileData(GetWorldFileId(worldIndex, gKinokoFileColumns[index])), 0, 0) == 0) {
            return FALSE;
        }
    }
    if (worldIndex == 0) {
        if (mKinokoNsbmd[4].InitModelRenderObject(FindSlotFileData(FILE_MAP_W1_KINOKO_A_NSBMD), 0, 0) == 0) {
            return FALSE;
        }
    }
    if (mWindowNsbmd.InitModelRenderObject(FindSlotFileData(FILE_MAP_WINDOW_NSBMD), 0, 0) == 0) {
        return FALSE;
    }
    mBridgeFlags = 0;
    if (worldIndex == 7) {
        if (mBridgeNsbmdAndNsbca.TryInitModelAndAnm(FindSlotFileData(FILE_MAP_W8_BRIDGE_NSBMD),
                                                    FindSlotFileData(FILE_MAP_W8_BRIDGE_NSBCA), 0, 0, 0) == 0) {
            return FALSE;
        }
        mBridgeFlags = 1;
    }
    return TRUE;
}

s32 WorldMap::Release() {
    return 1;
}

void WorldMap::NotifyEndRequested() {}

s32 WorldMap::DrawObject() {
    Vec3 row0;
    Vec3 row1;
    Vec3 row2;
    MtxFx43 drawMatrix;
    MtxFx43 mapMatrix;
    Vector position;
    Vector scale(0x1000, 0x1000, 0x1000);
    MtxFx43 roamingModelMatrix;
    MtxFx43 roamingCursorMatrix;
    s32 worldIndex = gSaveCache.mWorldIndex;
    s32 index;
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    mPlayerCursorNsbmdAndMoveNsbca.mDrawMatrix = gScratchMatrix;
    mPlayerCursorNsbmdAndMoveNsbca.DrawWithScale(&mScale);
    mPlayerCursorNsbmdAndMoveNsbca.TryGetNodeMatrix(0, &gScratchMatrix);
    drawMatrix = gScratchMatrix;
    mCursorPos.x = gScratchMatrix.mRows[3].x;
    mCursorPos.y = gScratchMatrix.mRows[3].y;
    mCursorPos.z = gScratchMatrix.mRows[3].z;
    if (gIsTargetFromCameraHorizontal != 0 || mState == WORLD_MAP_STATE_SCROLL_VIEW ||
        mState == WORLD_MAP_STATE_APPROACH_CURSOR || mState == WORLD_MAP_STATE_REVEAL_PATHS ||
        mState == WORLD_MAP_STATE_REMOVE_DRAGON || mState == WORLD_MAP_STATE_BRIDGE ||
        mState == WORLD_MAP_STATE_BLINK_FANFARE_PULSE || mState == WORLD_MAP_STATE_APPEAR_KINOKO) {
        gCameraTargetPos.SetComponents(gCameraHorizontal, 0, mCameraDepth);
    } else {
        gCameraTargetPos.SetComponents(mCursorPos.x, 0, 0);
    }
    if ((mScrollIndicatorFlags & 1) != 0) {
        AddMainOamEntriesAtEntryPos(8, &gScrollIndicatorBit0OamEntry, 0, 0, 0, 0, 0, NULL, 0, mScrollIndicatorOffset.mX,
                                    0);
    }
    if ((mScrollIndicatorFlags & 2) != 0) {
        AddMainOamEntriesAtEntryPos(9, &gScrollIndicatorBit1OamEntry, 0, 0, 0, 0, 0, NULL, 0,
                                    -mScrollIndicatorOffset.mX, 0);
    }
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    mMapNsbmd.mDrawMatrix = gScratchMatrix;
    mMapNsbmd.DrawWithScale(&mScale);
    mapMatrix = gScratchMatrix;
    if (gIsCharacterModelDrawn != 0) {
        MTX_Concat43(&drawMatrix, &gScratchMatrix, &gScratchMatrix);
        if ((mAnimationFreezeFlags & 1) == 0 && mCursorReversed != 0) {
            ConcatRotationMatrixY(&gScratchMatrix, -0x8000);
        }
        drawMatrix = gScratchMatrix;
        if (mFacingIndex != 0xff) {
            for (index = 0; index < 9; index++) {
                drawMatrix.mAxes.mElements[index] = gFacingAxes[mFacingIndex][index];
            }
        }
        mCharacterModels[mCharacterIndex].DrawWithMatrixAndScale(&drawMatrix, &mCharacterScale);
        if (coop_campaign()) {  // PORT: coop, the partner stands behind his shoulder. Only a picture: the map knows one player
            drawMatrix.mRows[3].x += MUL_FIXED12_ROUNDED(0x9000, drawMatrix.mRows[0].x) - MUL_FIXED12_ROUNDED(0xb000, drawMatrix.mRows[2].x);
            drawMatrix.mRows[3].z += MUL_FIXED12_ROUNDED(0x9000, drawMatrix.mRows[0].z) - MUL_FIXED12_ROUNDED(0xb000, drawMatrix.mRows[2].z);
            mCharacterModels[mCharacterIndex ^ 1].DrawWithMatrixAndScale(&drawMatrix, &mCharacterScale);
        }
    }
    for (index = 0; index < 2; index++) {
        if (mRoamingReversedOrAbsent[index] >= 0) {
            WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
            mRoamingCursorNsbmdAndMoveNsbca[index].mDrawMatrix = gScratchMatrix;
            mRoamingCursorNsbmdAndMoveNsbca[index].DrawWithScale(&mScale);
            mRoamingCursorNsbmdAndMoveNsbca[index].TryGetNodeMatrix(0, &gScratchMatrix);
            position.x = gScratchMatrix.mRows[3].x;
            position.y = gScratchMatrix.mRows[3].y;
            position.z = gScratchMatrix.mRows[3].z;
            MTX_Concat43(&gScratchMatrix, &mapMatrix, &gScratchMatrix);
            if (mRoamingReversedOrAbsent[index] != 0) {
                ConcatRotationMatrixY(&gScratchMatrix, -0x8000);
            }
            roamingCursorMatrix = gScratchMatrix;
            WriteTranslationMatrix(&gScratchMatrix, position.x, position.y, position.z);
            ConcatTranslationMatrix(&gScratchMatrix, mRoamingOffset[index].x, mRoamingOffset[index].y,
                                    mRoamingOffset[index].z);
            ConcatTranslationMatrix(&gScratchMatrix, mRoamingExtraOffset[index].x, mRoamingExtraOffset[index].y,
                                    mRoamingExtraOffset[index].z);
            if (mIsRoamingMoving[index] == 0 || gCurrentRoamingEntries[index][1] == 1) {
                ConcatRotationMatrixY(&gScratchMatrix, mRoamingFacingAngle[index]);
                roamingModelMatrix = gScratchMatrix;
            } else {
                row0 = roamingCursorMatrix.mRows[0];
                row1 = roamingCursorMatrix.mRows[1];
                row2 = roamingCursorMatrix.mRows[2];
                roamingModelMatrix = gScratchMatrix;
                roamingModelMatrix.mRows[0] = row0;
                roamingModelMatrix.mRows[1] = row1;
                roamingModelMatrix.mRows[2] = row2;
            }
            Vec3 *roamingPos = &mRoamingPos[index];
            roamingPos->x = roamingModelMatrix.mRows[3].x;
            roamingPos->y = roamingModelMatrix.mRows[3].y;
            roamingPos->z = roamingModelMatrix.mRows[3].z;
            mRoamingModels[index].DrawModelsWithTexPlttBase(&roamingModelMatrix, &scale, &mRoamingOffset[index]);
        }
    }
    if (mTreeNsbmdFileId != 0) {
        mTreeNsbmd.DrawWithMatrixAndScale(&mapMatrix, &mScale);
    }
    for (index = 0; index < gCurrentNodeCount; index++) {
        if ((u16) (gCurrentNodes[index].mBits & WORLD_MAP_NODE_BIT_DRAWS_MAP_POINT) != 0) {
            if (mNodePointIndices[index] != 4) {
                position.x = gCurrentNodePositionsAndReveals[index].mPosX << 12;
                position.y = gCurrentNodePositionsAndReveals[index].mPosY << 12;
                position.z = gCurrentNodePositionsAndReveals[index].mPosZ << 12;
                WriteTranslationMatrix(&gScratchMatrix, position.x, position.y, position.z);
                mMapPointNsbmd[mNodePointIndices[index]].DrawWithMatrixAndScale(&gScratchMatrix, &mScale);
            }
        }
    }
    for (index = 0; index < 5; index++) {
        if (mDragonVisible[index] != 0) {
            WriteTranslationMatrix(&gScratchMatrix, mDragonPos[index].x, mDragonPos[index].y, mDragonPos[index].z);
            ConcatRotationsYXZ(&gScratchMatrix, mDragonRotation[index].mAngleX, mDragonRotation[index].mAngleY,
                               mDragonRotation[index].mAngleZ);
            mMapDragonNsbmd[index].DrawWithMatrixAndScale(&gScratchMatrix, &mScale);
        }
    }
    for (index = 0; index < 8; index++) {
        if (mKinokoFlags[index] != 0) {
            WriteTranslationMatrix(&gScratchMatrix, mKinokoPos[index].x, mKinokoPos[index].y, mKinokoPos[index].z);
            s32 kinokoNodeIndex = gCurrentKinokoPositions[index].mNodeIndex;
            if (kinokoNodeIndex != 0) {
                if ((mKinokoFlags[index] & 2) != 0) {
                    mKinokoNsbmd[3].DrawWithMatrixAndScale(&gScratchMatrix, &mScale);
                }
                if ((mKinokoFlags[index] & 1) != 0) {
                    u8 nodeKind = gCurrentNodes[kinokoNodeIndex].mKind;
                    if (nodeKind >= 17 && nodeKind <= 19) {
                        if ((mKinokoFlags[index] & 4) != 0) {
                            scale.x = mCurveScale.x;
                            scale.y = mCurveScale.y;
                            scale.z = mCurveScale.z;
                        } else {
                            scale.x = mScale.x;
                            scale.y = mScale.y;
                            scale.z = mScale.z;
                        }
                        mKinokoNsbmd[nodeKind - 17].DrawWithMatrixAndScale(&gScratchMatrix, &scale);
                    }
                }
                if ((mKinokoFlags[index] & 0x20) != 0) {
                    mKinokoNsbmd[4].DrawWithMatrixAndScale(&gScratchMatrix, &scale);
                }
            } else if ((mKinokoFlags[index] & 1) != 0) {
                if ((mKinokoFlags[index] & 4) != 0) {
                    scale.x = mCurveScale.x;
                    scale.y = mCurveScale.y;
                    scale.z = mCurveScale.z;
                } else {
                    scale.x = mScale.x;
                    scale.y = mScale.y;
                    scale.z = mScale.z;
                }
                mKinokoNsbmd[3].DrawWithMatrixAndScale(&gScratchMatrix, &scale);
                mKinokoNsbmd[(u8) (gSaveCache.mFirstEntryFlags.mFlagsByEntry[worldIndex][0] & 3)]
                    .DrawWithMatrixAndScale(&gScratchMatrix, &scale);
            }
        }
    }
    for (index = 0; index < 4; index++) {
        if ((mBuildingFlags[index] & 1) != 0) {
            WriteTranslationMatrix(&gScratchMatrix, mBuildingPos[index].x, mBuildingPos[index].y,
                                   mBuildingPos[index].z);
            mBuildings[index].DrawWithMatrixAndScale(&gScratchMatrix, &mScale);
        }
    }
    if ((mBridgeFlags & 2) != 0) {
        WriteTranslationMatrix(&gScratchMatrix, mBridgePos.x, mBridgePos.y, mBridgePos.z);
        mBridgeNsbmdAndNsbca.DrawWithMatrixAndScale(&gScratchMatrix, &mScale);
    }
    return 1;
}

s32 WorldMap::AdvanceOnExecute() {
    Vector emitterPos;
    gIsWorldTouchEnabled = 0;
    if (gIsMapPaused != 0) {
        return 1;
    }
    AdvanceState();
    mPlayerCursorNsbmdAndMoveNsbca.mFrameIndexCounter.mFramePosition = mCursorFrame;
    s32 index;
    for (index = 0; index < 2; index++) {
        if (mObjectKinds[index] != -1) {
            mObjectIds[index] =
                KeepOrAddEmitterEntry(mObjectIds[index], mObjectKinds[index], mPos, NULL, NULL, NULL, NULL);
        }
    }
    for (s32 positionIndex = 0; positionIndex < 2; positionIndex++) {
        for (s32 kindIndex = 0; kindIndex < 3; kindIndex++) {
            mFixedObjectIds[positionIndex][kindIndex] =
                KeepOrAddEmitterEntry(mFixedObjectIds[positionIndex][kindIndex], gFixedObjectKinds[kindIndex],
                                      gFixedObjectPositions[positionIndex], NULL, NULL, NULL, NULL);
        }
    }
    if (mMapAnimationFileId != 0) {
        mMapAnimation.AdvanceAnimationFrame();
    }
    if (mMapNsbtaFileId != 0) {
        mMapNsbta.AdvanceAnimationFrame();
    }
    if (mMapNsbtpFileId != 0) {
        mMapNsbtp.AdvanceAnimationFrame();
    }
    if (mTreeNsbmdFileId != 0) {
        if (mUnk_22f5 != 0) {
            if (gSeqVariables[2] == 1) {
                if (mTreeNsbcaFileId != 0) {
                    mTreeNsbca.StartAnimation(0, 0x40000000, 0x1000, 0);
                    mTreeNsbca.SetFrameIndex(0);
                }
                if (mTreeNsbtpFileId != 0) {
                    mTreeNsbtp.StartAnimation(0, 0x40000000, 0x1000, 0);
                    mTreeNsbtp.SetFrameIndex(0);
                }
            }
        } else {
            if (gSeqVariables[2] == 1) {
                mUnk_22f5 = 1;
            } else {
                if (mTreeNsbcaFileId != 0 && mTreeNsbca.mFrameCounter.IsAtEnd() != 0) {
                    mTreeNsbca.StartAnimation(0, 0x40000000, 0x1000, 0);
                    mTreeNsbca.SetFrameIndex(0);
                }
                if (mTreeNsbtpFileId != 0 && mTreeNsbtp.mFrameCounter.IsAtEnd() != 0) {
                    mTreeNsbtp.StartAnimation(0, 0x40000000, 0x1000, 0);
                    mTreeNsbtp.SetFrameIndex(0);
                }
            }
        }
        if (mIsTreeAnimationPaused == 0) {
            if (mTreeNsbcaFileId != 0) {
                mTreeNsbca.AdvanceAnimationFrame();
            }
            if (mTreeNsbtpFileId != 0) {
                mTreeNsbtp.AdvanceAnimationFrame();
            }
        }
    }
    for (index = 0; index < 4; index++) {
        mMapPointNsbtp[index].AdvanceAnimationFrame();
    }
    for (index = 0; index < 4; index++) {
        if ((mBuildingFlags[index] & 0x1e) != 0) {
            if ((mBuildingFlags[index] & 2) != 0) {
                if (gScreenTransitionHolder.mScreenTransition.IsAnySlotNotFadingIn() != 0) {
                    mBuildings[index].mFrameIndexCounter.AdvanceFrame();
                    if ((mBuildingFlags[index] & 0x20) != 0) {
                        mBuildingFlags[index] = mBuildingFlags[index] & ~0x20;
                        StartSoundId(SE_OBJ_SHIRO_BOYON, NULL);
                    }
                    s32 emitFrame = 20;
                    if (index >= 2) {
                        emitFrame = 21;
                    }
                    s32 framePosition = (u16) (mBuildings[index].mFrameIndexCounter.mFramePosition >> 12);
                    if (emitFrame == framePosition) {
                        emitterPos.x = mBuildingPos[index].x;
                        emitterPos.y = mBuildingPos[index].y;
                        emitterPos.z = mBuildingPos[index].z;
                        emitterPos.y = emitterPos.y + 0x3c000;
                        CreateEmitterAt(24, &emitterPos);
                        CreateEmitterAt(2, &emitterPos);
                        StartSoundId(SE_OBJ_MAP_FLAG_HATAMEKI, NULL);
                    } else if (framePosition == 35) {
                        if (gSaveCache.mWorldIndex != 7 || gSaveCache.mCourseIndex != 6) {
                            gWorldMapFlags = gWorldMapFlags | 1;
                        }
                    }
                    if (mBuildings[index].mFrameIndexCounter.IsAtEnd() != 0) {
                        mIsBuildingAnimationDone = 1;
                        mBuildingFlags[index] = mBuildingFlags[index] & ~2;
                        mBuildingFlags[index] = mBuildingFlags[index] | 4;
                        mBuildings[index].StartAnimation(1, 0, 0x1000, 0);
                        if ((u16) (gCurrentNodes[gSaveCache.mCourseIndex].mBits &
                                   WORLD_MAP_NODE_BIT_SETS_BRIDGE_STATE) != 0) {
                            gCameraHorizontal = mCursorPos.x;
                            SetState(WORLD_MAP_STATE_BRIDGE);
                        }
                    }
                }
            } else {
                mBuildings[index].mFrameIndexCounter.AdvanceFrame();
                if ((mBuildingFlags[index] & 0x18) != 0) {
                    if (mBuildings[index].mFrameIndexCounter.IsAtEnd() != 0) {
                        mBuildingFlags[index] = mBuildingFlags[index] & ~0x1e;
                        if ((mBuildingFlags[index] & 0x40) != 0) {
                            mBuildings[index].StartAnimation(1, 0, 0x1000, 0);
                            mBuildingFlags[index] = mBuildingFlags[index] | 4;
                        } else {
                            mBuildings[index].StartAnimation(0, 0x40000000, 0x1000, 0);
                        }
                    }
                }
            }
        }
    }
    mCharacterModels[mCharacterIndex].AdvanceAnimationUnlessFrozen(mAnimationFreezeFlags);
    if (coop_campaign()) {  // PORT: coop, the partner does what the first one does
        WorldMapCharacterModel *first = &mCharacterModels[mCharacterIndex];
        WorldMapCharacterModel *partner = &mCharacterModels[mCharacterIndex ^ 1];
        if (partner->mAnimationIndex != first->mAnimationIndex) {
            partner->StartAnimation(first->mAnimationIndex, 0);
        }
        partner->mModel.SetAnimationSpeed(first->mModel.mBodyFrameCounter.mSpeedPerCall);
        partner->AdvanceAnimationUnlessFrozen(mAnimationFreezeFlags);
    }
    for (index = 0; index < 2; index++) {
        if (mRoamingReversedOrAbsent[index] >= 0) {
            mRoamingCursorNsbmdAndMoveNsbca[index].mFrameIndexCounter.mFramePosition = mRoamingFrame[index];
            mRoamingModels[index].AdvanceAnimations();
            if (mIsRoamingMoving[index] == 0) {
                if (gCurrentRoamingEntries[index][1] == 1) {
                    mUnk_2298[index] = mUnk_2298[index] + 0x200;
                    s32 tableIndex = ((u16) mUnk_2298[index] >> 4) * 2;
                    s32 roamingExtraAmplitude = GetRoamingExtraAmplitude(1);
                    mRoamingExtraOffset[index].x =
                        MUL_FIXED12_ROUNDED(roamingExtraAmplitude, FX_SinCosTable_[tableIndex + 1]);
                    mRoamingExtraOffset[index].z =
                        MUL_FIXED12_ROUNDED(roamingExtraAmplitude / 2, FX_SinCosTable_[tableIndex]);
                } else if (mUnk_2298[index] != 0) {
                    if (mRoamingFacingAngle[index] == 0 && mUnk_2294[index] != 0) {
                        mUnk_2294[index]--;
                    } else {
                        mRoamingFacingAngle[index] += mUnk_2298[index];
                    }
                    if (mUnk_2298[index] < 0) {
                        if (mRoamingFacingAngle[index] < -0x4000) {
                            mRoamingFacingAngle[index] = -0x4000;
                            mUnk_2298[index] = 0;
                        }
                    } else {
                        if (mRoamingFacingAngle[index] > 0x4000) {
                            mRoamingFacingAngle[index] = 0x4000;
                            mUnk_2298[index] = 0;
                        }
                    }
                } else {
                    mRoamingExtraOffset[index].x = mRoamingExtraOffset[index].x + mRoamingExtraSpeedPerCall[index];
                    if (mRoamingExtraSpeedPerCall[index] < 0) {
                        if (mRoamingExtraOffset[index].x < -0xf000) {
                            mRoamingExtraOffset[index].x = -0xf000;
                            mRoamingExtraSpeedPerCall[index] = 0xc00;
                            mUnk_2298[index] = 0x400;
                            mUnk_2294[index] = 0;
                        }
                    } else {
                        if (mRoamingExtraOffset[index].x > 0xf000) {
                            mRoamingExtraOffset[index].x = 0xf000;
                            mRoamingExtraSpeedPerCall[index] = -0xc00;
                            mUnk_2298[index] = -0x400;
                            mUnk_2294[index] = 0;
                        }
                    }
                }
            }
        }
    }
    return 1;
}

void WorldMap::EnterInput() {
    gIsCharacterModelDrawn = 1;
}

void WorldMap::AdvanceInput() {
    s32 worldIndex = gSaveCache.mWorldIndex;
    if (gIsMapHandlersEnabled == 0) {
        return;
    }
    gIsWorldTouchEnabled = 1;
    if (mIsMusicPending != 0) {
        mIsMusicPending = 0;
        mIsTreeAnimationPaused = 0;
        StartSeqUnlessCurrent(GetWorldSeqId(worldIndex), 0);
    }
    if (gTouchedWorldIndex != -1) {
        return;
    }
    if ((gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & DOWN_AND_PRESSED_BITS_START) != 0) {
        EnterMapMenuState();
        return;
    }
    if (TryEnterNodeState() != 0) {
        return;
    }
    u8 inputIndex = gOwnParticipantInputIndex;
    u16 pressedBits = gParticipantInputBits[inputIndex].mPressedBits;
    u32 cameraHorizontal;
    if ((pressedBits & 0x200) != 0 || (pressedBits & 0x100) != 0) {
        gIsMapHandlersEnabled = 0;
        SetState(WORLD_MAP_STATE_SCROLL_VIEW);
        cameraHorizontal = mCursorPos.x;
        gCameraHorizontal = cameraHorizontal;
        if ((s32) cameraHorizontal < GetTargetMinHorizontal(worldIndex)) {
            gCameraHorizontal = GetTargetMinHorizontal(worldIndex);
            return;
        }
        cameraHorizontal = gCameraHorizontal;
        if ((s32) cameraHorizontal > GetTargetMaxHorizontal(worldIndex)) {
            gCameraHorizontal = GetTargetMaxHorizontal(worldIndex);
        }
        return;
    }
    u32 directionBits = gParticipantInputBits[inputIndex].mDownBits & 0xf0;
    if (directionBits != 0 || (pressedBits & 1) != 0) {
        if (mDirectionHoldTimer != 0) {
            mDirectionHoldTimer = mDirectionHoldTimer - 1;
            directionBits = gParticipantInputBits[inputIndex].mPressedBits & 0xf0;
        }
        if ((directionBits & 0x10) != 0) {
            mFacingIndex = 1;
        } else if ((directionBits & 0x20) != 0) {
            mFacingIndex = 3;
        } else if ((directionBits & 0x40) != 0) {
            mFacingIndex = 2;
        } else if ((directionBits & 0x80) != 0) {
            mFacingIndex = 0;
        }
        WorldMapNodeExit *nodeExit = gCurrentNodes[gSaveCache.mCourseIndex].mRecords;
        u8 *worldRow = (u8 *) &gSaveCache + gSaveCache.mWorldIndex * 30;
        for (;; nodeExit++) {
            if (nodeExit->mDestinationNodeIndex == WORLD_MAP_NODE_EXIT_LIST_END) {
                break;
            }
            u16 exitBits = nodeExit->mExitBits;
            u8 directionIndex = exitBits & 3;
            s32 isExitMatch = 0;
            u32 exitDirectionBit = gExitDirectionBits[directionIndex];
            if ((exitBits & 0x10) != 0) {
                if ((gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & 1) != 0) {
                    isExitMatch = 1;
                }
            } else if (directionBits == exitDirectionBit) {
                isExitMatch = 1;
            }
            if (isExitMatch != 0) {
                u8 pathIndex = nodeExit->mPathIndex;
                if ((u8) ((worldRow + pathIndex)[0x138] & 0x80) != 0) {
                    mTakenExit = nodeExit;
                    mDirectionHoldTimer = 16;
                    gIsMapHandlersEnabled = 0;
                    SetState(WORLD_MAP_STATE_TRAVEL);
                    return;
                }
                WorldMapPath *path = &gCurrentPaths[pathIndex];
                if ((u8) (path->mBits & WORLD_MAP_PATH_BIT_COUNT_GATED) != 0) {
                    mRequiredCount = path->mRequiredCount;
                    if ((u32) mRequiredCount > ComputeTotalsDifference()) {
                        gIsMapHandlersEnabled = 0;
                        mIsRequirementMet = 0;
                        mFacingIndex = directionIndex;
                        SetState(WORLD_MAP_STATE_REQUIREMENT_MESSAGE);
                    } else {
                        for (s32 inputIndex = 0; inputIndex < 5; inputIndex++) {
                            if (pathIndex == gCurrentDragonPositions[inputIndex].mPathIndex) {
                                mDragonIndex = inputIndex;
                                mDragonNodeIndex = pathIndex;
                                gIsMapHandlersEnabled = 0;
                                mIsRequirementMet = 1;
                                mFocusNodeIndex = nodeExit->mDestinationNodeIndex;
                                mFacingIndex = directionIndex;
                                SetState(WORLD_MAP_STATE_REQUIREMENT_MESSAGE);
                                break;
                            }
                        }
                    }
                }
            }
        }
    } else {
        mDirectionHoldTimer = 16;
    }
}

void WorldMap::EnterLeaveTimer() {
    mTimer = 20;
}

void WorldMap::AdvanceLeaveTimer() {
    mTimer = mTimer - 1;
    if (mTimer == 0) {
        gIsWorldMapTimerExpired = 1;
    }
}

void WorldMap::EnterTravel() {
    gWorldMapFlags = gWorldMapFlags | 0x20;
    u8 pathIndex;
    if (mState == WORLD_MAP_STATE_TRAVEL) {
        WorldMapNodeExit *takenExit = mTakenExit;
        mDestinationNode = takenExit->mDestinationNodeIndex;
        pathIndex = takenExit->mPathIndex;
        if ((takenExit->mExitBits & WORLD_MAP_EXIT_BIT_CURSOR_REVERSED) != 0) {
            mCursorReversed = 1;
        } else {
            mCursorReversed = 0;
        }
    } else {
        mDestinationNode = ((u8 *) &gSceneStateFlags)[4];
        mCursorReversed = ((u8 *) &gSceneStateFlags)[5];
        pathIndex = ((u8 *) &gSceneStateFlags)[6];
    }
    mPlayerCursorNsbmdAndMoveNsbca.StartAnimation(gCurrentPaths[pathIndex].mAnimationIndex, 0x40000000, 0x1000, 0);
    if (mCursorReversed != 0) {
        mCursorFrame = mPlayerCursorNsbmdAndMoveNsbca.mFrameIndexCounter.GetFrameCount() << 12;
        mCursorEndFrame = 0;
    } else {
        mCursorFrame = 0;
        mCursorEndFrame = mPlayerCursorNsbmdAndMoveNsbca.mFrameIndexCounter.GetFrameCount() << 12;
    }
    ((u8 *) &gSceneStateFlags)[4] = gSaveCache.mCourseIndex;
    ((u8 *) &gSceneStateFlags)[5] = mCursorReversed ^ 1;
    ((u8 *) &gSceneStateFlags)[6] = pathIndex;
    mUnk_22ef = 0;
    s32 animationSpeed = mCharacterAnimationSpeed;
    if ((u8) (gCurrentPaths[pathIndex].mBits & WORLD_MAP_PATH_BIT_FREEZES_ANIMATION) != 0) {
        mCharacterModels[mCharacterIndex].StartAnimation(3, 0);
        mAnimationFreezeFlags = 1;
        mPlayerCursorNsbmdAndMoveNsbca.mFrameIndexCounter.mFramePosition = 0;
        mCharacterScale.x = mCharacterHorizontalScale;
        mCharacterScale.z = mCharacterHorizontalScale;
        mCursorReversed = 0;
        StartSoundId(SE_PLY_DOKAN_IN_OUT, NULL);
        mUnk_22ef = 1;
    } else {
        mCharacterModels[mCharacterIndex].StartAnimation(1, 0);
        mAnimationFreezeFlags = 0;
    }
    PTR_AT(CharacterModel, &mCharacterModels[mCharacterIndex], 4)->SetAnimationSpeed(animationSpeed);
    mOnGroundObjectIds[0] = 0;
    mPrevHeights[0] = mCursorPos.y;
    mIsCharacterInAir = 0;
    mFacingIndex = 0xff;
}

void WorldMap::AdvanceTravel() {
    if (mUnk_22ef != 0) {
        if (mCursorFrame > 0x1e000) {
            if (mCursorFrame < (mPlayerCursorNsbmdAndMoveNsbca.mFrameIndexCounter.GetFrameCount() - 30) << 12) {
                StartSoundIdUnlessRunning(SE_PLY_FOOTNOTE_DOKAN, NULL);
            }
        }
        if (mCursorFrame > mCursorEndFrame) {
            if (mCursorFrame == 0x1e000) {
                StartSoundId(SE_PLY_DOKAN_IN_OUT, NULL);
            }
        } else {
            if (mCursorFrame == (mPlayerCursorNsbmdAndMoveNsbca.mFrameIndexCounter.GetFrameCount() - 30) << 12) {
                StartSoundId(SE_PLY_DOKAN_IN_OUT, NULL);
            }
        }
    }
    if (AdvanceCursorFrameAndEmitters(3) == 0) {
        return;
    }
    s32 exitCount = 0;
    if (mState == WORLD_MAP_STATE_TRAVEL &&
        (u16) (gCurrentNodes[mDestinationNode].mBits & WORLD_MAP_NODE_BIT_COUNTS_OPEN_EXITS) != 0) {
        WorldMapNodeExit *nodeExit = gCurrentNodes[mDestinationNode].mRecords;
        for (;; nodeExit++) {
            if (nodeExit->mDestinationNodeIndex == WORLD_MAP_NODE_EXIT_LIST_END) {
                break;
            }
            if (nodeExit->mDestinationNodeIndex != (u8) gSaveCache.mCourseIndex) {
                s32 worldIndex = gSaveCache.mWorldIndex;
                s32 pathIndex = nodeExit->mPathIndex;
                if ((u8) (gSaveCache.mSecondEntryFlags.mFlagsByEntry[worldIndex][pathIndex] & 0x80) != 0 ||
                    (gCurrentPaths[pathIndex].mBits & WORLD_MAP_PATH_BIT_COUNT_GATED) != 0) {
                    mTakenExit = nodeExit;
                    exitCount++;
                }
            }
        }
    }
    if (exitCount == 1) {
        EnterTravel();
        return;
    }
    StartSoundId(SE_PLY_ARRIVE_POINT, NULL);
    FinishCursorFrame();
    SetState(WORLD_MAP_STATE_INPUT);
    gSaveCache.mCourseIndex = mDestinationNode;
    SetNodeKindFromNode(this, mDestinationNode);
    RefreshRoamingKindAndEnableHandlers();
    gWorldMapFlags = gWorldMapFlags & ~0x20;
    SetStuckWatchMode(gCurrentNodes[gSaveCache.mCourseIndex].mFlatItemIndex);
}

static inline WorldMapNode *GetCurrentNode(volatile u8 i) {
    return &gCurrentNodes[i];
}

BOOL WorldMap::AdvanceCursorFrameAndEmitters(s32 emitterMask) {
    s32 currentHeight = mCursorPos.y;
    s32 heightDelta = mPrevHeights[0];
    mPrevHeights[0] = currentHeight;
    heightDelta = currentHeight - heightDelta;
    if (mUnk_22ef == 0) {
        mAnimationFreezeFlags = mAnimationFreezeFlags & ~2;
        if (mIsCharacterInAir == 1) {
            if (mCharacterIndex == 0) {
                mAnimationFreezeFlags = mAnimationFreezeFlags | 2;
            }
            if (heightDelta < 0) {
                heightDelta = -heightDelta;
            }
            if (heightDelta < 16) {
                if ((emitterMask & 2) != 0) {
                    CreateEmitterAt(gInAirEmitterKinds[mIsTiny], &mCursorPos);
                }
                mIsCharacterInAir = 0;
            }
        } else {
            if (heightDelta > 16) {
                if ((emitterMask & 1) != 0) {
                    CreateEmitterAt(gInAirEmitterKinds[mIsTiny], &mCursorPos);
                }
                mIsCharacterInAir = 1;
                StartSoundId(SE_PLY_MAP_JUMP, NULL);
            } else {
                mOnGroundObjectIds[0] = KeepOrAddEmitterEntry(mOnGroundObjectIds[0], gOnGroundObjectKinds[mIsTiny],
                                                              mCursorPos, NULL, NULL, NULL, NULL);
            }
            if (PTR_AT(CharacterModel, &mCharacterModels[mCharacterIndex], 4)->DoesAnimationStepPassFrame(7) != 0 ||
                PTR_AT(CharacterModel, &mCharacterModels[mCharacterIndex], 4)->DoesAnimationStepPassFrame(0x26) != 0) {
                StartSoundId(gAnimationFrameSoundByWorld[gSaveCache.mWorldIndex], NULL);
            }
        }
    }
    BOOL reachedEnd = FALSE;
    if (mCursorFrame > mCursorEndFrame) {
        mCursorFrame = mCursorFrame - 0x1000;
        if (mCursorFrame <= mCursorEndFrame) {
            reachedEnd = TRUE;
        }
    } else {
        mCursorFrame = mCursorFrame + 0x1000;
        if (mCursorFrame >= mCursorEndFrame) {
            reachedEnd = TRUE;
        }
    }
    return reachedEnd;
}

void WorldMap::FinishCursorFrame() {
    mCursorFrame = mCursorEndFrame;
    mCharacterModels[mCharacterIndex].StartAnimation(0, 0);
    mAnimationFreezeFlags = 0;
    s32 characterScale = gCharacterScaleByPower[GetSlotPower(0)];
    mCharacterScale.x = characterScale;
    mCharacterScale.y = characterScale;
    mCharacterScale.z = characterScale;
}

void WorldMap::StartScriptedCursorPath() {
    if ((mScriptPairPtr[1] & 0x10) != 0) {
        mCursorReversed = 1;
    } else {
        mCursorReversed = 0;
    }
    mPlayerCursorNsbmdAndMoveNsbca.StartAnimation(gCurrentPaths[mScriptPairPtr[0]].mAnimationIndex, 0x40000000, 0x1000,
                                                  0);
    if (mCursorReversed != 0) {
        mCursorFrame = mPlayerCursorNsbmdAndMoveNsbca.mFrameIndexCounter.GetFrameCount() << 12;
        mCursorEndFrame = 0;
    } else {
        mCursorFrame = 0;
        mCursorEndFrame = mPlayerCursorNsbmdAndMoveNsbca.mFrameIndexCounter.GetFrameCount() << 12;
    }
    mOnGroundObjectIds[0] = 0;
    mPrevHeights[0] = mCursorPos.y + 0x20;
    mIsCharacterInAir = 1;
    mFacingIndex = 0xff;
    mUnk_22ef = 0;
}

void WorldMap::EnterScriptedTravel() {
    mScriptPairPtr = gCurrentScriptPairs[mScriptIndex];
    StartScriptedCursorPath();
    mCharacterScaleFactor = 0x1000 - (mPlayerCursorNsbmdAndMoveNsbca.mFrameIndexCounter.GetFrameCount() << 6);
    if (mCharacterScaleFactor < 0) {
        mCharacterScaleFactor = 0;
    }
    mCharacterModels[mCharacterIndex].StartAnimation(1, 0);
    PTR_AT(CharacterModel, &mCharacterModels[mCharacterIndex], 4)->SetAnimationSpeed(mCharacterAnimationSpeed);
    mStep = SCRIPTED_TRAVEL_START_BUILDING_ANIMATION;
}

void WorldMap::AdvanceScriptedTravel() {
    switch (mStep) {
        case SCRIPTED_TRAVEL_START_BUILDING_ANIMATION: {
            if (gIsMapHandlersEnabled == 0) {
                return;
            }
            s32 startBuildingAnimation = 0;
            if ((gWorldMapFlags & 0x200) == 0) {
                startBuildingAnimation = 1;
            }
            if ((u16) (gCurrentNodes[gSaveCache.mCourseIndex].mBits & WORLD_MAP_NODE_BIT_NEXT_WORLD_TRAVEL) != 0) {
                if ((gWorldMapFlags & 0x400) == 0) {
                    startBuildingAnimation = 1;
                }
            } else {
                startBuildingAnimation = 1;
            }
            if (startBuildingAnimation != 0) {
                u8 buildingIndex = mScriptPairPtr[1] & 3;
                s32 animationIndex = 2;
                if ((mBuildingFlags[buildingIndex] & 0x40) != 0) {
                    animationIndex = 3;
                }
                mBuildings[buildingIndex].StartAnimation(animationIndex, 0x40000000, 0x1000, 0);
                mBuildingFlags[buildingIndex] = mBuildingFlags[buildingIndex] | 8;
            }
            gIsCharacterModelDrawn = 1;
            mStep = SCRIPTED_TRAVEL_FOLLOW_SCRIPT_PATH;
            break;
        }
        case SCRIPTED_TRAVEL_FOLLOW_SCRIPT_PATH: {
            u8 scriptFlags = mScriptPairPtr[1];
            if ((scriptFlags & 4) != 0) {
                if (mCharacterScaleFactor != 0) {
                    mCharacterScaleFactor = mCharacterScaleFactor - 0x40;
                }
            } else if ((scriptFlags & 8) != 0) {
                if (mCharacterScaleFactor < 0x1000) {
                    mCharacterScaleFactor = mCharacterScaleFactor + 0x40;
                }
            }
            s32 scaleFactor = mCharacterScaleFactor;
            s32 characterScale = gCharacterScaleByPower[GetSlotPower(0)];
            mCharacterScale.x = MUL_FIXED12_ROUNDED(characterScale, scaleFactor);
            mCharacterScale.y = MUL_FIXED12_ROUNDED(characterScale, scaleFactor);
            mCharacterScale.z = MUL_FIXED12_ROUNDED(characterScale, scaleFactor);
            if (AdvanceCursorFrameAndEmitters(0) == 0) {
                return;
            }
            s32 nextWorldIndex = ComputeNextWorldIndex(gSaveCache.mWorldIndex);
            mScriptPairPtr = mScriptPairPtr + 2;
            if ((u16) (gCurrentNodes[gSaveCache.mCourseIndex].mBits & WORLD_MAP_NODE_BIT_NEXT_WORLD_TRAVEL) != 0) {
                if ((gWorldMapFlags & 0x100) != 0) {
                    if ((gWorldMapFlags & 0x200) != 0 ||
                        (u16) (gSaveCache.mWorldFlags.mWords[nextWorldIndex] & WORLD_FLAG_MAP_ENTERED) == 0) {
                        if (mScriptPairPtr[0] != 0xff) {
                            StartScriptedCursorPath();
                            mStep = SCRIPTED_TRAVEL_FOLLOW_SCRIPT_PATH;
                            CreateEmitterAt(gInAirEmitterKinds[mIsTiny], &mCursorPos);
                            return;
                        }
                    }
                }
            }
            if (mScriptPairPtr[0] != 0xff) {
                StartSoundId(SE_PLY_ARRIVE_POINT, NULL);
                CreateEmitterAt(gInAirEmitterKinds[mIsTiny], &mCursorPos);
            }
            FinishCursorFrame();
            if ((u16) (gCurrentNodes[gSaveCache.mCourseIndex].mBits & WORLD_MAP_NODE_BIT_NEXT_WORLD_TRAVEL) != 0 &&
                (gWorldMapFlags & 0x100) != 0 &&
                ((gWorldMapFlags & 0x200) != 0 ||
                 (u16) (gSaveCache.mWorldFlags.mWords[nextWorldIndex] & WORLD_FLAG_MAP_ENTERED) == 0)) {
                CombineWorldFlagBitAndRequestScene();
            } else {
                StartPendingMessage();
                SetState(WORLD_MAP_STATE_INPUT);
            }
            mStep = SCRIPTED_TRAVEL_DONE;
            break;
        }
        case SCRIPTED_TRAVEL_DONE:
            break;
    }
}

void WorldMap::EnterBuildingEntry() {
    mCursorReversed = 0;
    mScriptPairPtr = gCurrentScriptPairs[mScriptIndex];
    mPlayerCursorNsbmdAndMoveNsbca.StartAnimation(gCurrentPaths[mScriptPairPtr[0]].mAnimationIndex, 0x40000000, 0x1000,
                                                  0);
    mCursorFrame = 0;
    mCursorEndFrame = mPlayerCursorNsbmdAndMoveNsbca.mFrameIndexCounter.GetFrameCount() << 12;
    mCharacterScaleFactor = 0x1000;
    mCharacterModels[mCharacterIndex].StartAnimation(0, 0);
    PTR_AT(CharacterModel, &mCharacterModels[mCharacterIndex], 4)->SetAnimationSpeed(mCharacterAnimationSpeed);
    mOnGroundObjectIds[0] = 0;
    mPrevHeights[0] = mCursorPos.y + 0x20;
    mIsCharacterInAir = 1;
    mFacingIndex = 0xff;
    mTimer = 30;
    mUnk_22ef = 0;
    mStep = BUILDING_ENTRY_UNTIL_JUMP_TIMER;
}

void WorldMap::AdvanceBuildingEntry() {
    switch (mStep) {
        case BUILDING_ENTRY_UNTIL_JUMP_TIMER:
            mTimer = mTimer - 1;
            if (mTimer == 0) {
                StartSoundId(SE_PLY_MAP_JUMP, NULL);
                CreateEmitterAt(gInAirEmitterKinds[mIsTiny], &mCursorPos);
                mCharacterModels[mCharacterIndex].StartAnimation(1, 0);
                mStep = BUILDING_ENTRY_JUMP_ALONG_PATH;
            }
            break;
        case BUILDING_ENTRY_JUMP_ALONG_PATH: {
            u8 scriptFlags = mScriptPairPtr[1];
            if ((scriptFlags & 4) != 0) {
                if (mCharacterScaleFactor != 0) {
                    mCharacterScaleFactor = mCharacterScaleFactor - 0x40;
                }
            } else if ((scriptFlags & 8) != 0) {
                if (mCharacterScaleFactor < 0x1000) {
                    mCharacterScaleFactor = mCharacterScaleFactor + 0x40;
                }
            }
            s32 scaleFactor = mCharacterScaleFactor;
            s32 characterScale = gCharacterScaleByPower[GetSlotPower(0)];
            mCharacterScale.x = MUL_FIXED12_ROUNDED(characterScale, scaleFactor);
            mCharacterScale.y = MUL_FIXED12_ROUNDED(characterScale, scaleFactor);
            mCharacterScale.z = MUL_FIXED12_ROUNDED(characterScale, scaleFactor);
            if (AdvanceCursorFrameAndEmitters(0) != 0) {
                u8 buildingIndex = mScriptPairPtr[1] & 3;
                s32 animationIndex = 2;
                if ((mBuildingFlags[buildingIndex] & 0x40) != 0) {
                    animationIndex = 3;
                }
                mBuildings[buildingIndex].StartAnimation(animationIndex, 0x40000000, 0x1000, 0);
                mBuildingFlags[buildingIndex] = mBuildingFlags[buildingIndex] | 8;
                CreateBuildingEmitter(this, buildingIndex);
                StartSoundId(SE_OBJ_SHIRO_BOYON, NULL);
                mTimer = 20;
                gIsCharacterModelDrawn = 0;
                mStep = BUILDING_ENTRY_UNTIL_END_TIMER;
            }
            break;
        }
        case BUILDING_ENTRY_UNTIL_END_TIMER:
            mTimer = mTimer - 1;
            if (mTimer == 0) {
                gIsWorldMapTimerExpired = 1;
            }
            break;
    }
}

void WorldMap::EnterNodeOpen() {
    mCharacterModels[mCharacterIndex].StartAnimation(4, 0);
    mTimer = 20;
}

void WorldMap::AdvanceNodeOpen() {
    mTimer = mTimer - 1;
    if (mTimer == 0) {
        SetState(WORLD_MAP_STATE_LEAVE_TIMER);
    }
}

void WorldMap::StartRoamingPath(s32 roamingIndex, WorldMapNodeExit *worldMapNodeExit) {
    mRoamingModels[roamingIndex].StartAnimations(0);
    mRoamingCursorNsbmdAndMoveNsbca[roamingIndex].StartAnimation(
        gCurrentPaths[worldMapNodeExit->mPathIndex].mAnimationIndex, 0x40000000, 0xc00, 0);
    gSaveCache.mRoamingEntries.mEntries[gSaveCache.mWorldIndex][roamingIndex][0] =
        worldMapNodeExit->mDestinationNodeIndex;
    if ((worldMapNodeExit->mExitBits & WORLD_MAP_EXIT_BIT_CURSOR_REVERSED) != 0) {
        mRoamingFrame[roamingIndex] = mRoamingCursorNsbmdAndMoveNsbca[roamingIndex].mFrameIndexCounter.GetFrameCount()
                                      << 12;
        mRoamingEndFrame[roamingIndex] = 0;
        mRoamingReversedOrAbsent[roamingIndex] = 1;
    } else {
        mRoamingFrame[roamingIndex] = 0;
        mRoamingEndFrame[roamingIndex] =
            mRoamingCursorNsbmdAndMoveNsbca[roamingIndex].mFrameIndexCounter.GetFrameCount() << 12;
        mRoamingReversedOrAbsent[roamingIndex] = 0;
    }
}

void WorldMap::FinishRoamingPath(s32 roamingIndex) {
    mRoamingModels[roamingIndex].StartAnimations(1);
    if ((gCurrentNodes[gSaveCache.mRoamingEntries.mEntries[gSaveCache.mWorldIndex][roamingIndex][0]]
             .mRecords->mExitBits &
         0x40) == 0) {
        mRoamingFrame[roamingIndex] = 0;
    } else {
        mRoamingFrame[roamingIndex] = mRoamingCursorNsbmdAndMoveNsbca[roamingIndex].mFrameIndexCounter.GetFrameCount()
                                      << 12;
    }
    mRoamingEndFrame[roamingIndex] = mRoamingFrame[roamingIndex];
}

void WorldMap::EnterRoamingMove() {
    PickRoamingExits();
    for (s32 roamingIndex = 0; roamingIndex < 2; roamingIndex++) {
        if (mRoamingReversedOrAbsent[roamingIndex] >= 0) {
            mOnGroundObjectIds[roamingIndex] = 0;
            mPrevHeights[roamingIndex] = mRoamingPos[roamingIndex].y;
            mIsRoamingInAir[roamingIndex] = 0;
            mRoamingNextExitIndex[roamingIndex] = 1;
            u8 exitIndex = mRoamingExitIndices[roamingIndex][0];
            if (exitIndex != 0xff) {
                u8 nodeIndex = gSaveCache.mRoamingEntries.mEntries[gSaveCache.mWorldIndex][roamingIndex][0];
                WorldMapNodeExit *worldMapNodeExit = GetCurrentNode(nodeIndex)->mRecords + exitIndex;
                StartRoamingPath(roamingIndex, worldMapNodeExit);
            } else {
                FinishRoamingPath(roamingIndex);
            }
        }
    }
}

void WorldMap::AdvanceRoamingMove() {
    WorldMapNodeExit *nodeExit;
    if (gIsMapHandlersEnabled == 0) {
        return;
    }
    s32 allFinished;
    s32 walkSoundDue = 0;
    s32 moveSoundDue = 0;
    s32 roamingIndex = 0;
    allFinished = 1;
    for (; roamingIndex < 2; roamingIndex++) {
        if (mRoamingReversedOrAbsent[roamingIndex] >= 0 &&
            mRoamingFrame[roamingIndex] != mRoamingEndFrame[roamingIndex]) {
            s32 reachedEnd = 0;
            mIsRoamingMoving[roamingIndex] = 1;
            if (mRoamingKind[roamingIndex] == 0) {
                s32 currentHeight = mRoamingPos[roamingIndex].y;
                s32 heightDelta = currentHeight - mPrevHeights[roamingIndex];
                mPrevHeights[roamingIndex] = currentHeight;
                if (mIsRoamingInAir[roamingIndex] != 0) {
                    if (heightDelta < 0) {
                        heightDelta = -heightDelta;
                    }
                    if (heightDelta < 16) {
                        CreateEmitterAt(gInAirEmitterKinds[0], &mRoamingPos[roamingIndex]);
                        mIsRoamingInAir[roamingIndex] = 0;
                    }
                } else {
                    if (heightDelta > 16) {
                        CreateEmitterAt(gInAirEmitterKinds[0], &mRoamingPos[roamingIndex]);
                        mIsRoamingInAir[roamingIndex] = 1;
                    } else {
                        mOnGroundObjectIds[roamingIndex] =
                            KeepOrAddEmitterEntry(mOnGroundObjectIds[roamingIndex], gOnGroundObjectKinds[0],
                                                  mRoamingPos[roamingIndex], NULL, NULL, NULL, NULL);
                    }
                    u32 walkFramePosition =
                        mRoamingModels[roamingIndex].mBodyNsbmdAndNsbca.mFrameIndexCounter.mFramePosition;
                    if (walkFramePosition == 0x1000 || walkFramePosition == 0xe000) {
                        walkSoundDue = 1;
                    }
                }
            } else {
                u32 moveFramePosition =
                    mRoamingModels[roamingIndex].mBodyNsbmdAndNsbca.mFrameIndexCounter.mFramePosition;
                if (moveFramePosition == 0x1000 || moveFramePosition == 0xf000) {
                    moveSoundDue = 1;
                }
            }
            u32 entryNodeIndex = gSaveCache.mRoamingEntries.mEntries[gSaveCache.mWorldIndex][roamingIndex][0];
            s32 cameraDistance = gCameraTargetPos.x - mRoamingPos[roamingIndex].x;
            if (cameraDistance < 0) {
                cameraDistance = -cameraDistance;
            }
            cameraDistance = cameraDistance >> 12;
            if (cameraDistance < 192) {
                mRoamingFramePerCall[roamingIndex] = 0xc00;
            } else {
                s32 nodeDistance = gCameraTargetPos.x - (gCurrentNodePositionsAndReveals[entryNodeIndex].mPosX << 12);
                if (nodeDistance < 0) {
                    nodeDistance = -nodeDistance;
                }
                nodeDistance = (nodeDistance >> 12) - 192;
                if (nodeDistance < 0) {
                    nodeDistance = 0;
                }
                mRoamingFramePerCall[roamingIndex] = (nodeDistance / 64 + 1) * 0xc00;
            }
            if (mRoamingReversedOrAbsent[roamingIndex] != 0) {
                mRoamingFrame[roamingIndex] -= mRoamingFramePerCall[roamingIndex];
                if (mRoamingFrame[roamingIndex] > mRoamingEndFrame[roamingIndex]) {
                    allFinished = 0;
                } else {
                    mRoamingFrame[roamingIndex] = mRoamingEndFrame[roamingIndex];
                    reachedEnd = 1;
                }
            } else {
                mRoamingFrame[roamingIndex] += mRoamingFramePerCall[roamingIndex];
                if (mRoamingFrame[roamingIndex] < mRoamingEndFrame[roamingIndex]) {
                    allFinished = 0;
                } else {
                    mRoamingFrame[roamingIndex] = mRoamingEndFrame[roamingIndex];
                    reachedEnd = 1;
                }
            }
            if (reachedEnd != 0) {
                s32 nextExitIndex = mRoamingNextExitIndex[roamingIndex];
                if (nextExitIndex < 2 && mRoamingExitIndices[roamingIndex][nextExitIndex] != 0xff) {
                    mRoamingNextExitIndex[roamingIndex] = nextExitIndex + 1;
                    nodeExit = *((WorldMapNodeExit *volatile *) (&gCurrentNodes[entryNodeIndex].mRecords));
                    StartRoamingPath(roamingIndex, nodeExit + mRoamingExitIndices[roamingIndex][nextExitIndex]);
                    allFinished = 0;
                } else {
                    if (mRoamingKind[roamingIndex] == 0) {
                        mRoamingModels[roamingIndex].StartAnimations(1);
                        if (mRoamingExtraSpeedPerCall[roamingIndex] < 0) {
                            mRoamingFacingAngle[roamingIndex] = -0x4000;
                        } else {
                            mRoamingFacingAngle[roamingIndex] = 0x4000;
                        }
                        mUnk_2298[roamingIndex] = 0;
                    }
                    mIsRoamingMoving[roamingIndex] = 0;
                }
            }
        }
    }

    if (walkSoundDue != 0) {
        StartSoundId(SE_EMY_HMBR_WALK, NULL);
    }
    if (moveSoundDue != 0) {
        StartSoundId(SE_OBJ_PTBK_MOVE, NULL);
    }
    if (allFinished == 0) {
        return;
    }
    RefreshRoamingKindAndEnableHandlers();
    if (TryEnterAppearKinokoState() == 0) {
        StartPendingMessage();
        if (TryEnterScriptedTravelState() == 0) {
            SetState(WORLD_MAP_STATE_INPUT);
        }
    }
    gWorldMapFlags = gWorldMapFlags & ~0x40;
}

void WorldMap::EnterRemoveRoaming() {
    for (s32 roamingIndex = 0; roamingIndex < 2; roamingIndex++) {
        if ((u8) gSaveCache.mCourseIndex ==
            gSaveCache.mRoamingEntries.mEntries[gSaveCache.mWorldIndex][roamingIndex][0]) {
            gSaveCache.mRoamingEntries.mEntries[gSaveCache.mWorldIndex][roamingIndex][0] = 0xff;
            mRoamingReversedOrAbsent[roamingIndex] = -1;
        }
    }
}

void WorldMap::AdvanceRemoveRoaming() {
    SetState(WORLD_MAP_STATE_INPUT);
}

void WorldMap::RefreshCameraTarget(s32 nodeIndex) {
    s32 otherNodeIndex = gSaveCache.mCourseIndex;
    s32 nodeX = gCurrentNodePositionsAndReveals[nodeIndex].mPosX << 12;
    s32 cameraNodeIndex = gCurrentNodes[otherNodeIndex].mCameraNodeIndex;
    if (cameraNodeIndex != 0) {
        otherNodeIndex = cameraNodeIndex;
    }
    s32 otherNodeX = gCurrentNodePositionsAndReveals[otherNodeIndex].mPosX << 12;
    s32 horizontalDistance = nodeX - otherNodeX;
    if (horizontalDistance > 0) {
        mCameraTargetHorizontal = otherNodeX + horizontalDistance / 2;
        horizontalDistance = horizontalDistance / 2;
    } else {
        horizontalDistance = -horizontalDistance;
        mCameraTargetHorizontal = otherNodeX - horizontalDistance / 2;
        horizontalDistance = horizontalDistance / 2;
    }
    mCameraDepth = 0;
    s32 nodeZ = gCurrentNodePositionsAndReveals[nodeIndex].mPosZ << 12;
    s32 otherNodeZ = gCurrentNodePositionsAndReveals[otherNodeIndex].mPosZ << 12;
    mCameraTargetDepth = otherNodeZ + (nodeZ - otherNodeZ) / 2;
    if (horizontalDistance <= 0x28000) {
        mCameraTargetVertical = 0xa00;
    } else if (horizontalDistance <= 0x48000) {
        mCameraTargetVertical = 0xc00;
    } else if (horizontalDistance <= 0x68000) {
        mCameraTargetVertical = 0xe00;
    } else if (horizontalDistance <= 0x88000) {
        mCameraTargetVertical = 0x1100;
    } else if (horizontalDistance <= 0xa8000) {
        mCameraTargetVertical = 0x1400;
    } else if (horizontalDistance <= 0xc8000) {
        mCameraTargetVertical = 0x1800;
    } else {
        mCameraTargetVertical = 0x1c00;
    }
}

void WorldMap::EnterRevealPaths() {
    RefreshCameraTarget(mFocusNodeIndex);
    mStep = REVEAL_PATHS_APPROACH_CAMERA_TARGET;
}

void WorldMap::AdvanceRevealPaths() {
    if (gIsMapHandlersEnabled == 0) {
        return;
    }
    if (mIsBuildingAnimationDone == 0) {
        return;
    }
    Vector current;
    Vector target;
    switch (mStep) {
        case REVEAL_PATHS_APPROACH_CAMERA_TARGET: {
            current.x = gCameraHorizontal;
            current.y = gViewOffsetZScale;
            current.z = mCameraDepth;
            target.x = mCameraTargetHorizontal;
            target.y = mCameraTargetVertical;
            target.z = mCameraTargetDepth;
            s32 cameraRemaining = current.ApproachTarget(&target, mApproachSpeed.x, mApproachSpeed.y, mApproachSpeed.z);
            gCameraHorizontal = current.x;
            gViewOffsetZScale = current.y;
            mCameraDepth = current.z;
            if (cameraRemaining == 0) {
                for (s32 revealIndex = 0; revealIndex < 2; revealIndex++) {
                    mRevealObjects[revealIndex].mObjectId = 0;
                    mRevealObjects[revealIndex].mUnk_04 = 0;
                }
                mUnk_2220 = 60;
                mStep = REVEAL_PATHS_UPDATE_REVEAL_OBJECTS;
                StartSoundId(SE_SYS_NEW_POINT, NULL);
            }
            break;
        }
        case REVEAL_PATHS_UPDATE_REVEAL_OBJECTS:
            UpdateRevealObjects();
            mUnk_2220 = mUnk_2220 - 1;
            if (mUnk_2220 == 0) {
                RefreshNodePointIndices(1);
                mUnk_2220 = 20;
                mStep = REVEAL_PATHS_UNTIL_NEW_ROAD_TIMER;
            }
            break;
        case REVEAL_PATHS_UNTIL_NEW_ROAD_TIMER:
            mUnk_2220 = mUnk_2220 - 1;
            if (mUnk_2220 == 0) {
                StartSoundId(SE_OBJ_NEW_ROAD, NULL);
                mPathRevealIndex = 0;
                mTimer = 1;
                mStep = REVEAL_PATHS_ADVANCE_PATH_REVEAL;
            }
            break;
        case REVEAL_PATHS_ADVANCE_PATH_REVEAL:
            if (AdvancePathReveal() != 0) {
                mUnk_2220 = 30;
                mStep = REVEAL_PATHS_UNTIL_PATH_REVEAL_TIMER;
            }
            break;
        case REVEAL_PATHS_UNTIL_PATH_REVEAL_TIMER:
            mUnk_2220 = mUnk_2220 - 1;
            if (mUnk_2220 == 0) {
                mStep = REVEAL_PATHS_APPROACH_CURSOR_CAMERA;
            }
            break;
        case REVEAL_PATHS_APPROACH_CURSOR_CAMERA: {
            current.x = gCameraHorizontal;
            current.y = gViewOffsetZScale;
            current.z = mCameraDepth;
            target.x = mCursorPos.x;
            target.y = 0x1000;
            target.z = 0;
            s32 cursorCameraRemaining =
                current.ApproachTarget(&target, mApproachSpeed.x, mApproachSpeed.y, mApproachSpeed.z);
            gCameraHorizontal = current.x;
            gViewOffsetZScale = current.y;
            mCameraDepth = current.z;
            if (cursorCameraRemaining == 0) {
                if (TryEnterRoamingMoveState() == 0) {
                    if (TryEnterAppearKinokoState() == 0) {
                        StartPendingMessage();
                        if (TryEnterScriptedTravelState() == 0) {
                            SetState(WORLD_MAP_STATE_INPUT);
                        }
                    }
                }
            }
            break;
        }
    }
}

BOOL WorldMap::AdvancePathReveal() {
    if (mTimer != 0) {
        mTimer = mTimer - 1;
        if (mTimer == 0) {
            mTimer = 2;
            mPathRevealIndex = mPathRevealIndex + 1;
            s32 worldIndex = gSaveCache.mWorldIndex;
            if (gPathRevealAlphas[mPathRevealIndex] != 0) {
                for (s32 i = 0; i < gCurrentPathCount; i++) {
                    if ((u8) (gSaveCache.mSecondEntryFlags.mFlagsByEntry[worldIndex][(u8) i] & 0x20) != 0) {
                        mPathAlphas[i] = gPathRevealAlphas[mPathRevealIndex];
                    }
                }
            } else {
                s32 pathIndex;
                s32 pathCount = gCurrentPathCount;
                for (pathIndex = 0; pathIndex < pathCount; pathIndex++) {
                    if ((u8) (gSaveCache.mSecondEntryFlags.mFlagsByEntry[worldIndex][(u8) pathIndex] & 0x20) != 0) {
                        gSaveCache.mSecondEntryFlags.mFlagsByEntry[worldIndex][(u8) pathIndex] =
                            gSaveCache.mSecondEntryFlags.mFlagsByEntry[worldIndex][(u8) pathIndex] & ~0x20;
                        gSaveCache.mSecondEntryFlags.mFlagsByEntry[worldIndex][(u8) pathIndex] =
                            gSaveCache.mSecondEntryFlags.mFlagsByEntry[worldIndex][(u8) pathIndex] | 0x40;
                    }
                }
                mTimer = 0;
                return TRUE;
            }
        }
    }
    return FALSE;
}

void WorldMap::EnterRemoveKinoko() {
    mUnk_22ef = 1;
    mTimer = 10;
    mCurveIndexOrChoice = 0;
    mStep = REMOVE_KINOKO_UNTIL_REMOVE_TIMER;
}

void WorldMap::AdvanceRemoveKinoko() {
    if (gIsMapHandlersEnabled == 0) {
        return;
    }
    switch (mStep) {
        case REMOVE_KINOKO_UNTIL_REMOVE_TIMER:
            mTimer = mTimer - 1;
            if (mTimer != 0) {
                return;
            }
            for (s32 i = 0; i < 8; i++) {
                if ((mKinokoFlags[i] & 4) != 0) {
                    u8 nodeKind = gCurrentNodes[gCurrentKinokoPositions[i].mNodeIndex].mKind;
                    s32 emitterSetIndex = -1;
                    if (nodeKind == 0) {
                        emitterSetIndex = gSaveCache.mFirstEntryFlags.mFlagsByEntry[gSaveCache.mWorldIndex][0] & 3;
                    } else if (nodeKind >= 17 && nodeKind <= 19) {
                        emitterSetIndex = nodeKind - 17;
                    }
                    if (emitterSetIndex >= 0) {
                        for (s32 emitterIndex = 0; emitterIndex < 3; emitterIndex++) {
                            CreateEmitterAt(gKinokoEmitterKinds[emitterSetIndex][emitterIndex], &mKinokoPos[i]);
                        }
                    }
                }
            }
            mCurveIndexOrChoice = 0;
            mStep = REMOVE_KINOKO_SHRINK_BY_CURVE;
            StartSoundId(SE_OBJ_KINO_HOUSE_DISAPP, NULL);
            break;
        case REMOVE_KINOKO_SHRINK_BY_CURVE: {
            s32 removeScale = gKinokoRemoveScales[mCurveIndexOrChoice];
            if (removeScale != -1) {
                mCurveScale.x = removeScale;
                mCurveScale.y = removeScale;
                mCurveScale.z = removeScale;
                mCurveIndexOrChoice = mCurveIndexOrChoice + 1;
                return;
            }
            mCurveScale.x = 0;
            mCurveScale.y = 0;
            mCurveScale.z = 0;
            for (s32 i = 0; i < 8; i++) {
                u8 flags = mKinokoFlags[i];
                if ((flags & 4) != 0) {
                    if ((flags & 8) != 0) {
                        mKinokoFlags[i] = 0;
                    } else {
                        mKinokoFlags[i] = flags & ~1;
                    }
                }
            }
            mStep = REMOVE_KINOKO_UNTIL_END_TIMER;
            mTimer = 30;
            break;
        }
        case REMOVE_KINOKO_UNTIL_END_TIMER:
            mTimer = mTimer - 1;
            if (mTimer != 0) {
                return;
            }
            RefreshNodePointIndices(1);
            if (TryEnterRoamingMoveState() != 0) {
                return;
            }
            if (TryEnterScriptedTravelState() != 0) {
                return;
            }
            SetState(WORLD_MAP_STATE_INPUT);
            break;
    }
}

void WorldMap::EnterAppearKinoko() {
    mTimer = 10;
    mStep = APPEAR_KINOKO_UNTIL_START_TIMER;
}

void WorldMap::AdvanceAppearKinoko() {
    Vector emitterPos;
    if (gIsMapHandlersEnabled != 0) {
        switch (mStep) {
            case APPEAR_KINOKO_UNTIL_START_TIMER:
                mTimer = mTimer - 1;
                if (mTimer == 0) {
                    mStep = APPEAR_KINOKO_APPROACH_KINOKO_CAMERA;
                }
                break;
            case APPEAR_KINOKO_APPROACH_KINOKO_CAMERA:
                if (ApproachTargetValueByFraction(&gCameraHorizontal, mKinokoPos[mKinokoIndex].x, mApproachSpeed.x,
                                                  mApproachSpeed.y, mApproachSpeed.z) == 0) {
                    mTimer = 30;
                    mStep = APPEAR_KINOKO_UNTIL_EMITTER_TIMER;
                }
                break;
            case APPEAR_KINOKO_UNTIL_EMITTER_TIMER:
                mTimer = mTimer - 1;
                if (mTimer == 0) {
                    Vector *kinokoPos = &mKinokoPos[mKinokoIndex];
                    emitterPos.x = kinokoPos->x;
                    emitterPos.y = kinokoPos->y;
                    emitterPos.z = kinokoPos->z;
                    s32 emitterSetIndex = gSaveCache.mFirstEntryFlags.mFlagsByEntry[gSaveCache.mWorldIndex][0] & 3;
                    for (s32 emitterIndex = 0; emitterIndex < 3; emitterIndex++) {
                        CreateEmitterAt(gKinokoEmitterKinds[emitterSetIndex][emitterIndex], &emitterPos);
                    }
                    mCurveIndexOrChoice = 0;
                    mStep = APPEAR_KINOKO_GROW_BY_CURVE;
                    StartSoundId(SE_OBJ_KINO_HOUSE_APP, NULL);
                }
                break;
            case APPEAR_KINOKO_GROW_BY_CURVE: {
                s32 curveHorizontal = gCurveHorizontalValues[mCurveIndexOrChoice];
                if (curveHorizontal != -1) {
                    mCurveScale.x = curveHorizontal;
                    mCurveScale.y = gCurveYValues[mCurveIndexOrChoice];
                    mCurveScale.z = gCurveHorizontalValues[mCurveIndexOrChoice];
                    mCurveIndexOrChoice = mCurveIndexOrChoice + 1;
                } else {
                    mCurveScale.x = 0x1000;
                    mCurveScale.y = 0x1000;
                    mCurveScale.z = 0x1000;
                    mKinokoFlags[mKinokoIndex] = mKinokoFlags[mKinokoIndex] | 0x10;
                    mTimer = 30;
                    mStep = APPEAR_KINOKO_REFRESH_NODES_UNTIL_TIMER;
                }
                break;
            }
            case APPEAR_KINOKO_REFRESH_NODES_UNTIL_TIMER:
                mTimer = mTimer - 1;
                if (mTimer == 20) {
                    RefreshNodePointIndices(1);
                }
                if (mTimer == 0) {
                    mStep = APPEAR_KINOKO_APPROACH_CURSOR_CAMERA;
                }
                break;
            case APPEAR_KINOKO_APPROACH_CURSOR_CAMERA:
                if (ApproachTargetValueByFraction(&gCameraHorizontal, mCursorPos.x, mApproachSpeed.x, mApproachSpeed.y,
                                                  mApproachSpeed.z) == 0) {
                    mTimer = 1;
                    mStep = APPEAR_KINOKO_UNTIL_END_TIMER;
                }
                break;
            case APPEAR_KINOKO_UNTIL_END_TIMER:
                mTimer = mTimer - 1;
                if (mTimer == 0) {
                    StartPendingMessage();
                    if (TryEnterScriptedTravelState() == 0) {
                        SetState(WORLD_MAP_STATE_INPUT);
                    }
                }
                break;
        }
    }
}

void WorldMap::NopEnterScrollView() {}

void WorldMap::AdvanceScrollView() {
    gIsWorldTouchEnabled = 1;
    gIsScrolling = 0;
    mScrollIndicatorFlags = 3;
    u16 pressedBits = gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits;
    s32 worldIndex = gSaveCache.mWorldIndex;
    s32 leaveScrollView = 0;
    if ((pressedBits & 0xcfb) != 0) {
        leaveScrollView = 1;
    } else {
        u16 downBits = gParticipantInputBits[gOwnParticipantInputIndex].mDownBits;
        if ((downBits & 0x200) != 0) {
            mScrollIndicatorFlags = 1;
            s32 decreasedHorizontal = gCameraHorizontal - mScrollApproachSpeed.x;
            gCameraHorizontal = decreasedHorizontal;
            if (decreasedHorizontal < GetTargetMinHorizontal(worldIndex)) {
                gCameraHorizontal = GetTargetMinHorizontal(worldIndex);
            }
            gIsScrolling = 1;
        } else if ((downBits & 0x100) != 0) {
            mScrollIndicatorFlags = 2;
            s32 increasedHorizontal = gCameraHorizontal + mScrollApproachSpeed.x;
            gCameraHorizontal = increasedHorizontal;
            if (increasedHorizontal > GetTargetMaxHorizontal(worldIndex)) {
                gCameraHorizontal = GetTargetMaxHorizontal(worldIndex);
            }
            gIsScrolling = 1;
        }
    }
    if (leaveScrollView != 0) {
        StartSoundId(SE_SYS_BACK, NULL);
        mScrollIndicatorFlags = 0;
        SetState(WORLD_MAP_STATE_APPROACH_CURSOR);
    }
    mScrollIndicatorAngle = mScrollIndicatorAngle + 0xccc;
    s32 indicatorOffset = MUL_FIXED12_ROUNDED(FX_SinIdx(mScrollIndicatorAngle), 4);
    mScrollIndicatorOffset.mX = indicatorOffset;
    mScrollIndicatorOffset.mY = indicatorOffset;
}

void WorldMap::NopEnterApproachCursor() {}

void WorldMap::AdvanceApproachCursor() {
    gIsWorldTouchEnabled = 1;
    if (ApproachTargetValueByFraction(&gCameraHorizontal, mCursorPos.x, mScrollApproachSpeed.y, mScrollApproachSpeed.z,
                                      mScrollApproachSpeed.x) != 0) {
        return;
    }
    mDirectionHoldTimer = 0;
    gIsMapHandlersEnabled = 1;
    SetState(WORLD_MAP_STATE_INPUT);
}

void WorldMap::EnterScriptedCursor() {
    gIsCharacterModelDrawn = 0;
    if (mIsPathRevealPending != 0) {
        gWorldMapFlags = gWorldMapFlags | 8;
    }
}

void WorldMap::AdvanceScriptedCursor() {
    if ((gWorldMapFlags & 0x10) != 0) {
        u8 buildingIndex = gBuildingIndex;
        gWorldMapFlags = gWorldMapFlags & ~0x10;
        mBuildings[buildingIndex].StartAnimation(2, 0x40000000, 0x1000, 0);
        mBuildingFlags[buildingIndex] = mBuildingFlags[buildingIndex] | 0x10;
        CreateBuildingEmitter(this, buildingIndex);
        StartSoundId(SE_OBJ_SHIRO_BOYON, NULL);
    }
    if ((gWorldMapFlags & 4) == 0) {
        return;
    }
    if (mScriptIndex == 0) {
        if (gSaveCache.mWorldIndex != 0) {
            mHasPendingMessage = 1;
        }
    } else {
        mHasPendingMessage = 1;
    }
    gIsTargetFromCameraHorizontal = 0;
    if (TryEnterRevealPathsState(gCameraHorizontal) != 0) {
        return;
    }
    if ((u16) (gCurrentNodes[gSaveCache.mCourseIndex].mBits & WORLD_MAP_NODE_BIT_NEXT_WORLD_TRAVEL) != 0) {
        SetState(WORLD_MAP_STATE_SCRIPTED_TRAVEL);
        return;
    }
    if (TryEnterRoamingMoveState() != 0) {
        return;
    }
    if (TryEnterAppearKinokoState() != 0) {
        return;
    }
    StartPendingMessage();
    if (TryEnterScriptedTravelState() != 0) {
        return;
    }
    SetState(WORLD_MAP_STATE_INPUT);
}

void WorldMap::EnterScriptedTravelTimer() {
    mTimer = 64;
}

void WorldMap::AdvanceScriptedTravelTimer() {
    mTimer = mTimer - 1;
    if (mTimer != 0) {
        return;
    }
    SetState(WORLD_MAP_STATE_SCRIPTED_TRAVEL);
}

void WorldMap::EnterRemoveDragon() {
    mUnk_20f4 = mDragonPos[mDragonIndex].y;
    mVelocity.y = 0x2000;
    mTargetVelocity.y = -0x4000;
    mVerticalAcceleration = -0x100;
    CreateEmitterAt(2, &mDragonPos[mDragonIndex]);
    CreateEmitterAt(3, &mDragonPos[mDragonIndex]);
    StartSoundId(SE_OBJ_STAR_COIN_BOARD, NULL);
    mTimer = 20;
    mUnk_22ef = 3;
    RefreshCameraTarget(mFocusNodeIndex);
    mStep = REMOVE_DRAGON_UNTIL_FLAGS_TIMER;
    mHasPendingMessage = 8;
}

void WorldMap::AdvanceRemoveDragon() {
    Vector current;
    Vector target;
    switch (mStep) {
        case REMOVE_DRAGON_UNTIL_FLAGS_TIMER:
            mTimer = mTimer - 1;
            if (mTimer == 0) {
                mTimer = 40;
                gSaveCache.mSecondEntryFlags.mFlagsByEntry[gSaveCache.mWorldIndex][(u8) mDragonNodeIndex] |= 0xa0;
                gSaveCache.mSecondTotal = ComputeSecondTotalAndCombineFlags();
                CountSecondHighBitsAndCombineFlags();
                mStep = REMOVE_DRAGON_UNTIL_CAMERA_TIMER;
            }
            break;
        case REMOVE_DRAGON_UNTIL_CAMERA_TIMER:
            mTimer = mTimer - 1;
            if (mTimer == 0) {
                mStep = REMOVE_DRAGON_APPROACH_CAMERA_TARGET;
            }
            break;
        case REMOVE_DRAGON_APPROACH_CAMERA_TARGET: {
            current.x = gCameraHorizontal;
            current.y = gViewOffsetZScale;
            current.z = mCameraDepth;
            target.x = mCameraTargetHorizontal;
            target.y = mCameraTargetVertical;
            target.z = mCameraTargetDepth;
            s32 cameraRemaining = current.ApproachTarget(&target, mApproachSpeed.x, mApproachSpeed.y, mApproachSpeed.z);
            gCameraHorizontal = current.x;
            gViewOffsetZScale = current.y;
            mCameraDepth = current.z;
            if (cameraRemaining == 0) {
                StartSoundId(SE_OBJ_BOARD_OFF, NULL);
                mStep = REMOVE_DRAGON_PLAY_ANIMATION;
            }
            break;
        }
        case REMOVE_DRAGON_PLAY_ANIMATION:
            mMapDragonNsbca[mDragonIndex].AdvanceAnimationFrame();
            if (mMapDragonNsbca[mDragonIndex].mFrameCounter.IsAtEnd() != 0) {
                CreateEmitterAt(0, &mDragonPos[mDragonIndex]);
                CreateEmitterAt(1, &mDragonPos[mDragonIndex]);
                CountSecondHighBitsAndCombineFlags();
                mDragonVisible[mDragonIndex] = 0;
                for (s32 i = 0; i < 2; i++) {
                    mRevealObjects[i].mObjectId = 0;
                    mRevealObjects[i].mUnk_04 = 0;
                }
                mUnk_2220 = 60;
                mStep = REMOVE_DRAGON_UPDATE_REVEAL_OBJECTS;
                StartSoundId(SE_OBJ_BOARD_DISAPP, NULL);
                StartSoundId(SE_SYS_NEW_POINT, NULL);
            }
            break;
        case REMOVE_DRAGON_UPDATE_REVEAL_OBJECTS:
            UpdateRevealObjects();
            mUnk_2220 = mUnk_2220 - 1;
            if (mUnk_2220 == 0) {
                RefreshNodePointIndices(1);
                mUnk_2220 = 20;
                mStep = REMOVE_DRAGON_UNTIL_NEW_ROAD_TIMER;
            }
            break;
        case REMOVE_DRAGON_UNTIL_NEW_ROAD_TIMER:
            mUnk_2220 = mUnk_2220 - 1;
            if (mUnk_2220 == 0) {
                StartSoundId(SE_OBJ_NEW_ROAD, NULL);
                mPathRevealIndex = 0;
                mTimer = 1;
                mStep = REMOVE_DRAGON_ADVANCE_PATH_REVEAL;
            }
            break;
        case REMOVE_DRAGON_ADVANCE_PATH_REVEAL:
            if (AdvancePathReveal() != 0) {
                mUnk_2220 = 30;
                mStep = REMOVE_DRAGON_UNTIL_PATH_REVEAL_TIMER;
            }
            break;
        case REMOVE_DRAGON_UNTIL_PATH_REVEAL_TIMER:
            mUnk_2220 = mUnk_2220 - 1;
            if (mUnk_2220 == 0) {
                mStep = REMOVE_DRAGON_APPROACH_CURSOR_CAMERA;
            }
            break;
        case REMOVE_DRAGON_APPROACH_CURSOR_CAMERA: {
            current.x = gCameraHorizontal;
            current.y = gViewOffsetZScale;
            current.z = mCameraDepth;
            target.x = mCursorPos.x;
            target.y = 0x1000;
            target.z = 0;
            s32 cursorCameraRemaining =
                current.ApproachTarget(&target, mApproachSpeed.x, mApproachSpeed.y, mApproachSpeed.z);
            gCameraHorizontal = current.x;
            gViewOffsetZScale = current.y;
            mCameraDepth = current.z;
            if (cursorCameraRemaining == 0) {
                gIsMapHandlersEnabled = 1;
                StartPendingMessage();
                SetState(WORLD_MAP_STATE_INPUT);
            }
            break;
        }
    }
}

void WorldMap::EnterRequirementMessage() {
    mTimer = 30;
    gWindowScale = 0;
    mStep = REQUIREMENT_MESSAGE_UNTIL_OPEN_TIMER;
}

void WorldMap::AdvanceRequirementMessage() {
    u32 requiredCount;
    switch (mStep) {
        case REQUIREMENT_MESSAGE_UNTIL_OPEN_TIMER: {
            mTimer = mTimer - 1;
            if (mTimer != 0) {
                return;
            }
            requiredCount = mRequiredCount;
            requiredCount = (s32) requiredCount;
            GetTextRenderer()->mNumberText.WriteDecimal(requiredCount);
            if (mIsRequirementMet != 0) {
                gWindowDrawMode = 2;
                gCanvasMessageIndex = -1;
                CreateWorldMapCanvasIfLayoutChanged(6, 1, gWorldMapMessageFile);
                gIsRequirementMet = 1;
            } else {
                gWindowDrawMode = 4;
                CreateWorldMapCanvasIfLayoutChanged(10, 0, gWorldMapMessageFile);
            }
            StartSoundId(SE_SYS_WINDOW_OPEN, NULL);
            mStep = REQUIREMENT_MESSAGE_GROW_WINDOW;
            break;
        }

        case REQUIREMENT_MESSAGE_GROW_WINDOW:
            gWindowScale = gWindowScale + 0x200;
            if (gWindowScale >= 0x1000) {
                gWindowScale = 0x1000;
                mStep = REQUIREMENT_MESSAGE_UNTIL_ANSWERED;
            }
            break;

        case REQUIREMENT_MESSAGE_UNTIL_ANSWERED:
            if (mIsRequirementMet != 0) {
                s32 choiceResult = 0;
                u8 selectedChoice = gSelectedChoiceIndex;
                if ((gRepeatBits[0] & 0x10) != 0 && selectedChoice == 0 ||
                    (gRepeatBits[0] & 0x20) != 0 && selectedChoice == 1) {
                    StartSoundId(SE_SYS_CURSOR, NULL);
                    selectedChoice = selectedChoice ^ 1;
                    gSelectedChoiceIndex = selectedChoice;
                }
                u16 pressedBits = gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits;
                if ((pressedBits & 1) != 0) {
                    StartSoundId(SE_SYS_DECIDE, NULL);
                    if (selectedChoice != 0) {
                        choiceResult = 2;
                    } else {
                        choiceResult = 1;
                    }
                } else if ((pressedBits & 2) != 0) {
                    StartSoundId(SE_SYS_DECIDE, NULL);
                    choiceResult = 2;
                }
                if (choiceResult == 1) {
                    StartSoundId(SE_SYS_WINDOW_CLOSE, NULL);
                    mStep = REQUIREMENT_MESSAGE_SHRINK_WINDOW;
                    mCurveIndexOrChoice = 1;
                } else if (choiceResult == 2) {
                    StartSoundId(SE_SYS_WINDOW_CLOSE, NULL);
                    mStep = REQUIREMENT_MESSAGE_SHRINK_WINDOW;
                    mCurveIndexOrChoice = 0;
                }
            } else {
                u16 pressedBits = gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits;
                if ((pressedBits & 1) != 0 || (pressedBits & 2) != 0) {
                    StartSoundId(SE_SYS_DECIDE, NULL);
                    mStep = REQUIREMENT_MESSAGE_SHRINK_WINDOW;
                    mCurveIndexOrChoice = 0;
                }
            }
            break;

        case REQUIREMENT_MESSAGE_SHRINK_WINDOW:
            gWindowScale = gWindowScale - 0x200;
            if (gWindowScale <= 0) {
                gWindowScale = 0;
                gWindowDrawMode = 0;
                gIsRequirementMet = 0;
                if (mCurveIndexOrChoice != 0) {
                    gCameraHorizontal = gCurrentNodePositionsAndReveals[gSaveCache.mCourseIndex].mPosX << 12;
                    SetState(WORLD_MAP_STATE_REMOVE_DRAGON);
                } else {
                    gIsMapHandlersEnabled = 1;
                    SetState(WORLD_MAP_STATE_INPUT);
                }
            }
            break;
    }
}

void WorldMap::EnterBridge() {
    mStep = BRIDGE_UNTIL_START_TIMER;
    mUnk_2220 = 60;
    mUnk_20f4 = 0;
    mUnk_22f7 = 1;
    mUnk_22ef = 0;
}

void WorldMap::AdvanceBridge() {
    switch (mStep) {
        case BRIDGE_UNTIL_START_TIMER:
            if (mUnk_2220 != 0) {
                mUnk_2220 = mUnk_2220 - 1;
                if (mUnk_2220 == 0) {
                    mUnk_2220 = 180;
                    mStep = BRIDGE_RAISE_SHAKE_UNTIL_TIMER;
                }
            }
            break;
        case BRIDGE_RAISE_SHAKE_UNTIL_TIMER:
            mUnk_20f4 = mUnk_20f4 + 0x80;
            if (mUnk_20f4 > 0x3000) {
                mUnk_20f4 = 0x3000;
            }
            if (mUnk_2220 != 0) {
                mUnk_2220 = mUnk_2220 - 1;
                if (mUnk_2220 == 0) {
                    mBridgeFlags = mBridgeFlags | 6;
                    mStep = BRIDGE_ADVANCE_CAMERA_UNTIL_LIMIT;
                    for (s32 emitterIndex = 0; emitterIndex < 8; emitterIndex++) {
                        CreateEmitterAt(gBridgeEmitterKinds[emitterIndex], &mBridgePos);
                    }
                }
            }
            break;
        case BRIDGE_ADVANCE_CAMERA_UNTIL_LIMIT:
            mUnk_20f4 = mUnk_20f4 - 0x80;
            if (mUnk_20f4 < 0x2000) {
                mUnk_20f4 = 0x2000;
            }
            gCameraHorizontal = gCameraHorizontal + 0x1000;
            if (gCameraHorizontal >= 0x190000) {
                gCameraHorizontal = 0x190000;
                mUnk_2220 = 60;
                mStep = BRIDGE_UNTIL_BRIDGE_ANIMATION_END;
            }
            break;
        case BRIDGE_UNTIL_BRIDGE_ANIMATION_END:
            if ((mBridgeFlags & 8) != 0) {
                mStep = BRIDGE_LOWER_SHAKE_UNTIL_TIMER;
                mUnk_2220 = 60;
            }
            break;
        case BRIDGE_LOWER_SHAKE_UNTIL_TIMER:
            mUnk_20f4 = mUnk_20f4 - 0x200;
            if (mUnk_20f4 < 0) {
                mUnk_20f4 = 0;
            }
            if (mUnk_2220 != 0) {
                mUnk_2220 = mUnk_2220 - 1;
                if (mUnk_2220 == 0) {
                    mUnk_20f4 = 0;
                    mStep = BRIDGE_PAN_CAMERA_TO_CURSOR;
                }
            }
            break;
        case BRIDGE_PAN_CAMERA_TO_CURSOR:
            gCameraHorizontal = gCameraHorizontal - 0x2000;
            if (gCameraHorizontal <= mCursorPos.x) {
                gCameraHorizontal = mCursorPos.x;
                mUnk_2220 = 10;
                mStep = BRIDGE_UNTIL_END_TIMER;
            }
            break;
        case BRIDGE_UNTIL_END_TIMER:
            if (mUnk_2220 != 0) {
                mUnk_2220 = mUnk_2220 - 1;
                if (mUnk_2220 == 0) {
                    gWorldMapFlags = gWorldMapFlags | 1;
                    SetState(WORLD_MAP_STATE_SCRIPTED_CURSOR);
                }
            }
            break;
    }
    if ((mBridgeFlags & 4) != 0) {
        mBuildings[4].mFrameIndexCounter.AdvanceFrame();
        if (mBuildings[4].mFrameIndexCounter.IsAtEnd() != 0) {
            mBridgeFlags = mBridgeFlags | 8;
        }
        switch ((s32) ((u32) (mBuildings[4].mFrameIndexCounter.mFramePosition << 4) >> 16)) {
            case 2:
            case 18:
            case 34:
            case 50:
                StartSoundId(SE_OBJ_YOUGAN_ABUKU, NULL);
                break;
            case 183:
            case 199:
            case 215:
            case 231:
                StartSoundId(SE_OBJ_BRIDGE_APP, NULL);
                break;
        }
    }
    gCameraShakeAmount = mUnk_20f4;
    if (mStep < BRIDGE_LOWER_SHAKE_UNTIL_TIMER) {
        if (mUnk_22ef < 0x7f) {
            mUnk_22ef = mUnk_22ef + 2;
            if (mUnk_22ef > 0x7f) {
                mUnk_22ef = 0x7f;
            }
        }
    } else if (mUnk_20f4 == 0 && mUnk_22ef != 0) {
        mUnk_22ef = mUnk_22ef - 2;
        if ((s8) mUnk_22ef < 0) {
            mUnk_22ef = 0;
        }
    }
    if (mUnk_22ef != 0) {
        StartSoundIdUnlessRunningWithVolume(SE_AMB_EARTHQUAKE, NULL, mUnk_22ef);
    }
}

void WorldMap::EnterBlinkFanfareAndPulseScale() {
    mCameraTargetHorizontal = gCurrentNodePositionsAndReveals[gSaveCache.mCourseIndex].mPosX << 12;
    mCameraDepth = 0;
    mCameraTargetVertical = 0x800;
    mCameraTargetDepth = gCurrentNodePositionsAndReveals[gSaveCache.mCourseIndex].mPosZ << 12;
    mFacingIndex = 0;
    mUnk_2220 = 90;
    mStep = BLINK_FANFARE_BLINK_UNTIL_TIMER;
}

void WorldMap::AdvanceBlinkFanfareAndPulseScale() {
    if (gIsMapHandlersEnabled == 0) {
        return;
    }
    Vector current;
    Vector target;
    switch (mStep) {
        case BLINK_FANFARE_BLINK_UNTIL_TIMER:
        case 3:
            mUnk_2220 = mUnk_2220 - 1;
            if (mUnk_2220 % 18 < 9) {
                gDisplayedValueDrawMode = 1;
            } else {
                gDisplayedValueDrawMode = 0;
            }
            if (mUnk_2220 == 0) {
                gDisplayedValueDrawMode = 0;
                mStep = BLINK_FANFARE_APPROACH_CAMERA_TARGET;
            }
            break;
        case BLINK_FANFARE_APPROACH_CAMERA_TARGET:
            current.x = gCameraHorizontal;
            current.y = gViewOffsetZScale;
            current.z = mCameraDepth;
            target.x = mCameraTargetHorizontal;
            target.y = mCameraTargetVertical;
            target.z = mCameraTargetDepth;
            {
                s32 cameraRemaining =
                    current.ApproachTarget(&target, mApproachSpeed.x, mApproachSpeed.y, mApproachSpeed.z);
                gCameraHorizontal = current.x;
                gViewOffsetZScale = current.y;
                mCameraDepth = current.z;
                if (cameraRemaining == 0) {
                    mUnk_2220 = 1;
                    mStep = BLINK_FANFARE_UNTIL_FANFARE_TIMER;
                }
            }
            break;
        case BLINK_FANFARE_UNTIL_FANFARE_TIMER:
            mUnk_2220 = mUnk_2220 - 1;
            if (mUnk_2220 == 0) {
                gSaveCache.mProgressFlags =
                    gSaveCache.mProgressFlags | PROGRESS_FLAG_SKIP_DISPLAYED_VALUE_COUNT;
                gDisplayedValueDrawMode = 2;
                gDisplayedValueScale = 0;
                mCharacterModels[mCharacterIndex].StartAnimation(5, 0);
                StartSeqUnlessCurrent(BGM_FANFARE_KINO, 0);
                mStep = BLINK_FANFARE_GROW_VALUE_SCALE;
            }
            break;
        case BLINK_FANFARE_GROW_VALUE_SCALE:
            gDisplayedValueScale = MUL_FIXED12_ROUNDED(FX_SinIdx(mUnk_2220), 0x14c0);
            mUnk_2220 = mUnk_2220 + 0x19a;
            if (mUnk_2220 >= 0x4000) {
                mStep = BLINK_FANFARE_SHRINK_VALUE_SCALE;
            }
            break;
        case BLINK_FANFARE_SHRINK_VALUE_SCALE: {
            s32 scale = MUL_FIXED12_ROUNDED(FX_SinIdx(mUnk_2220), 0x14c0);
            gDisplayedValueScale = scale;
            mUnk_2220 = mUnk_2220 + 0x19a;
            if (scale <= 0x1000) {
                gDisplayedValueScale = 0x1000;
                mUnk_2220 = 60;
                mStep = BLINK_FANFARE_UNTIL_HOLD_TIMER;
            }
            break;
        }
        case BLINK_FANFARE_UNTIL_HOLD_TIMER:
            mUnk_2220 = mUnk_2220 - 1;
            if (mUnk_2220 == 0) {
                mStep = BLINK_FANFARE_APPROACH_CURSOR_CAMERA;
            }
            break;
        case BLINK_FANFARE_APPROACH_CURSOR_CAMERA:
            current.x = gCameraHorizontal;
            current.y = gViewOffsetZScale;
            current.z = mCameraDepth;
            target.x = mCursorPos.x;
            target.y = 0x1000;
            target.z = 0;
            {
                s32 cameraRemaining =
                    current.ApproachTarget(&target, mApproachSpeed.x, mApproachSpeed.y, mApproachSpeed.z);
                gCameraHorizontal = current.x;
                gViewOffsetZScale = current.y;
                mCameraDepth = current.z;
                if (cameraRemaining == 0) {
                    mCharacterModels[mCharacterIndex].StartAnimation(0, 0);
                    if (TryEnterRoamingMoveState() == 0) {
                        if (StartPendingMessage() == 0) {
                            mUnk_22f5 = 1;
                        }
                        SetState(WORLD_MAP_STATE_INPUT);
                    }
                }
            }
            break;
    }
}

void WorldMap::SetState(s32 newState) {
    mState = newState;
    mStateFunc = gWorldMapStateAdvanceFuncs[newState];
    mEnterPending = 1;
    gIsWorldTouchEnabled = 0;
}

void WorldMap::AdvanceState() {
    if (mEnterPending != 0) {
        (this->*gWorldMapStateEnterFuncs[mState])();
        mEnterPending = 0;
    }
    (this->*mStateFunc)();
}

BOOL WorldMap::TryEnterScriptedCursorOrTravelTimer() {
    s32 worldIndex = gSaveCache.mWorldIndex;
    u16 worldFlags = gSaveCache.mWorldFlags.mWords[worldIndex];
    BOOL isScriptStarted = FALSE;
    if ((u16) (worldFlags & WORLD_FLAG_INTRO_SCRIPT_STARTED) == 0) {
        gSaveCache.mWorldFlags.mWords[worldIndex] |= WORLD_FLAG_INTRO_SCRIPT_STARTED;
        mScriptIndex = 0;
        isScriptStarted = 1;
    } else if ((gWorldMapFlags & 0x100) != 0 && gRevealSetIndices[0] == 0) {
        u16 nodeBits = gCurrentNodes[gSaveCache.mCourseIndex].mBits;
        if ((u16) (nodeBits & WORLD_MAP_NODE_BIT_FIRST_SCRIPT) != 0 &&
            (u16) (worldFlags & WORLD_FLAG_FIRST_NODE_SCRIPT_STARTED) == 0) {
            gSaveCache.mWorldFlags.mWords[worldIndex] |=
                (WORLD_FLAG_FIRST_NODE_SCRIPT_STARTED | WORLD_FLAG_FIRST_NODE_MESSAGE_SET);
            mScriptIndex = 1;
            isScriptStarted = 1;
        } else if ((u16) (nodeBits & WORLD_MAP_NODE_BIT_SECOND_SCRIPT) != 0 &&
                   (u16) (worldFlags & WORLD_FLAG_SECOND_NODE_SCRIPT_STARTED) == 0) {
            gSaveCache.mWorldFlags.mWords[worldIndex] |=
                (WORLD_FLAG_SECOND_NODE_SCRIPT_STARTED | WORLD_FLAG_SECOND_NODE_MESSAGE_SET);
            mScriptIndex = 2;
            isScriptStarted = 1;
        } else if ((u16) (nodeBits & WORLD_MAP_NODE_BIT_THIRD_SCRIPT) != 0 &&
                   (u16) (worldFlags & WORLD_FLAG_THIRD_NODE_SCRIPT_STARTED) == 0) {
            gSaveCache.mWorldFlags.mWords[worldIndex] |=
                (WORLD_FLAG_THIRD_NODE_SCRIPT_STARTED | WORLD_FLAG_THIRD_NODE_MESSAGE_SET);
            mScriptIndex = 3;
            isScriptStarted = 1;
        } else if ((u16) (nodeBits & WORLD_MAP_NODE_BIT_FOURTH_SCRIPT) != 0 &&
                   (u16) (worldFlags & WORLD_FLAG_FOURTH_NODE_SCRIPT_STARTED) == 0) {
            gSaveCache.mWorldFlags.mWords[worldIndex] |=
                (WORLD_FLAG_FOURTH_NODE_SCRIPT_STARTED | WORLD_FLAG_FOURTH_NODE_MESSAGE_SET);
            mScriptIndex = 4;
            isScriptStarted = 1;
        }
    }
    if (isScriptStarted != 0) {
        if (CreateWithStartValues(PROCESS_KIND_SCRIPTED_CURSOR, mScriptIndex, NULL, NULL, NULL, NULL) != NULL) {
            if (mUnk_22eb == 0) {
                gWorldMapFlags = gWorldMapFlags | 1;
            }
            mUnk_22eb = 0;
            CreateWithStartValues(PROCESS_KIND_SCRIPTED_CURSOR, mScriptIndex | 0x10000000, NULL, NULL, NULL, NULL);
            SetState(WORLD_MAP_STATE_SCRIPTED_CURSOR);
            return TRUE;
        }
    } else {
        if ((gWorldMapFlags & 0x100) != 0 && gRevealSetIndices[0] == 0) {
            u16 currentNodeBits = gCurrentNodes[gSaveCache.mCourseIndex].mBits;
            if ((u16) (currentNodeBits & WORLD_MAP_NODE_BIT_FIRST_SCRIPT) != 0 &&
                (u16) (gSaveCache.mWorldFlags.mWords[worldIndex] & WORLD_FLAG_FIRST_NODE_MESSAGE_SET) == 0) {
                gSaveCache.mWorldFlags.mWords[worldIndex] |= WORLD_FLAG_FIRST_NODE_MESSAGE_SET;
                mHasPendingMessage = 2;
            } else if ((u16) (currentNodeBits & WORLD_MAP_NODE_BIT_SECOND_SCRIPT) != 0 &&
                       (u16) (gSaveCache.mWorldFlags.mWords[worldIndex] & WORLD_FLAG_SECOND_NODE_MESSAGE_SET) ==
                           0) {
                gSaveCache.mWorldFlags.mWords[worldIndex] |= WORLD_FLAG_SECOND_NODE_MESSAGE_SET;
                mHasPendingMessage = 2;
            } else if ((u16) (currentNodeBits & WORLD_MAP_NODE_BIT_THIRD_SCRIPT) != 0 &&
                       (u16) (gSaveCache.mWorldFlags.mWords[worldIndex] & WORLD_FLAG_THIRD_NODE_MESSAGE_SET) ==
                           0) {
                gSaveCache.mWorldFlags.mWords[worldIndex] |= WORLD_FLAG_THIRD_NODE_MESSAGE_SET;
                mHasPendingMessage = 2;
            } else if ((u16) (currentNodeBits & WORLD_MAP_NODE_BIT_FOURTH_SCRIPT) != 0 &&
                       (u16) (gSaveCache.mWorldFlags.mWords[worldIndex] & WORLD_FLAG_FOURTH_NODE_MESSAGE_SET) ==
                           0) {
                gSaveCache.mWorldFlags.mWords[worldIndex] |= WORLD_FLAG_FOURTH_NODE_MESSAGE_SET;
                mHasPendingMessage = 2;
            }
        }
        if ((u16) (gCurrentNodes[gSaveCache.mCourseIndex].mBits & WORLD_MAP_NODE_BIT_NEXT_WORLD_TRAVEL) != 0 &&
            (gWorldMapFlags & 0x100) != 0) {
            s32 nextWorldIndex = ComputeNextWorldIndex(worldIndex);
            if ((gWorldMapFlags & 0x200) != 0 ||
                (u16) (gSaveCache.mWorldFlags.mWords[nextWorldIndex] & WORLD_FLAG_MAP_ENTERED) == 0) {
                gWorldMapCreationValue = nextWorldIndex | 0x3000;
                gWorldMapFlags = gWorldMapFlags | 0x400;
                SetState(WORLD_MAP_STATE_SCRIPTED_TRAVEL_TIMER);
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL WorldMap::TryEnterRevealPathsState(s32 cameraHorizontal) {
    if (mIsPathRevealPending != 0) {
        mIsPathRevealPending = 0;
        if (cameraHorizontal != 0) {
            gCameraHorizontal = cameraHorizontal;
        } else {
            gCameraHorizontal = gCurrentNodePositionsAndReveals[gSaveCache.mCourseIndex].mPosX << 12;
        }
        SetState(WORLD_MAP_STATE_REVEAL_PATHS);
        return TRUE;
    }
    return FALSE;
}

BOOL WorldMap::TryEnterRemoveKinokoState() {
    if (mIsKinokoRemovePending == 0) {
        return FALSE;
    }
    mIsKinokoRemovePending = 0;
    SetState(WORLD_MAP_STATE_REMOVE_KINOKO);
    return TRUE;
}

BOOL WorldMap::TryEnterAppearKinokoState() {
    if (mIsKinokoAppearPending == 0) {
        return FALSE;
    }
    gCameraHorizontal = mCursorPos.x;
    SetState(WORLD_MAP_STATE_APPEAR_KINOKO);
    return TRUE;
}

BOOL WorldMap::StartPendingMessage() {
    if (mHasPendingMessage != 0) {
        mHasPendingMessage = 0;
        EnterSaveChoiceState();
    }
    return FALSE;
}

BOOL WorldMap::TryEnterRoamingMoveState() {
    if ((gCurrentFlags & 0x80000000) == 0) {
        return FALSE;
    }
    SetState(WORLD_MAP_STATE_ROAMING_MOVE);
    return TRUE;
}

BOOL WorldMap::TryEnterScriptedTravelState() {
    if (mIsScriptedTravelPending == 0) {
        return FALSE;
    }
    mIsScriptedTravelPending = 0;
    SetState(WORLD_MAP_STATE_SCRIPTED_TRAVEL);
    return TRUE;
}

BOOL WorldMap::TryEnterBlinkFanfareAndPulseScale() {
    if ((gSaveCache.mProgressFlags & PROGRESS_FLAG_SECOND_TOTAL_REACHED) != 0 &&
        (gSaveCache.mProgressFlags & PROGRESS_FLAG_SKIP_DISPLAYED_VALUE_COUNT) == 0) {
        gCameraHorizontal = gCurrentNodePositionsAndReveals[gSaveCache.mCourseIndex].mPosX << 12;
        SetState(WORLD_MAP_STATE_BLINK_FANFARE_PULSE);
        return TRUE;
    }
    return FALSE;
}

void WorldMap::RefreshRoamingKindAndEnableHandlers() {
    s32 worldIndex = gSaveCache.mWorldIndex;
    s32 courseIndex = gSaveCache.mCourseIndex;
    u8 roamingKind = 0xff;
    s32 i = 0;
    u8(*roamingEntries)[2] = gCurrentRoamingEntries;
    for (; i < 2; i++) {
        if ((u8) courseIndex == gSaveCache.mRoamingEntries.mEntries[worldIndex][i][0]) {
            roamingKind = roamingEntries[i][1];
        }
    }
    gUnreadRoamingKind = roamingKind;
    gIsMapHandlersEnabled = 1;
}

BOOL WorldMap::TryEnterNodeState() {
    if ((gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & 1) == 0) {
        return FALSE;
    }
    u8 nodeKind = gCurrentNodes[mDestinationNode].mKind;
    if (nodeKind == 0) {
        if ((mKinokoFlags[mKinokoIndex] & 0x10) == 0) {
            return FALSE;
        }
    } else {
        if (gCurrentNodes[gSaveCache.mCourseIndex].mFlatItemIndex == 0xb9) {
            return FALSE;
        }
        if ((u8) (gSaveCache.mFirstEntryFlags.mFlagsByEntry[gSaveCache.mWorldIndex][mDestinationNode] & 0x80) != 0 &&
            (gSaveCache.mProgressFlags & PROGRESS_FLAG_FIRST_NODES_HIGH_SET) == 0 && nodeKind >= 17 &&
            nodeKind <= 19) {
            return FALSE;
        }
    }
    if ((nodeKind >= 17 && nodeKind <= 19) || nodeKind == 0 || nodeKind == 23) {
        gSceneStateFlags = gSceneStateFlags | 0x20;
    }
    mFacingIndex = 2;
    SetState(WORLD_MAP_STATE_BUILDING_ENTRY);
    if (nodeKind == 13) {
        mScriptIndex = 1;
    } else if (nodeKind == 14) {
        mScriptIndex = 2;
    } else if (nodeKind == 21) {
        mScriptIndex = 3;
    } else if (nodeKind == 22) {
        mScriptIndex = 4;
    } else {
        mFacingIndex = 0;
        gIsMapHandlersEnabled = 0;
        SetState(WORLD_MAP_STATE_NODE_OPEN);
    }
    StartSoundId(SE_SYS_COURSE_IN, NULL);
    return TRUE;
}

void WorldMap::RefreshNodePointIndices(s32 createEmitters) {
    Vector emitterPosition;
    s32 pointIndex;
    s32 i;
    s32 worldIndex;
    for (i = 0, worldIndex = gSaveCache.mWorldIndex; i < gCurrentNodeCount; i++) {
        u8 nodeByte = i;
        WorldMapNode *recordPtr = &gCurrentNodes[i];
        u8 nodeKind = recordPtr->mKind;
        if (nodeKind == 23) {
            if ((u8) (gSaveCache.mFirstEntryFlags.mFlagsByEntry[worldIndex][nodeByte] & 0x80) != 0) {
                mNodePointIndices[i] = 0;
            } else {
                mNodePointIndices[i] = 4;
            }
        } else if (nodeKind == (s8) 0) {
            if ((mKinokoFlags[mKinokoIndex] & 0x10) != 0) {
                mNodePointIndices[i] = 3;
                if (mIsKinokoAppearPending != 0) {
                    mIsKinokoAppearPending = 0;
                    emitterPosition.x = gCurrentNodePositionsAndReveals[i].mPosX << 12;
                    emitterPosition.y = gCurrentNodePositionsAndReveals[i].mPosY << 12;
                    emitterPosition.z = gCurrentNodePositionsAndReveals[i].mPosZ << 12;
                    CreateEmitterAt(25, &emitterPosition);
                    StartSoundId(SE_SYS_NEW_POINT_END, NULL);
                }
            } else {
                mNodePointIndices[i] = 2;
            }
        } else if ((u8) (gSaveCache.mFirstEntryFlags.mFlagsByEntry[worldIndex][nodeByte] & 0x80) != 0) {
            if ((gSaveCache.mProgressFlags & PROGRESS_FLAG_FIRST_NODES_HIGH_SET) == 0 &&
                (u8) (nodeKind + 0xef) <= 2) {
                mNodePointIndices[i] = 1;
            } else {
                mNodePointIndices[i] = 0;
            }
        } else {
            pointIndex = 1;
            WorldMapNodeExit *nodeExit = gCurrentNodes[i].mRecords;
            while (1) {
                if (nodeExit->mDestinationNodeIndex == WORLD_MAP_NODE_EXIT_LIST_END) {
                    break;
                }
                if ((u8) (gSaveCache.mSecondEntryFlags.mFlagsByEntry[worldIndex][nodeExit->mPathIndex] & 0x80) != 0) {
                    pointIndex = 3;
                    if ((gSaveCache.mProgressFlags & PROGRESS_FLAG_FIRST_NODES_HIGH_SET) != 0 &&
                        (u8) (nodeKind + 0xef) <= 2) {
                        pointIndex = 0;
                    }
                    break;
                }
                nodeExit++;
            }

            if (createEmitters != 0 && mNodePointIndices[i] != 3 && pointIndex == 3 &&
                (u16) (recordPtr->mBits & WORLD_MAP_NODE_BIT_DRAWS_MAP_POINT) != 0) {
                emitterPosition.x = gCurrentNodePositionsAndReveals[i].mPosX << 12;
                emitterPosition.y = gCurrentNodePositionsAndReveals[i].mPosY << 12;
                emitterPosition.z = gCurrentNodePositionsAndReveals[i].mPosZ << 12;
                CreateEmitterAt(25, &emitterPosition);
                StartSoundId(SE_SYS_NEW_POINT_END, NULL);
            }
            mNodePointIndices[i] = pointIndex;
        }
    }
}

void WorldMap::UpdateRevealObjects() {
    s32 revealCount = 0;
    s32 i;
    s32 worldIndex;
    for (i = 0, worldIndex = gSaveCache.mWorldIndex; i < gCurrentNodeCount; i++) {
        u8 nodeByte = i;
        WorldMapNode *node = &gCurrentNodes[i];
        s32 pointIndex;
        WorldMapNodeExit *nodeExit;
        if (node->mKind == 23 || gCurrentNodes[i].mKind == 0) {
            continue;
        }
        if ((u8) (gSaveCache.mFirstEntryFlags.mFlagsByEntry[worldIndex][nodeByte] & 0x80) != 0) {
            continue;
        }
        pointIndex = 1;
        nodeExit = node->mRecords;
        while (1) {
            if (nodeExit->mDestinationNodeIndex == WORLD_MAP_NODE_EXIT_LIST_END) {
                break;
            }
            if ((u8) (gSaveCache.mSecondEntryFlags.mFlagsByEntry[worldIndex][nodeExit->mPathIndex] & 0x80) != 0) {
                pointIndex = 3;
                break;
            }
            nodeExit++;
        }

        if (mNodePointIndices[i] == 3 || pointIndex != 3 ||
            (u16) (node->mBits & WORLD_MAP_NODE_BIT_DRAWS_MAP_POINT) == 0) {
            continue;
        }
        Vector position;
        position.x = gCurrentNodePositionsAndReveals[i].mPosX << 12;
        position.y = gCurrentNodePositionsAndReveals[i].mPosY << 12;
        position.z = gCurrentNodePositionsAndReveals[i].mPosZ << 12;
        mRevealObjects[revealCount].mObjectId =
            KeepOrAddEmitterEntry(mRevealObjects[revealCount].mObjectId, 26, position, NULL, NULL, NULL, NULL);
        revealCount++;
        if (revealCount >= 2) {
            return;
        }
    }
}

void ApplyPathAlphaAndPolygonIdWrapper(NNSG3dRS *renderState) {
    ((WorldMap *) renderState->mRenderObj->mPtrUser)->ApplyPathAlphaAndPolygonId(renderState);
}

void WorldMap::ApplyPathAlphaAndPolygonId(NNSG3dRS *renderState) {
    s32 nodeIndex;
    s32 materialIndex;
    s32 i;
    if ((renderState->mFlag & 4) != 0) {
        nodeIndex = renderState->mCurrentNode;
    } else {
        nodeIndex = -1;
    }
    if ((renderState->mFlag & 8) != 0) {
        materialIndex = renderState->mCurrentMat;
    } else {
        materialIndex = -1;
    }
    for (i = 0; i < gCurrentPathCount; i++) {
        if (nodeIndex == mPathNodeIndices[i]) {
            NNS_G3dMdlSetMdlAlpha(mMapNsbmdPtr->mModelResource, materialIndex, mPathAlphas[i]);
            if (mPathAlphas[i] == 30) {
                NNS_G3dMdlSetMdlPolygonIDAll(mMapNsbmdPtr->mModelResource, mPathPolygonIds[0]);
                return;
            }
            if (mPathAlphas[i] == 8) {
                NNS_G3dMdlSetMdlPolygonIDAll(mMapNsbmdPtr->mModelResource, mPathPolygonIds[1]);
                return;
            }
            NNS_G3dMdlSetMdlPolygonIDAll(mMapNsbmdPtr->mModelResource, mPathPolygonIds[2]);
            return;
        }
    }
    NNS_G3dMdlSetMdlPolygonIDAll(mMapNsbmdPtr->mModelResource, mPathPolygonIds[3]);
}

static inline void AddTargetVelocityStartingAtY(Vector *vector, CameraPose *cameraPose) {
    Vec3 *vecStartingAtY = PTR_AT(Vec3, vector, 4);
    VEC_Add(vecStartingAtY, &cameraPose->mCamPos, vecStartingAtY);
}

void WorldMap::DrawWindow(s32 windowScale) {
    Vector position;
    Vector scale;
    s32 windowScaleY;
    CameraPose *cameraObject = gCameraObject;
    position.x = 0;
    position.y = 0;
    position.z = -0x10000;
    scale.x = ((s64) mWindowScaleAndAlpha.x * windowScale + 0x800 >> 12);
    windowScaleY = (s64) mWindowScaleAndAlpha.y * windowScale + 0x800 >> 12;
    scale.y = windowScaleY;
    scale.z = 0x1000;
    MtxFx43 *matrix;
    matrix = &gScratchMatrix;
    *matrix = gCameraRotationMatrix;
    u32 translationY;
    u32 cameraAngleZ;
    MTX_MultVec43(&position, matrix, &position);
    AddTargetVelocityStartingAtY(&position, cameraObject);
    translationY = position.y;
    WriteTranslationMatrix(matrix, position.x, translationY, position.z);
    Rotation *cameraRotation = &cameraObject->mRotation;
    cameraAngleZ = cameraRotation->mAngleZ;
    ConcatRotationsYXZ(matrix, cameraRotation->mAngleX, cameraRotation->mAngleY, cameraAngleZ);
    NNS_G3dMdlSetMdlAlphaAll(mWindowNsbmd.mModelResource, mWindowScaleAndAlpha.z >> 4);
    mWindowNsbmd.DrawWithMatrixAndScale(matrix, &scale);
}
