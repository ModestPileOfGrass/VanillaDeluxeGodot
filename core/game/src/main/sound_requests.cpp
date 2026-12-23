extern "C" const int *hw_test_seq;
#include "main/sound_requests.h"
#include "autoload_3/sound_request_state_and_build_time_text.h"
#include "autoload_3/course_tables_rect_entries.h"
#include "main/smoothed_value.h"
#include "main/file_slot.h"
#include "autoload_2/object_lists.h"
#include "main/display_and_geometry_init.h"
#include "main/save_blocks.h"
#include "types.h"
#include "ov000/tile_contact_find.h"
#include "main/frame_counter.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "sequence_archive_slot_control.h"
#include "particle_system.h"
#include "main/screen_transition_process.h"
#include "timing.h"

#define SOUND_HEAP_SIZE 0xc0000
#define SOUND_CAPTURE_BUFFER_SIZE 0x1000

u32 gSoundSeqArcTable[451][2] = {
    {0, 0},       {0, 1},       {0, 2},       {0, 3},       {0, 4},       {0, 5},       {0, 6},       {0, 7},
    {0, 8},       {0, 9},       {0x0, 0xa},   {0x0, 0xb},   {0x0, 0xc},   {0x0, 0xd},   {0x0, 0xe},   {0x0, 0xf},
    {0x0, 0x10},  {0x0, 0x11},  {1, 0},       {1, 1},       {1, 2},       {1, 3},       {1, 4},       {1, 5},
    {1, 6},       {1, 7},       {1, 8},       {1, 9},       {0x1, 0xa},   {0x1, 0xb},   {0x1, 0xc},   {0x1, 0xd},
    {0x1, 0xe},   {0x1, 0xf},   {0x1, 0x10},  {0x1, 0x11},  {0x1, 0x12},  {0x1, 0x13},  {0x1, 0x14},  {0x1, 0x15},
    {0x1, 0x16},  {0x1, 0x17},  {0x1, 0x18},  {0x1, 0x19},  {0x1, 0x1a},  {0x1, 0x1b},  {0x1, 0x1c},  {0x1, 0x1d},
    {0x1, 0x1e},  {0x1, 0x1f},  {0x1, 0x20},  {0x1, 0x21},  {2, 0},       {2, 1},       {2, 2},       {2, 3},
    {2, 4},       {2, 5},       {2, 6},       {2, 7},       {2, 8},       {2, 9},       {3, 0},       {3, 1},
    {3, 2},       {3, 3},       {3, 4},       {3, 5},       {4, 0},       {4, 1},       {4, 2},       {4, 3},
    {4, 4},       {4, 5},       {4, 6},       {5, 0},       {5, 1},       {5, 2},       {5, 3},       {5, 4},
    {5, 5},       {5, 6},       {5, 7},       {5, 8},       {5, 9},       {0x5, 0xa},   {6, 0},       {6, 1},
    {6, 2},       {6, 3},       {6, 4},       {6, 5},       {6, 6},       {6, 7},       {7, 0},       {7, 1},
    {7, 2},       {7, 3},       {7, 4},       {7, 5},       {7, 6},       {7, 7},       {8, 0},       {8, 1},
    {9, 0},       {9, 1},       {0xa, 0x0},   {0xa, 0x1},   {0xa, 0x2},   {0xa, 0x3},   {0xb, 0x0},   {0xb, 0x1},
    {0xb, 0x2},   {0xb, 0x3},   {0xb, 0x4},   {0xb, 0x5},   {0xb, 0x6},   {0xb, 0x7},   {0xb, 0x8},   {0xb, 0x9},
    {0xb, 0xa},   {0xb, 0xb},   {0xb, 0xc},   {0xb, 0xd},   {0xb, 0xe},   {0xc, 0x0},   {0xc, 0x1},   {0xd, 0x0},
    {0xe, 0x0},   {0xe, 0x1},   {0xe, 0x2},   {0xe, 0x3},   {0xe, 0x4},   {0xe, 0x5},   {0xe, 0x6},   {0xe, 0x7},
    {0xe, 0x8},   {0xe, 0x9},   {0xe, 0xa},   {0xe, 0xb},   {0xe, 0xc},   {0xe, 0xd},   {0xe, 0xe},   {0xe, 0xf},
    {0xe, 0x10},  {0xf, 0x0},   {0xf, 0x1},   {0xf, 0x2},   {0xf, 0x3},   {0xf, 0x4},   {0xf, 0x5},   {0xf, 0x6},
    {0xf, 0x7},   {0xf, 0x8},   {0xf, 0x9},   {0xf, 0xa},   {0xf, 0xb},   {0x10, 0x0},  {0x10, 0x1},  {0x10, 0x2},
    {0x10, 0x3},  {0x10, 0x4},  {0x11, 0x0},  {0x11, 0x1},  {0x11, 0x2},  {0x11, 0x3},  {0x11, 0x4},  {0x11, 0x5},
    {0x11, 0x6},  {0x11, 0x7},  {0x11, 0x8},  {0x11, 0x9},  {0x11, 0xa},  {0x11, 0xb},  {0x11, 0xc},  {0x12, 0x0},
    {0x12, 0x1},  {0x12, 0x2},  {0x12, 0x3},  {0x13, 0x0},  {0x13, 0x1},  {0x13, 0x2},  {0x13, 0x3},  {0x13, 0x4},
    {0x13, 0x5},  {0x13, 0x6},  {0x14, 0x0},  {0x14, 0x1},  {0x14, 0x2},  {0x14, 0x3},  {0x14, 0x4},  {0x14, 0x5},
    {0x14, 0x6},  {0x14, 0x7},  {0x15, 0x0},  {0x15, 0x1},  {0x15, 0x2},  {0x15, 0x3},  {0x15, 0x4},  {0x16, 0x0},
    {0x16, 0x1},  {0x16, 0x2},  {0x16, 0x3},  {0x16, 0x4},  {0x16, 0x5},  {0x16, 0x6},  {0x16, 0x7},  {0x16, 0x8},
    {0x17, 0x0},  {0x17, 0x1},  {0x17, 0x2},  {0x17, 0x3},  {0x17, 0x4},  {0x17, 0x5},  {0x17, 0x6},  {0x17, 0x7},
    {0x17, 0x8},  {0x17, 0x9},  {0x17, 0xa},  {0x17, 0xb},  {0x17, 0xc},  {0x17, 0xd},  {0x17, 0xe},  {0x17, 0xf},
    {0x17, 0x10}, {0x17, 0x11}, {0x17, 0x12}, {0x17, 0x13}, {0x18, 0x0},  {0x19, 0x0},  {0x19, 0x1},  {0x19, 0x2},
    {0x19, 0x3},  {0x19, 0x4},  {0x19, 0x5},  {0x19, 0x6},  {0x19, 0x7},  {0x19, 0x8},  {0x19, 0x9},  {0x19, 0xa},
    {0x19, 0xb},  {0x1a, 0x0},  {0x1b, 0x0},  {0x1b, 0x1},  {0x1b, 0x2},  {0x1c, 0x0},  {0x1c, 0x1},  {0x1c, 0x2},
    {0x1c, 0x3},  {0x1c, 0x4},  {0x1c, 0x5},  {0x1c, 0x6},  {0x1c, 0x7},  {0x1c, 0x8},  {0x1c, 0x9},  {0x1c, 0xa},
    {0x1c, 0xb},  {0x1c, 0xc},  {0x1c, 0xd},  {0x1c, 0xe},  {0x1c, 0xf},  {0x1c, 0x10}, {0x1c, 0x11}, {0x1c, 0x12},
    {0x1c, 0x13}, {0x1c, 0x14}, {0x1c, 0x15}, {0x1c, 0x16}, {0x1c, 0x17}, {0x1c, 0x18}, {0x1c, 0x19}, {0x1c, 0x1a},
    {0x1c, 0x1b}, {0x1c, 0x1c}, {0x1c, 0x1d}, {0x1c, 0x1e}, {0x1c, 0x1f}, {0x1c, 0x20}, {0x1d, 0x0},  {0x1d, 0x1},
    {0x1d, 0x2},  {0x1d, 0x3},  {0x1d, 0x4},  {0x1d, 0x5},  {0x1d, 0x6},  {0x1d, 0x7},  {0x1d, 0x8},  {0x1d, 0x9},
    {0x1d, 0xa},  {0x1d, 0xb},  {0x1d, 0xc},  {0x1d, 0xd},  {0x1d, 0xe},  {0x1d, 0xf},  {0x1d, 0x10}, {0x1d, 0x11},
    {0x1d, 0x12}, {0x1d, 0x13}, {0x1d, 0x14}, {0x1d, 0x15}, {0x1d, 0x16}, {0x1d, 0x17}, {0x1d, 0x18}, {0x1d, 0x19},
    {0x1d, 0x1a}, {0x1d, 0x1b}, {0x1d, 0x1c}, {0x1d, 0x1d}, {0x1d, 0x1e}, {0x1d, 0x1f}, {0x1d, 0x20}, {0x1d, 0x21},
    {0x1d, 0x22}, {0x1d, 0x23}, {0x1d, 0x24}, {0x1d, 0x25}, {0x1d, 0x26}, {0x1d, 0x27}, {0x1d, 0x28}, {0x1d, 0x29},
    {0x1e, 0x0},  {0x1e, 0x1},  {0x1e, 0x2},  {0x1e, 0x3},  {0x1e, 0x4},  {0x1e, 0x5},  {0x1e, 0x6},  {0x1f, 0x0},
    {0x1f, 0x1},  {0x1f, 0x2},  {0x1f, 0x3},  {0x1f, 0x4},  {0x1f, 0x5},  {0x1f, 0x6},  {0x1f, 0x7},  {0x1f, 0x8},
    {0x1f, 0x9},  {0x1f, 0xa},  {0x1f, 0xb},  {0x1f, 0xc},  {0x1f, 0xd},  {0x1f, 0xe},  {0x1f, 0xf},  {0x1f, 0x10},
    {0x1f, 0x11}, {0x1f, 0x12}, {0x1f, 0x13}, {0x1f, 0x14}, {0x1f, 0x15}, {0x1f, 0x16}, {0x1f, 0x17}, {0x1f, 0x18},
    {0x1f, 0x19}, {0x1f, 0x1a}, {0x1f, 0x1b}, {0x1f, 0x1c}, {0x1f, 0x1d}, {0x1f, 0x1e}, {0x1f, 0x1f}, {0x1f, 0x20},
    {0x1f, 0x21}, {0x1f, 0x22}, {0x1f, 0x23}, {0x1f, 0x24}, {0x1f, 0x25}, {0x1f, 0x26}, {0x1f, 0x27}, {0x1f, 0x28},
    {0x1f, 0x29}, {0x1f, 0x2a}, {0x1f, 0x2b}, {0x1f, 0x2c}, {0x1f, 0x2d}, {0x1f, 0x2e}, {0x1f, 0x2f}, {0x1f, 0x30},
    {0x1f, 0x31}, {0x1f, 0x32}, {0x1f, 0x33}, {0x1f, 0x34}, {0x1f, 0x35}, {0x1f, 0x36}, {0x1f, 0x37}, {0x1f, 0x38},
    {0x20, 0x0},  {0x20, 0x1},  {0x20, 0x2},  {0x20, 0x3},  {0x20, 0x4},  {0x20, 0x5},  {0x20, 0x6},  {0x20, 0x7},
    {0x20, 0x8},  {0x21, 0x0},  {0x21, 0x1},  {0x21, 0x2},  {0x21, 0x3},  {0x21, 0x4},  {0x21, 0x5},  {0x21, 0x6},
    {0x22, 0x0},  {0x22, 0x1},  {0x22, 0x2},  {0x22, 0x3},  {0x22, 0x4},  {0x22, 0x5},  {0x22, 0x6},  {0x22, 0x7},
    {0x22, 0x8},  {0x22, 0x9},  {0x22, 0xa},  {0x22, 0xb},  {0x22, 0xc},  {0x23, 0x0},  {0x23, 0x1},  {0x23, 0x2},
    {0x23, 0x3},  {0x23, 0x4},  {0x24, 0x0},  {0x24, 0x1},  {0x24, 0x2},  {0x25, 0x0},  {0x25, 0x1},  {0x25, 0x2},
    {0x25, 0x3},  {0x25, 0x4},  {0x25, 0x5},  {0x25, 0x6},  {0x25, 0x7},  {0x25, 0x8},  {0x26, 0x0},  {0x26, 0x1},
    {0x26, 0x2},  {0x26, 0x3},  {0x26, 0x4},  {0x26, 0x5},  {0x26, 0x6},  {0x26, 0x7},  {0x26, 0x8},  {0x27, 0x0},
    {0x27, 0x1},  {0x27, 0x2},  {0x27, 0x3},  {0x27, 0x4},  {0x27, 0x5},  {0x27, 0x6},  {0x27, 0x7},  {0x28, 0x0},
    {0x28, 0x1},  {0x28, 0x2},  {0, 0}};

