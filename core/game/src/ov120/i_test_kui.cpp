#include "ov120/i_test_kui.h"
#include "main/save_blocks.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "signed_word_pair.h"
#include "neighbor_slope_rules.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/sound_requests.h"
#include "main/emitter_managers.h"
#include "ov120/common.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "autoload_3/scratch_matrix.h"
#include "main/display_and_geometry_init.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "heap_block_free_and_resize.h"
#include "ov000/tile_map_view_ov000.h"
#include "angle.h"
#include "main/sound_ids.h"

// mKind: the delay and hold frame counts take twelve bits of the creation parameter (full) or one byte each
// with a scaled offset.
#define I_TEST_KUI_KIND_FULL_FRAME_COUNTS 0
#define I_TEST_KUI_KIND_BYTE_FRAME_COUNTS_OFFSET 1

const s16 gShortEaseTable[28] = {0x8,  0xf,  0x17, 0x20, 0x28, 0x31, 0x3a, 0x43, 0x4d, 0x56, 0x60,  0x6b,  0x75,  0x80,
                                 0x8b, 0x96, 0xa2, 0xad, 0xb9, 0xc6, 0xd2, 0xdf, 0xec, 0xf9, 0x100, 0x100, 0x100, 0x0};
u8 gIsSoundStarted;
const ColliderParams gITestKuiCase3FirstColliderParams = {
    -0xe0000, 0x0, 0xd0000, 0x1d000, 4, 0, 0xd1, 0x0, 0x0, ResolveEnemyOrPlayerContact};
s32 gLastUpdateStamp = -1;
const ColliderParams gITestKuiCase3SecondColliderParams = {-0x8000, 0x0,  0x8000, 0x8000, 4,
                                                           0,       0xd1, 0x0,    0x0,    ResolveEnemyOrPlayerContact};
const ColliderParams gITestKuiCase0SecondColliderParams = {0x0, 0x8000, 0x18000, 0x8000, 4,
                                                           0,   0xd1,   0x0,     0x0,    ResolveEnemyOrPlayerContact};
const s16 gLongEaseTable[112] = {
    0x1,  0x2,  0x3,  0x4,  0x5,  0x6,  0x7,  0x8,  0x9,  0xa,  0xb,  0xc,  0xd,  0xe,  0xf,  0x10, 0x10, 0x10, 0x10,
    0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x11, 0x11, 0x12, 0x13, 0x15, 0x16, 0x18, 0x1a, 0x1c, 0x1e, 0x21, 0x24,
    0x27, 0x2a, 0x2d, 0x30, 0x33, 0x36, 0x39, 0x3c, 0x3f, 0x42, 0x45, 0x48, 0x4b, 0x4e, 0x51, 0x54, 0x57, 0x5a, 0x5d,
    0x60, 0x63, 0x66, 0x69, 0x6c, 0x6f, 0x72, 0x75, 0x78, 0x7b, 0x7e, 0x81, 0x84, 0x87, 0x8a, 0x8d, 0x90, 0x93, 0x96,
    0x99, 0x9c, 0x9f, 0xa2, 0xa5, 0xa8, 0xab, 0xae, 0xb1, 0xb4, 0xb7, 0xba, 0xbd, 0xc0, 0xc3, 0xc6, 0xc9, 0xcc, 0xcf,
    0xd2, 0xd5, 0xd8, 0xdb, 0xde, 0xe1, 0xe4, 0xe7, 0xea, 0xed, 0xf0, 0xf3, 0xf6, 0xf9, 0xfc, 0xff, 0x100};
const ColliderParams gITestKuiCase1FirstColliderParams = {0x0, -0xe0000, 0x1d000, 0xd0000, 4,
                                                          0,   0xd1,     0x0,     0x0,     ResolveEnemyOrPlayerContact};
const ColliderParams gITestKuiCase1SecondColliderParams = {0x0, -0x8000, 0x18000, 0x8000, 4,
                                                           0,   0xd1,    0x0,     0x0,    ResolveEnemyOrPlayerContact};
const ColliderParams gITestKuiCase2FirstColliderParams = {0xe0000, 0x0,  0xd0000, 0x1d000, 4,
                                                          0,       0xd1, 0x0,     0x0,     ResolveEnemyOrPlayerContact};