void ClearUnreadSoundWord(void) {
    gUnreadSound = 0;
}

void InitSoundHeapAndCapture(void) {
    InitSoundAndCreateHeap(AllocFromCurrentHeap(SOUND_HEAP_SIZE), SOUND_HEAP_SIZE);
    CreateCaptureThreadAndStartEffect(AllocFromCurrentHeapEx(SOUND_CAPTURE_BUFFER_SIZE, 32), SOUND_CAPTURE_BUFFER_SIZE);
    InitSoundFromFileArchive();
    ResetSoundStateSeqCountAndGroupId();
}

void InitSoundArchiveOnMemory(void) {
    InitSoundArcOnMemoryAndSlots(gSoundArchiveMemory);
}

void SetCurrentSoundArchiveToZero(void) {
    SetCurrentSoundArchive(0);
}

extern "C" void start_options_apply(void);  // core/platform/sys_start.cpp
void UpdateSoundRequest(void) {
    start_options_apply();  // PORT: Sound Mode and Button Layout from our menu
    if (gSoundRequestBlockFlags & 1) {
        return;
    }
    if (gIsSoundRequestSkippedForSlot[gCurrentSlot] == 0 && (gSoundRequestBlockFlags & 2) == 0) {
        if (gSoundRequest == -2 && gSeqResumeTimer != 0 && gIsSeqResumeAllowed != 0) {
            if (--gSeqResumeTimer == 0) {
                gSoundRequest = -3;
            }
        }
        if (gSoundRequest != -2) {
            if (gSoundRequest != gLastSoundRequest || gSoundRequest == 18) {
                gSeqResumeTimer = 0;
                if (gSoundRequest == -1) {
                    if (gLastSoundRequest == gEndRequestedSoundId) {
                        if (gEndRequestedSoundId == 18) {
                            if (gForcedSeqStartCount != 0) {
                                gForcedSeqStartCount--;
                            }
                        } else {
                            gForcedSeqStartCount = 0;
                        }
                        if (gForcedSeqStartCount != 0) {
                            gSoundRequest = gEndRequestedSoundId;
                        } else {
                            StopSeqAndClearRequest(FRAMES_PER_SECOND / 2);
                            gSeqResumeTimer = 60;
                        }
                    } else {
                        gSoundRequest = gLastSoundRequest;
                    }
                } else if (gSoundRequest == -3) {
                    StartSeqUnlessCurrent(gRememberedSeqId, 0);
                    gSoundRequest = -1;
                } else if (gSoundRequest == 18) {
                    gForcedSeqStartCount++;
                    StartSeqUnlessCurrent(gSoundRequest, 1);
                } else {
                    gForcedSeqStartCount = 0;
                    StartSeqUnlessCurrent(gSoundRequest, 0);
                }
                gLastSoundRequest = gSoundRequest;
                gSoundRequest = -2;
            }
        }
    }
    UpdateSoundPlayers();
    CopySeqVariables(gSeqVariables);
    if (hw_test_seq) for (int i = 0; i < 4; i++) gSeqVariables[i] = hw_test_seq[i];
    RefreshSoundBounds();
}

BOOL StartSoundId(u32 soundId, Vector *position) {
    return StartSeqArcIfWithinBounds(gSoundSeqArcTable[soundId][0], gSoundSeqArcTable[soundId][1], position, 127, 0);
}

void StartSoundIdWithVolume(u32 soundId, Vector *position, s32 volume) {
    StartSeqArcIfWithinBounds(gSoundSeqArcTable[soundId][0], gSoundSeqArcTable[soundId][1], position, volume, 0);
}

void StartSoundIdUnlessRunning(u32 soundId, Vector *position) {
    StartSeqArcIfWithinBounds(gSoundSeqArcTable[soundId][0], gSoundSeqArcTable[soundId][1], position, 127, 1);
}

void StartSoundIdUnlessRunningWithVolume(u32 soundId, Vector *position, s32 volume) {
    StartSeqArcIfWithinBounds(gSoundSeqArcTable[soundId][0], gSoundSeqArcTable[soundId][1], position, volume, 1);
}

void StartSoundIdStacked(u32 soundId, Vector *position) {
    StartSeqArcIfWithinBounds(gSoundSeqArcTable[soundId][0], gSoundSeqArcTable[soundId][1], position, 127, 2);
}

void StartSoundIdStackedWithVolume(u32 soundId, Vector *position, s32 volume) {
    StartSeqArcIfWithinBounds(gSoundSeqArcTable[soundId][0], gSoundSeqArcTable[soundId][1], position, volume, 2);
}