const ColliderParams gITestKuiCase2SecondColliderParams = {0x8000, 0x0,  0x8000, 0x8000, 4,
                                                           0,      0xd1, 0x0,    0x0,    ResolveEnemyOrPlayerContact};
const s16 gMediumEaseTable[48] = {0x1,  0x2,  0x3,  0x4,  0x5,  0x6,  0x7,  0x8,  0x9,  0xa,  0xb,   0xc,
                                  0xd,  0xe,  0xf,  0x10, 0x10, 0x11, 0x13, 0x15, 0x19, 0x1d, 0x22,  0x29,
                                  0x30, 0x37, 0x40, 0x4a, 0x54, 0x5e, 0x68, 0x72, 0x7c, 0x86, 0x90,  0x9a,
                                  0xa4, 0xae, 0xb8, 0xc2, 0xcc, 0xd6, 0xe0, 0xea, 0xf4, 0xfe, 0x100, 0x100};
ProcessKindRecord gKindRecord222 = {{CreateITestKuiKind222, 0xde, 0x10e}, LoadITestKuiNsbmd};
ProcessKindRecord gKindRecord221 = {{CreateITestKuiKind221, 0xdd, 0x10d}, LoadITestKuiNsbmd};
const ColliderParams gITestKuiCase0FirstColliderParams = {0x0, 0xe0000, 0x1d000, 0xd0000, 4,
                                                          0,   0xd1,    0x0,     0x0,     ResolveEnemyOrPlayerContact};
ProcessKindRecord gKindRecord220 = {{CreateITestKuiKind220, 0xdc, 0x10c}, LoadITestKuiNsbmd};
ProcessKindRecord gKindRecord218 = {{CreateITestKuiKind218, 0xda, 0x10a}, LoadITestKuiNsbmd};
ProcessKindRecord gKindRecord219 = {{CreateITestKuiKind219, 0xdb, 0x10b}, LoadITestKuiNsbmd};
ProcessKindRecord gKindRecord223 = {{CreateITestKui, 0xdf, 0x10f}, LoadITestKuiNsbmd};

Process *CreateITestKuiKind216(void) {
    return new ITestKui;
}

Process *CreateITestKuiKind217(void) {
    return new ITestKui;
}

Process *CreateITestKuiKind218(void) {
    return new ITestKui;
}

Process *CreateITestKuiKind219(void) {
    return new ITestKui;
}

Process *CreateITestKuiKind220(void) {
    return new ITestKui;
}

Process *CreateITestKuiKind221(void) {
    return new ITestKui;
}

Process *CreateITestKuiKind222(void) {
    return new ITestKui;
}

Process *CreateITestKui(void) {
    return new ITestKui;
}

ITestKuiGroup::ITestKuiGroup() {
    mMemberCount = 0;
    mStartStamp = 0;
    mIsStarted = 0;
    for (s32 memberIndex = 0; memberIndex < 12; memberIndex++) {
        mMembers[memberIndex] = NULL;
    }
}

ITestKuiGroup::~ITestKuiGroup() {}

void ClearSoundStartedFlag(void) {
    gIsSoundStarted = 0;
}

void SetSoundStartedFlag(void) {
    gIsSoundStarted = 1;
}

BOOL IsSoundStartedFlagClear(void) {
    return gIsSoundStarted == 0;
}

void ITestKuiGroup::AdvanceMembers() {
    for (s32 slot = 0; slot < 12; slot++) {
        if (mMembers[slot] != NULL) {
            mMembers[slot]->AdvanceMotion();
        }
    }
}

void ITestKuiGroup::StartIfAnyMemberInView() {
    for (s32 slot = 0; slot < 12; slot++) {
        if (mMembers[slot] != NULL) {
            if (mMembers[slot]->IsInsideNearestSlotView() != 0) {
                mStartStamp = gCourseFrames;
                mIsStarted = 1;
                return;
            }
        }
    }
}

BOOL ITestKuiGroup::AddMember(ITestKui *member) {
    if (mMemberCount >= 12) {
        return FALSE;
    }
    if (mMemberCount == 0) {
        mStartStamp = gCourseFrames;
    }
    for (s32 slot = 0; slot < 12; slot++) {
        if (mMembers[slot] == NULL) {
            mMembers[slot] = member;
            mMemberCount = mMemberCount + 1;
            return TRUE;
        }
    }
    return FALSE;
}