void StartSoundIdUnlessRunning2(u32 soundId, Vector *position) {
    StartSeqArcIfWithinBounds(gSoundSeqArcTable[soundId][0], gSoundSeqArcTable[soundId][1], position, 127, 1);
}

void StopSoundId(u32 soundId) {
    StopMatchingSeqArcSlots(gSoundSeqArcTable[soundId][1], gSoundSeqArcTable[soundId][0]);
}

BOOL StartSeqArcIfWithinBounds(u32 seqArc, u32 index, Vector *position, s32 volume, s32 level) {
    s32 positionAndVolume[3];

    if (seqArc == 41) {
        return FALSE;
    }
    if (position != NULL) {
        if (position->z == 0x76543210) {
            positionAndVolume[0] = position->x;
            positionAndVolume[1] = position->y;
        } else {
            s32 wrapMask = gWrapMask;

            if (wrapMask == -1) {
                positionAndVolume[0] = (position->x - gViewLeft[gCurrentSlot]) >> 12;
            } else {
                s32 wrappedX = position->x & wrapMask;
                s32 viewLeft = gViewLeft[gCurrentSlot];

                if (viewLeft > wrappedX) {
                    wrappedX += wrapMask + 1;
                }
                positionAndVolume[0] = (wrappedX - viewLeft) >> 12;
            }
            positionAndVolume[1] = -(position->y + gViewTop[gCurrentSlot]) >> 12;
        }
        if (positionAndVolume[0] < gSoundBounds[0]) {
            return FALSE;
        }
        if (positionAndVolume[0] > gSoundBounds[1]) {
            return FALSE;
        }
        if (positionAndVolume[1] < gSoundBounds[2]) {
            return FALSE;
        }
        if (positionAndVolume[1] > gSoundBounds[3]) {
            return FALSE;
        }
        positionAndVolume[2] = volume;
        StartSeqArcWithPositionAndLevel(index, seqArc, positionAndVolume, level);
    } else if (volume != 127) {
        positionAndVolume[2] = volume;
        positionAndVolume[0] = 128;
        positionAndVolume[1] = 96;
        StartSeqArcWithPositionAndLevel(index, seqArc, positionAndVolume, level);
    } else {
        StartSeqArcWithPositionAndLevel(index, seqArc, NULL, level);
    }
    return TRUE;
}