BOOL ITestKuiGroup::RemoveMember(ITestKui *member) {
    for (s32 slot = 0; slot < 12; slot++) {
        if (mMembers[slot] == member) {
            mMembers[slot] = NULL;
            mMemberCount = mMemberCount - 1;
            if (mMemberCount == 0) {
                mIsStarted = 0;
            }
            return TRUE;
        }
    }
    return FALSE;
}

BOOL AdvanceGroups(s32 funcArgument) {
    ClearSoundStartedFlag();
    for (s32 groupIndex = 0; groupIndex < 3; groupIndex++) {
        ITestKuiGroup *group = &gGroups[groupIndex];
        if (group->mMemberCount != 0) {
            BOOL isNotStarted = group->mIsStarted == 0;
            if (isNotStarted) {
                group->StartIfAnyMemberInView();
            } else {
                group->AdvanceMembers();
            }
        }
    }
    return TRUE;
}

BOOL ITestKui::IsInsideNearestSlotView() {
    BoundsRect boundsRects[4] = {
        {0, 0xe0000, 0x20000, 0x1c0000},
        {0, 0xfff20000, 0x20000, 0x1c0000},
        {0xe0000, 0, 0x1c0000, 0x20000},
        {0xfff20000, 0, 0x1c0000, 0x20000},
    };
    SlotPlayer *nearestSlotObject = FindNearestSlotObject(NULL, NULL);
    return IsBoundsOutsideView(&mPos, &boundsRects[mUnk_3f3], nearestSlotObject->mOwnerSlot) == 0;
}

void ITestKui::AdvanceMotion() {
    u32 cycleFrame;
    if (((mCreationParam >> 24) & 3) == 0) {
        ITestKuiGroup *group = &gGroups[mGroupIndex];
        cycleFrame = (mCycleOffset + gCourseFrames - group->mStartStamp) %
                     (mFallingFrameCount + mDelayFrameCount + mRisingFrameCount + mHoldFrameCount);
    } else {
        s32 cycleLength = mFallingFrameCount + mDelayFrameCount + mRisingFrameCount + mHoldFrameCount;
        mCycleFrameIndex++;
        mCycleFrameIndex %= cycleLength;
        cycleFrame = mCycleFrameIndex;
    }
    s32 stageFrame = 0;
    u8 holdStart = 0;
    s32 offset;
    switch (ComputeCycleStage(&stageFrame, &holdStart, cycleFrame)) {
        case 0:
            offset = 0;
            break;
        case 1: {
            s32 k = stageFrame;
            offset = (this->*mRisingCurveFunc)(k);
        } break;
        case 2:
            offset = 0x100000;
            break;
        case 3: {
            s32 k = stageFrame;
            offset = (this->*mFallingCurveFunc)(k);
        } break;
        case -1:
            return;
    }
    if (holdStart != 0) {
        StartShakeAndSoundOncePerUpdate();
    }
    if (mKind != I_TEST_KUI_KIND_FULL_FRAME_COUNTS) {
        switch ((mCreationParam >> 20) & 0xf) {
            case 1:
                offset = (offset * 7) / 16;
                break;
            case 2:
                offset = (offset * 14) / 16;
                break;
            case 3:
                offset = (offset * 10) / 16;
                break;
        }
    }
    if (mUnk_3f3 == 0) {
        mPos.y = mHomeCoord - offset;
    } else if (mUnk_3f3 == 1) {
        mPos.y = offset + mHomeCoord;
    } else if (mUnk_3f3 == 2) {
        mPos.x = mHomeCoord - offset;
    } else if (mUnk_3f3 == 3) {
        mPos.x = offset + mHomeCoord;
    }
    s32 yLimit = gSurfaceHeights[gCurrentSlot];
    s8 atOrBelowLimit;
    if (mPos.y <= yLimit) {
        atOrBelowLimit = 1;
    } else {
        atOrBelowLimit = 0;
    }
    if (mAtOrBelowLimit == atOrBelowLimit) {
        return;
    }
    Vector emitterPosition;
    emitterPosition.x = mPos.x;
    emitterPosition.y = yLimit;
    emitterPosition.z = 0x200000;
    StartSoundId(SE_OBJ_SPRAY, &mPos);
    if (atOrBelowLimit != 0) {
        CreateEmitterAt(0x110, &emitterPosition);
        CreateEmitterAt(0x111, &emitterPosition);
        AddSurfaceRipple(mPos.x, 3);
    } else {
        AddSurfaceRipple(mPos.x, 2);
    }
    mAtOrBelowLimit = atOrBelowLimit;
}