void RefreshSoundBounds(void) {
    s64 zoom = gZoom[gCurrentSlot];

    gSoundBounds[0] = (zoom * -128 + 0x800) >> 12;
    gSoundBounds[1] = (zoom * 0x17f + 0x800) >> 12;
    gSoundBounds[2] = (zoom * -63 + 0x800) >> 12;
    gSoundBounds[3] = (zoom * 0x11f + 0x800) >> 12;
}

s32 StartSeqRememberingId(s32 sequenceIdAndFlag) {
    gRememberedSeqId = sequenceIdAndFlag & 127;
    if (sequenceIdAndFlag & 128) {
        return 0;
    }
    if (gLastSoundRequest != -1) {
        return 0;
    }
    return StartSeqUnlessCurrent(sequenceIdAndFlag, 0);
}

s32 StartSeqUnlessCurrent(s32 sequenceId, s32 force) {
    s32 startResult;

    gLastSoundRequest = -1;
    if (gIsObjectRequestLocked != 0) {
        return 0;
    }
    startResult = 0;
    if (gCurrentSeqId != sequenceId || force != 0) {
        if (sequenceId < 112) {
            gCurrentSeqId = sequenceId;
            startResult = StartSeqInPlayerSlot(sequenceId);
            SetSeqTempoRatio(gTempoRatio);
        } else {
            StopSeqAndClearRequest(0);
        }
    }
    return startResult;
}