s32 ITestKui::LookupMediumEase(s32 frame) {
    return gMediumEaseTable[frame] << 12;
}

s32 ITestKui::LookupShortEase(s32 frame) {
    return gShortEaseTable[frame] << 12;
}

s32 ITestKui::LookupLongEase(s32 frame) {
    return gLongEaseTable[frame] << 12;
}

s32 ITestKui::ComputeLinearDecrease(s32 frame) {
    return 0x100000 - (0x100000 / mFallingFrameCount) * frame;
}

s32 ITestKui::LookupShortEaseReversed(s32 frame) {
    return 0x100000 - (gShortEaseTable[frame] << 12);
}

s32 ITestKui::ComputeLinearDecrease2(s32 frame) {
    return 0x100000 - (0x100000 / mFallingFrameCount) * frame;
}

void ITestKui::StartShakeAndSoundOncePerUpdate() {
    StartShakeOnMatchingSlots(4, mContainingRectId);
    if (IsSoundStartedFlagClear() == 0) {
        return;
    }
    Vector soundPos;
    s32 depthZ = mPos.z;
    s32 viewCenterY = ComputeViewCenterY(0);
    soundPos.x = ComputeViewCenterX(0);
    soundPos.y = viewCenterY;
    soundPos.z = depthZ;
    StartSoundId(SE_EMY_BATTAN_FALLDOWN, &soundPos);
    SetSoundStartedFlag();
}

s32 ITestKui::ComputeCycleStage(s32 *outFrame, u8 *outHoldStart, u32 cycleFrame) {
    s32 stageBounds[5];
    stageBounds[0] = 0;
    stageBounds[1] = mDelayFrameCount;
    stageBounds[2] = stageBounds[1] + mRisingFrameCount;
    stageBounds[3] = stageBounds[2] + mHoldFrameCount;
    stageBounds[4] = stageBounds[3] + mFallingFrameCount;
    *outHoldStart = 0;
    if (cycleFrame == stageBounds[2]) {
        *outHoldStart = 1;
    }
    for (s32 stage = 0; stage < 4; stage++) {
        if (cycleFrame >= stageBounds[stage]) {
            if (cycleFrame < stageBounds[stage + 1]) {
                *outFrame = cycleFrame - stageBounds[stage];
                return stage;
            }
        }
    }
    return -1;
}

BOOL ITestKui::AdvanceNormalState() {
    s32 courseFrames = gCourseFrames;
    if (courseFrames != gLastUpdateStamp) {
        AdvanceGroups(0);
        gLastUpdateStamp = courseFrames;
    }
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

BOOL LoadITestKuiNsbmd(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_TEST_KUI_NSBMD, 0);
    return TRUE;
}

BOOL ITestKui::TryCreateModelsOrLocateTexture() {
    if (!mITestKuiNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_I_TEST_KUI_NSBMD), 0, 0)) {
        return FALSE;
    }
    return TRUE;
}

s32 ITestKui::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    switch (mKindNumber) {
        case 0xd8:
            mKind = I_TEST_KUI_KIND_FULL_FRAME_COUNTS;
            mUnk_3f3 = 0;
            break;
        case 0xd9:
            mKind = I_TEST_KUI_KIND_FULL_FRAME_COUNTS;
            mUnk_3f3 = 1;
            break;
        case 0xda:
            mKind = I_TEST_KUI_KIND_FULL_FRAME_COUNTS;
            mUnk_3f3 = 2;
            break;
        case 0xdb:
            mKind = I_TEST_KUI_KIND_FULL_FRAME_COUNTS;
            mUnk_3f3 = 3;
            break;
        case 0xdc:
            mKind = I_TEST_KUI_KIND_BYTE_FRAME_COUNTS_OFFSET;
            mUnk_3f3 = 0;
            break;
        case 0xdd:
            mKind = I_TEST_KUI_KIND_BYTE_FRAME_COUNTS_OFFSET;
            mUnk_3f3 = 1;
            break;
        case 0xde:
            mKind = I_TEST_KUI_KIND_BYTE_FRAME_COUNTS_OFFSET;
            mUnk_3f3 = 2;
            break;
        case 0xdf:
            mKind = I_TEST_KUI_KIND_BYTE_FRAME_COUNTS_OFFSET;
            mUnk_3f3 = 3;
            break;
    }
    mGroupIndex = (mCreationParam >> 28) & 3;
    gGroups[mGroupIndex].AddMember(this);
    if (mUnk_3f3 <= 1) {
        mHomeCoord = mPos.y;
    } else if (mUnk_3f3 == 2 || mUnk_3f3 == 3) {
        mHomeCoord = mPos.x;
    }
    if (((mCreationParam >> 31) & 1) != 0) {
        mPos.z = -0x180000;
    } else {
        mPos.z = 0x80000;
    }
    mPos.z = mPos.z + (GetTotalMemberCount() << 8);
    mDelayFrameCount = 0xfff & (mCreationParam >> 12);
    if (mKind != I_TEST_KUI_KIND_FULL_FRAME_COUNTS) {
        mDelayFrameCount = mDelayFrameCount & 0xff;
    }
    mHoldFrameCount = mCreationParam & 0xfff;
    if (mKind != I_TEST_KUI_KIND_FULL_FRAME_COUNTS) {
        mHoldFrameCount = mHoldFrameCount & 0xff;
    }
    InitCurves();
    InitCycleFrames();
    InitColliders();
    if (mPos.y <= gSurfaceHeights[gCurrentSlot]) {
        mAtOrBelowLimit = 1;
    } else {
        mAtOrBelowLimit = 0;
    }
    mPendingReactions = 1;
    return TRUE;
}

void ITestKui::InitCurves() {
    static ITestKuiCurve risingCurves[3] = {
        {0x30, &ITestKui::LookupMediumEase},
        {0x1b, &ITestKui::LookupShortEase},
        {0x70, &ITestKui::LookupLongEase},
    };
    static ITestKuiCurve fallingCurves[3] = {
        {0x6e, &ITestKui::ComputeLinearDecrease},
        {0x1b, &ITestKui::LookupShortEaseReversed},
        {0xc8, &ITestKui::ComputeLinearDecrease2},
    };
    mRisingFrameCount = risingCurves[mGroupIndex].mFrameCount;
    mRisingCurveFunc = risingCurves[mGroupIndex].mCurveFunc;
    mFallingFrameCount = fallingCurves[mGroupIndex].mFrameCount;
    mFallingCurveFunc = fallingCurves[mGroupIndex].mCurveFunc;
}

void ITestKui::InitColliders() {
    switch (mUnk_3f3) {
        case 0:
            mFirstCollider.SetupCollider(this, &gITestKuiCase0FirstColliderParams, 0);
            mSecondCollider.SetupCollider(this, &gITestKuiCase0SecondColliderParams, 0);
            mSecondCollider.mShapeKind = COLLIDER_SHAPE_KIND_Y_SLOPE;
            mSecondCollider.mFirstEdgeStartOffset = -0x10000;
            mSecondCollider.mSecondEdgeStartOffset = 0x10000;
            mSecondCollider.mFirstEdgeEndOffset = -0x1000;
            mSecondCollider.mSecondEdgeEndOffset = 0x1000;
            break;
        case 1:
            mFirstCollider.SetupCollider(this, &gITestKuiCase1FirstColliderParams, 0);
            mSecondCollider.SetupCollider(this, &gITestKuiCase1SecondColliderParams, 0);
            mSecondCollider.mShapeKind = COLLIDER_SHAPE_KIND_Y_SLOPE;
            mSecondCollider.mFirstEdgeStartOffset = -0x1000;
            mSecondCollider.mSecondEdgeStartOffset = 0x1000;
            mSecondCollider.mFirstEdgeEndOffset = -0x10000;
            mSecondCollider.mSecondEdgeEndOffset = 0x10000;
            break;
        case 2:
            mFirstCollider.SetupCollider(this, &gITestKuiCase2FirstColliderParams, 0);
            mSecondCollider.SetupCollider(this, &gITestKuiCase2SecondColliderParams, 0);
            mSecondCollider.mShapeKind = COLLIDER_SHAPE_KIND_X_SLOPE;
            mSecondCollider.mFirstEdgeStartOffset = 0x1000;
            mSecondCollider.mSecondEdgeStartOffset = -0x1000;
            mSecondCollider.mFirstEdgeEndOffset = 0x10000;
            mSecondCollider.mSecondEdgeEndOffset = -0x10000;
            break;
        case 3:
            mFirstCollider.SetupCollider(this, &gITestKuiCase3FirstColliderParams, 0);
            mSecondCollider.SetupCollider(this, &gITestKuiCase3SecondColliderParams, 0);
            mSecondCollider.mShapeKind = COLLIDER_SHAPE_KIND_X_SLOPE;
            mSecondCollider.mFirstEdgeStartOffset = 0x10000;
            mSecondCollider.mSecondEdgeStartOffset = -0x10000;
            mSecondCollider.mFirstEdgeEndOffset = 0x1000;
            mSecondCollider.mSecondEdgeEndOffset = -0x1000;
            break;
    }
    mFirstCollider.mDepthFilter = gDepthFilterByIndex[(mCreationParam >> 31) & 1];
    mSecondCollider.mDepthFilter = gDepthFilterByIndex[(mCreationParam >> 31) & 1];
    mFirstCollider.AddToColliderList();
    mSecondCollider.AddToColliderList();
}