void StopSeqAndClearRequest(s32 fadeFrames) {
    gCurrentSeqId = -1;
    gSoundRequest = -2;
    gLastSoundRequest = -1;
    StopCurrentSeqAndClearState(fadeFrames);
}

static inline BOOL IsLastSoundRequestNone(void) {
    return gLastSoundRequest == -1;
}

void StopSeqIfNoRequestAndSetLoadPending(s32 fadeFrames) {
    if (IsLastSoundRequestNone()) {
        StopSeqAndClearRequest(fadeFrames);
    }
    gIsSlotSeqLoadPending = 1;
}

BOOL IsCurrentSeqSlotEmpty(void) {
    return IsCurrentSeqHandleSet() == 0;
}

void SetSoundRequest(s32 request) {
    gSoundRequest = request;
}

void RequestSoundEndIfLastRequest(s32 requestId) {
    if (gLastSoundRequest == requestId) {
        gSoundRequest = -1;
        gEndRequestedSoundId = requestId;
    }
}

s32 TrySetTempoRatio(u16 ratio) {
    if (gTempoRatio == ratio) {
        return 0;
    }
    gTempoRatio = ratio;
    return SetSeqTempoRatio(ratio);
}

void StopSeqAndAllSeqArcSlots(void) {
    StopSeqAndClearRequest(0);
    StopAllSeqArcSlots(0);
}

void ResetHeapAndLoadGroup(s32 groupId) {
    RestoreSoundHeapBaseState();
    LoadSoundGroupUnlessCurrent(groupId);
    ResetSoundStateSeqCountAndGroupId();
}

void ResetHeapAndLoadSeqAndGroup(s32 sequenceId, s32 groupId) {
    RestoreSoundHeapBaseState();
    if (sequenceId != 112) {
        LoadSeqAndSaveHeapState(sequenceId);
    }
    if (groupId != 57) {
        LoadSoundGroupUnlessCurrent(groupId);
    }
    ResetSoundStateSeqCountAndGroupId();
}

void ResetHeapAndLoadSeqAndGroupLists(const u32 *sequenceIds, const u32 *groupIds) {
    RestoreSoundHeapBaseState();
    if (sequenceIds != NULL) {
        for (;;) {
            if (*sequenceIds == 112) {
                break;
            }
            LoadSeqAndSaveHeapState(*sequenceIds);
            sequenceIds++;
        }
    }
    if (groupIds != NULL) {
        for (;;) {
            if (*groupIds == 57) {
                break;
            }
            LoadSoundGroupUnlessCurrent(*groupIds);
            groupIds++;
        }
    }
    ResetSoundStateSeqCountAndGroupId();
}

void LoadGroupSixAndSetPlayableCountTwo(void) {
    LoadSoundGroupUnlessCurrent(6);
    SetThreePlayersPlayableSeqCount(2);
}

void ResetHeapAndLoadSeqAndGroupZero(s32 sequenceId) {
    RestoreSoundHeapBaseState();
    if (sequenceId != -1) {
        LoadSeqAndSaveHeapState(sequenceId);
    }
    LoadSoundGroupUnlessCurrent(0);
    ResetSoundStateSeqCountAndGroupId();
}

void ResetHeapLoadSeqListAndGroupZero(u32 *sequenceIds) {
    RestoreSoundHeapBaseState();
    if (sequenceIds != NULL) {
        for (;;) {
            if (*sequenceIds == 112) {
                break;
            }
            LoadSeqAndSaveHeapState(*sequenceIds);
            sequenceIds++;
        }
    }
    LoadSoundGroupUnlessCurrent(0);
    ResetSoundStateSeqCountAndGroupId();
}

void LoadGroupWhenIdDiffers(void) {
    s32 groupId;

    if (gIsPlayerHeapCreated == 0) {
        LoadSlotSeqIfPending();
    }
    groupId = gCourseTables[0].mRecord->mSoundGroupId;
    if (groupId == 0) {
        groupId = 7;
    }
    if (groupId >= 57) {
        groupId = 0;
    }
    if (gCurrentGroupId != groupId) {
        RestoreSoundHeapState();
        LoadSoundGroupUnlessCurrent(groupId);
        SetThreePlayersPlayableSeqCount(GetSlotCount());
        gCurrentGroupId = groupId;
    }
    ClearUnreadSoundWord();
}

void ResetHeapAndLoadGroupOne(void) {
    RestoreSoundHeapBaseState();
    LoadSoundGroupUnlessCurrent(1);
    ResetSoundStateSeqCountAndGroupId();
}

void LoadSlotSeqIfPending(void) {
    if (gEntryMenuCycleValue == -2) {
        return;
    }
    if (gIsSlotSeqLoadPending == 0) {
        return;
    }
    if (gIsSlotSeqLoaded != 0) {
        RestoreSoundHeapStateBy(gIsSlotSeqLoaded);  // PORT: the original leaves the number in r0
    }
    LoadSeqAndSaveHeapState(GetSlotSeqId(gCurrentSlot));
    gIsSlotSeqLoaded = 1;
    gIsSlotSeqLoadPending = 0;
    gCurrentGroupId = 57;
}

static inline BOOL IsLinkSessionActive(void) {
    return gLinkSessionKind != 0;
}

void CreatePlayerHeapOrLoadSequences(void) {
    RestoreSoundHeapBaseState();
    gIsPlayerHeapCreated = 0;
    if (gEntryMenuCycleValue != -2) {
        if (IsScreenIndexListed(gTileMapView, gCourseTables[2].mBackgroundEntries->mScreenIndex) != 0) {
            if (CreatePlayerHeapAndSaveState() != 0) {
                gIsPlayerHeapCreated = 1;
            }
        }
        if (gIsPlayerHeapCreated == 0) {
            LoadSeqAndSaveHeapState(4);
            LoadSeqAndSaveHeapState(28);
            LoadSeqAndSaveHeapState(5);
            LoadSeqAndSaveHeapState(2);
            LoadSeqAndSaveHeapState(3);
            LoadSeqAndSaveHeapState(18);
            if (IsLinkSessionActive()) {
                LoadSeqAndSaveHeapState(8);
            }
        }
    }
    ResetSoundState();
}