void ITestKui::InitCycleFrames() {
    u32 creationParam = mCreationParam;
    if (((creationParam >> 24) & 3) == 2) {
        mCycleFrameIndex = mDelayFrameCount + mRisingFrameCount;
        return;
    }
    if ((creationParam & 0x8000000) != 0) {
        mCycleOffset = 0;
        mCycleFrameIndex = 0;
    } else {
        mCycleOffset = mDelayFrameCount;
        mCycleFrameIndex = mDelayFrameCount;
    }
}

s32 GetTotalMemberCount(void) {
    s32 totalCount = 0;
    for (s32 groupIndex = 0; groupIndex < 3; groupIndex++) {
        totalCount += gGroups[groupIndex].mMemberCount;
    }
    return totalCount;
}

s32 ITestKui::DrawObject() {
    Vector drawPosition(mPos);
    Rotation drawRotation = mRotation;
    if (mUnk_3f3 == 0) {
        drawPosition.y = drawPosition.y + 0xe0000;
        drawRotation.mAngleZ = 0;
    } else if (mUnk_3f3 == 1) {
        drawPosition.y = drawPosition.y - 0xe0000;
        drawRotation.mAngleZ = -ANGLE_HALF_TURN;
    } else if (mUnk_3f3 == 2) {
        drawPosition.x = drawPosition.x + 0xe0000;
        drawRotation.mAngleZ = -ANGLE_QUARTER_TURN;
    } else if (mUnk_3f3 == 3) {
        drawPosition.x = drawPosition.x - 0xe0000;
        drawRotation.mAngleZ = ANGLE_QUARTER_TURN;
    }
    WriteTranslationMatrix(&gScratchMatrix, drawPosition.x, drawPosition.y, drawPosition.z);
    ConcatRotationMatrixY(&gScratchMatrix, drawRotation.mAngleY);
    ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    mITestKuiNsbmd.mDrawMatrix = gScratchMatrix;
    ModelRender *modelRender = &mITestKuiNsbmd;
    modelRender->DrawWithScale(&mScale);
    return TRUE;
}

void ITestKui::NotifyEndRequested() {}

s32 ITestKui::Release() {
    gGroups[mGroupIndex].RemoveMember(this);
    mFirstCollider.RemoveFromColliderList();
    mSecondCollider.RemoveFromColliderList();
    return TRUE;
}

BOOL ITestKui::TryClaimContactFromPlayer(Collider *ownCollider, Collider *otherCollider) {
    return FALSE;
}

ProcessKindRecord gKindRecord217 = {{CreateITestKuiKind217, 0xd9, 0x109}, LoadITestKuiNsbmd};
ITestKuiGroup gGroups[3];
ProcessKindRecord gKindRecord216 = {{CreateITestKuiKind216, 0xd8, 0x108}, LoadITestKuiNsbmd};
