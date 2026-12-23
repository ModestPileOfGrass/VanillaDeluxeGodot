#include "coop.h"  // PORT: coop
#include "ov042/killer_creator.h"
#include "main/sound_requests.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov000/reactive_object.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov042/killer_cannon.h"
#include "ov042/killer.h"
#include "ov000/tile_contact_find.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "autoload_3/scratch_matrix.h"
#include "main/file_slot_loading.h"
#include "main/kind_overlays.h"
#include "main/display_and_geometry_init.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "ov010/common.h"
#include "itcm/tile_contact_itcm.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "model_material_set.h"
#include "ov000/world_object.h"
#include "ov000/course_scene.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

// Values of mKind: the large cannon firing a big shot and the cannon firing small shots.
#define KILLER_CANNON_KIND_MAGNUM 0
#define KILLER_CANNON_KIND_KILLER 1

// Values of mDirectionKind.
#define KILLER_CANNON_DIRECTION_KIND_NEAREST 0
#define KILLER_CANNON_DIRECTION_KIND_LEFT 1

// Values of mPulseState: none, scale up and down after a shot, then flicker.
#define KILLER_CANNON_PULSE_STATE_IDLE 0
#define KILLER_CANNON_PULSE_STATE_SCALE_PULSE 1
#define KILLER_CANNON_PULSE_STATE_FLICKER 2

// Frames mTimer waits between shots; touching the cannon also resets it.
#define KILLER_CANNON_FIRE_INTERVAL_FRAMES 192

const s32 gHeapSizeByKind[2] = {0x60, 0x40};
const s32 gCreateVerticalOffsetByKind[2] = {0x30000, 0x18000};
ProcessKindRecord gMagnumBatteryRecord = {{CreateMagnumBattery, 0xf9, 0x25}, LoadMagnumBatteryFiles};
const s32 gPartVelocityXPairs[8] = {-0x7000, 0x7000, -0x6000, 0x6000, -0x6800, 0x6800, -0x7800, 0x7800};
const s32 gVelocityXPerCallBySide[2] = {0x100, -0x100};
KillerCannonFn gAdvanceCreateOrBreakApartFunc = &KillerCannon::AdvanceCreateOrBreakApart;
ProcessKindRecord gKillerCannonRecord = {{CreateKillerCannon, 0xf8, 0x24}, LoadKillerCannonFiles};
KillerCannonFn gDefeatedFlightFuncEntry = &KillerCannon::AdvanceDefeatedFlightState;
const s32 gPartVelocityYTable[4] = {0x4000, 0x3800, 0x3000, 0x4800};

Process *CreateKillerCannon() {
    return new KillerCannon();
}

Process *CreateMagnumBattery() {
    return new MagnumBattery();
}

KillerCannon::KillerCannon() {}

KillerCannon::~KillerCannon() {}

void FlagStrikeOrResetTimerUnlessBlocked(KillerCannon *cannon, SlotPlayer *other) {
    BOOL isTypeOne = other->mGroup == 1;
    if (isTypeOne == 0) {
        return;
    }
    if ((u8) (gExecuteBlockedMask & 4) != 0) {
        return;
    }
    if ((gCourseSceneFlags & 1) != 0) {
        return;
    }
    BOOL isGiant = other->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
    if (isGiant != 0 && cannon->mKind != KILLER_CANNON_KIND_MAGNUM) {
        s8 slotIndex = other->mOwnerSlot;
        cannon->mIsStruck = 1;
        cannon->mStruckSlots[slotIndex] = slotIndex;
        cannon->mIsRightOfPlayer = cannon->IsRightOfOther(other);
    } else {
        cannon->mTimer = KILLER_CANNON_FIRE_INTERVAL_FRAMES;
    }
}

void FlagStrikeUnlessBlockedOrResetTimer(KillerCannon *cannon, SlotPlayer *other) {
    BOOL isTypeOne = other->mGroup == 1;
    if (isTypeOne == 0) {
        return;
    }
    BOOL isGiant = other->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
    if (isGiant != 0 && cannon->mKind != KILLER_CANNON_KIND_MAGNUM) {
        if ((u8) (gExecuteBlockedMask & 4) != 0) {
            return;
        }
        if ((gCourseSceneFlags & 1) != 0) {
            return;
        }
        s8 slotIndex = other->mOwnerSlot;
        cannon->mStruckSlots[slotIndex] = slotIndex;
        cannon->mIsStruck = 1;
        cannon->mIsRightOfPlayer = cannon->IsRightOfOther(other);
    } else {
        cannon->mTimer = KILLER_CANNON_FIRE_INTERVAL_FRAMES;
    }
}

BOOL LoadKillerCannonFiles(void) {
    AcquireHeapFileInActiveSlots(0xc705052f, 0);
    AcquireHeapFileInActiveSlots(0xc7060530, 0);
    AcquireHeapFileInActiveSlots(0xc7070531, 0);
    LoadKillerNsbmd();
    return TRUE;
}

BOOL LoadMagnumBatteryFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_MAGNUM_BATTERY_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_MAGNUM_BATTERY2_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_MAGNUM_BATTERY_NSBCA, 0);
    LoadMagKillerNsbmd();
    return TRUE;
}

BOOL KillerCannon::SetCurrentFunc(KillerCannonFn *newFuncEntry) {
    if (mCurrentFuncEntry != newFuncEntry) {
        if (mCurrentFuncEntry != NULL) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->**mCurrentFuncEntry)();
        }
        mCurrentFuncEntry = newFuncEntry;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->**mCurrentFuncEntry)();
    }
    return TRUE;
}

void KillerCannon::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gAdvanceCreateOrBreakApartFunc);
    }
    (this->**mCurrentFuncEntry)();
}

void KillerCannon::AdvancePulseScale() {
    u8 pulseState = mPulseState;
    if (pulseState == KILLER_CANNON_PULSE_STATE_IDLE) {
        return;
    }
    if (pulseState == KILLER_CANNON_PULSE_STATE_SCALE_PULSE) {
        if (mPulseToggle == 0) {
            mPulseScale.y = mPulseScale.y + mScalePerCall;
            if (mPulseScale.y >= mMaxScale) {
                mPulseScale.y = mMaxScale;
                mPulseToggle = mPulseToggle ^ 1;
            }
        } else {
            mPulseScale.y = mPulseScale.y - mScalePerCall;
            if (mPulseScale.y <= mMinScale) {
                mPulseScale.y = mMinScale;
                mPulseToggle = 0;
                mPulseState = KILLER_CANNON_PULSE_STATE_FLICKER;
                mFlickerCount = 0;
            }
        }
        mPulseScale.x = mPulseScale.y;
    } else {
        if (mPulseToggle != 0) {
            mPulseScale.x = mMinScale + 1024;
            mPulseToggle = mPulseToggle ^ 1;
        } else {
            mPulseScale.x = mMinScale;
            mPulseToggle = mPulseToggle ^ 1;
            mFlickerCount = mFlickerCount + 1;
            if (mFlickerCount >= 4) {
                u8 zero = 0;
                mPulseToggle = zero;
                mPulseState = zero;
                mFlickerCount = zero;
            }
        }
    }
}

BOOL KillerCannon::TryCreateWhenTimerEnds() {
    s32 isDue = 0;
    if (mFirstTimer != 0) {
        return FALSE;
    }
    if (mTimer != 0) {
        mTimer = mTimer - 1;
    } else {
        isDue = 1;
    }
    if (isDue != 0) {
        u32 maxCount;
        if (mKind != KILLER_CANNON_KIND_MAGNUM) {
            if (coop_rules_slots() == 2) {
                maxCount = 4;
            } else {
                maxCount = 10;
            }
        }
        mTimer = KILLER_CANNON_FIRE_INTERVAL_FRAMES;
        s32 createVertical = mPos.y + gCreateVerticalOffsetByKind[mKind];
        s32 createHorizontal = mPos.x;
        Vector createPos;
        createPos.x = createHorizontal;
        createPos.y = createVertical;
        createPos.z = 0;
        if (mSegmentCount != 0) {
            createPos.y = mScale.y * (mSegmentCount << 4) + createPos.y;
        }
        u32 createParam;
        u32 isLeftward;
        if (mDirectionKind == KILLER_CANNON_DIRECTION_KIND_NEAREST) {
            createParam = 0;
            isLeftward = GetNearestHorizontalSignBit(this, &mPos);
        } else if (mDirectionKind == KILLER_CANNON_DIRECTION_KIND_LEFT) {
            createParam = 17;
            isLeftward = 1;
        } else {
            createParam = 1;
            isLeftward = 0;
        }
        if (mKind == KILLER_CANNON_KIND_MAGNUM) {
            CreateBigShot(&createPos, createParam);
        } else {
            if (TryCreateSmallShotBelowCount(&createPos, createParam, maxCount) == NULL) {
                return FALSE;
            }
        }
        createPos.z = 0x100000;
        if (mKind == KILLER_CANNON_KIND_MAGNUM) {
            if (isLeftward != 0) {
                createPos.x = mPos.x - 0x20000;
            } else {
                createPos.x = mPos.x + 0x20000;
            }
            CreateEmitterAt(222, &createPos);
            if (isLeftward != 0) {
                createPos.x = createPos.x - 0x8000;
            } else {
                createPos.x = createPos.x + 0x8000;
            }
            CreateEmitterAt(223, &createPos);
            CreateEmitterAt(224, &createPos);
            mIsAnimationRunning = 1;
            mMagnumBatteryNsbmdAndNsbca.mFrameIndexCounter.mFramePosition = 0;
        } else {
            if (isLeftward != 0) {
                createPos.x = mPos.x - 0x8000;
            } else {
                createPos.x = mPos.x + 0x8000;
            }
            CreateEmitterAt(208, &createPos);
            CreateEmitterAt(209, &createPos);
            mPulseToggle = 0;
            mPulseState = KILLER_CANNON_PULSE_STATE_SCALE_PULSE;
        }
        return TRUE;
    }
    return FALSE;
}

BOOL KillerCannon::AdvanceCreateOrBreakApart() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mTimer = 48;
        mUnk_a3d = 0;
    } else if (step != FUNC_STEP_EXIT) {
        if (mIsStruck != 0 && mKind != KILLER_CANNON_KIND_MAGNUM) {
            s32 struckSlot;
            if (mStruckSlots[0] != -1) {
                struckSlot = mStruckSlots[0];
            }
            if (mStruckSlots[1] != -1) {
                struckSlot = mStruckSlots[1];
            }
            AddGaugeValueClamped(struckSlot, 100);
            SetCurrentFunc(&gDefeatedFlightFuncEntry);
        } else {
            if (TryCreateWhenTimerEnds() != 0) {
                mFirstTimer = 32;
            }
        }
        if (mKind == KILLER_CANNON_KIND_MAGNUM && mIsAnimationRunning != 0) {
            if (mMagnumBatteryNsbmdAndNsbca.mFrameIndexCounter.IsAtEnd() != 0) {
                mIsAnimationRunning = 0;
            }
            mMagnumBatteryNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
        }
    }
    return TRUE;
}

BOOL KillerCannon::AdvanceDefeatedFlightState() {
    s32 tileRow;
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        Vector partPos(mPos);
        mMiddlePartPos.x = partPos.x;
        mTopPartPos.x = partPos.x;
        u16 tileColumn = mPos.x - 0x8000 >> 12 & 0xfff0;
        partPos.y = partPos.y + (mScale.y << 3);
        if (mSegmentCount != 0) {
            for (u8 i = 0; i < mSegmentCount; i++) {
                s32 segmentPairOffset = ((AdvanceRandomAndSetCaller() & 0x7fff) * 4 >> 15) * 2;
                mSegmentPos[i].x = partPos.x;
                mSegmentPos[i].y = partPos.y;
                mSegmentVelocity[i].x = gPartVelocityXPairs[mIsRightOfPlayer + (u8) segmentPairOffset];
                mSegmentVelocity[i].y = gPartVelocityYTable[(AdvanceRandomAndSetCaller() & 0x7fff) * 4 >> 15];
                gTileMapView->WriteTileValueFromTable(tileColumn, -(partPos.y + 0x10000 >> 12 & 0xfff0), 0, 0);
                partPos.y = partPos.y + (mScale.y << 4);
            }
        }
        mMiddlePartPos.y = partPos.y;
        tileRow = partPos.y + 0x10000 >> 12 & 0xfff0;
        tileRow = -tileRow;
        gTileMapView->WriteTileValueFromTable(tileColumn, tileRow, 0, 0);
        partPos.y = partPos.y + (mScale.y << 4);
        gTileMapView->WriteTileValueFromTable(tileColumn, -(partPos.y + 0x10000 >> 12 & 0xfff0), 0, 0);
        mTopPartPos.y = partPos.y;
        u8 topPairOffset = ((AdvanceRandomAndSetCaller() & 0x7fff) * 4 >> 15) * 2;
        mTopPartVelocity.x = gPartVelocityXPairs[mIsRightOfPlayer + topPairOffset];
        u8 middlePairOffset = ((AdvanceRandomAndSetCaller() & 0x7fff) * 4 >> 15) * 2;
        mMiddlePartVelocity.x = gPartVelocityXPairs[mIsRightOfPlayer + middlePairOffset];
        mTopPartVelocity.y = gPartVelocityYTable[(AdvanceRandomAndSetCaller() & 0x7fff) * 4 >> 15];
        mMiddlePartVelocity.y = gPartVelocityYTable[(AdvanceRandomAndSetCaller() & 0x7fff) * 4 >> 15];
        mVelocityXPerCall = gVelocityXPerCallBySide[mIsRightOfPlayer];
        StartSoundId(SE_OBJ_DOKAN_BREAK, &partPos);
        mIsBrokenApart = 1;
        mEndTimer = 10 * FRAMES_PER_SECOND;
        mBounds.RemoveFromList();
        mDefeated = 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        mTopPartAngle.mAngleZ = mTopPartAngle.mAngleZ + 0x1000;
        mMiddlePartAngle.mAngleZ = mMiddlePartAngle.mAngleZ + 0x1000;
        mTopPartVelocity.x = mTopPartVelocity.x + mVelocityXPerCall;
        if (mIsRightOfPlayer != 0) {
            if (mTopPartVelocity.x <= 0) {
                mTopPartVelocity.x = 0;
            }
        } else {
            if (mTopPartVelocity.x >= 0) {
                mTopPartVelocity.x = 0;
            }
        }
        mMiddlePartVelocity.x = mMiddlePartVelocity.x + mVelocityXPerCall;
        if (mIsRightOfPlayer != 0) {
            if (mMiddlePartVelocity.x <= 0) {
                mMiddlePartVelocity.x = 0;
            }
        } else {
            if (mMiddlePartVelocity.x >= 0) {
                mMiddlePartVelocity.x = 0;
            }
        }
        mTopPartVelocity.y = mTopPartVelocity.y - 0x380;
        mMiddlePartVelocity.y = mMiddlePartVelocity.y - 0x380;
        if (mTopPartVelocity.y <= -0x4000) {
            mTopPartVelocity.y = -0x4000;
        }
        if (mMiddlePartVelocity.y <= -0x4000) {
            mMiddlePartVelocity.y = -0x4000;
        }
        mTopPartPos += mTopPartVelocity;
        mMiddlePartPos += mMiddlePartVelocity;
        mPos.x = mTopPartPos.x;
        mPos.y = mTopPartPos.y;
        if (mSegmentCount != 0) {
            for (u8 i = 0; i < mSegmentCount; i++) {
                mSegmentAngle[i].mAngleZ = mSegmentAngle[i].mAngleZ + 0x1000;
                mSegmentVelocity[i].x = mSegmentVelocity[i].x + mVelocityXPerCall;
                if (mIsRightOfPlayer != 0) {
                    if (mSegmentVelocity[i].x <= 0) {
                        mSegmentVelocity[i].x = 0;
                    }
                } else {
                    if (mSegmentVelocity[i].x >= 0) {
                        mSegmentVelocity[i].x = 0;
                    }
                }
                mSegmentVelocity[i].y = mSegmentVelocity[i].y - 0x380;
                if (mSegmentVelocity[i].y <= -0x4000) {
                    mSegmentVelocity[i].y = -0x4000;
                }
                mSegmentPos[i] += mSegmentVelocity[i];
            }
        }
        if (mEndTimer != 0) {
            mEndTimer = mEndTimer - 1;
        }
        if (mEndTimer == 0) {
            RequestEndAndAdjustEntry(mDefeated);
        }
    }
    return TRUE;
}

BOOL KillerCannon::TryCreateModelsOrLocateTexture() {
    if (mKind == KILLER_CANNON_KIND_MAGNUM) {
        NNSG3dResFileHeader *modelFile = FindSlotFileData(FILE_ENEMY_MAGNUM_BATTERY_NSBMD);
        NNSG3dResFileHeader *nsbcaFile = FindSlotFileData(FILE_ENEMY_MAGNUM_BATTERY_NSBCA);
        if (mMagnumBatteryNsbmdAndNsbca.TryInitModelAndAnm(modelFile, nsbcaFile, 0, 0, 0) == 0) {
            return FALSE;
        }
        if (mBodyNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_MAGNUM_BATTERY2_NSBMD), 0, 0) == 0) {
            return FALSE;
        }
    } else {
        if (mIKillerHoudaiNsbmd.InitModelRenderObject(FindSlotFileData(0xc7070531), 0, 0) == 0) {
            return FALSE;
        }
        if (mIKillerAshibaNsbmd.InitModelRenderObject(FindSlotFileData(0xc705052f), 0, 0) == 0) {
            return FALSE;
        }
        if (mBodyNsbmd.InitModelRenderObject(FindSlotFileData(0xc7060530), 0, 0) == 0) {
            return FALSE;
        }
    }
    return TRUE;
}

s32 KillerCannon::TryInitOnCreate() {
    if (mKindNumber == PROCESS_KIND_KILLER_CANNON) {
        mKind = KILLER_CANNON_KIND_KILLER;
    } else {
        mKind = KILLER_CANNON_KIND_MAGNUM;
    }
    if (TryCreateFittedHeap(gHeapSizeByKind[mKind], gProcessHeap) == 0) {
        return 0;
    }
    mPendingReactions = mPendingReactions & ~6;
    mPos.y = mPos.y - 0x1000;
    CombineOrClearAllMaterialFlags(mBodyNsbmd.mModelResource, 1, 128);
    CombineOrClearAllMaterialFlags(mBodyNsbmd.mModelResource, 1, 1024);
    if (mKind != KILLER_CANNON_KIND_MAGNUM) {
        CombineOrClearAllMaterialFlags(mIKillerHoudaiNsbmd.mModelResource, 1, 128);
        CombineOrClearAllMaterialFlags(mIKillerHoudaiNsbmd.mModelResource, 1, 1024);
        CombineOrClearAllMaterialFlags(mIKillerAshibaNsbmd.mModelResource, 1, 128);
        CombineOrClearAllMaterialFlags(mIKillerAshibaNsbmd.mModelResource, 1, 1024);
    } else {
        CombineOrClearAllMaterialFlags(mMagnumBatteryNsbmdAndNsbca.mModelResource, 1, 128);
        CombineOrClearAllMaterialFlags(mMagnumBatteryNsbmdAndNsbca.mModelResource, 1, 1024);
        mMagnumBatteryNsbmdAndNsbca.StartAnimation(0, 0x40000000, 0x1000, 0);
    }
    u32 param = mCreationParam;
    u8 i = 0;
    mUnk_a20 = param & 0xf;
    mSegmentCount = (param >> 4) & 0xf;
    mDirectionKind = (param >> 8) & 0xf;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = 0;
    mRotation.mAngleZ = 0;
    mTopPartAngle.mAngleX = 0;
    mTopPartAngle.mAngleY = 0;
    mTopPartAngle.mAngleZ = 0;
    mMiddlePartAngle.mAngleX = 0;
    mMiddlePartAngle.mAngleY = 0;
    mMiddlePartAngle.mAngleZ = 0;
    for (i = 0; i < 16; i++) {
        mSegmentAngle[i].mAngleX = 0;
        mSegmentAngle[i].mAngleY = 0;
        mSegmentAngle[i].mAngleZ = 0;
    }
    mIsBrokenApart = 0;
    mIsStruck = 0;
    s32 extraHeight = 0;
    if (mKind == KILLER_CANNON_KIND_MAGNUM) {
        mSegmentCount = 0;
        mPos.x = mPos.x - 0x8000;
        mScale.x = 0x1000;
        mScale.y = 0x1000;
        mScale.z = 0x1000;
        mScalePerCall = 256;
        mMaxScale = mScale.x * 20 / 16;
    } else {
        mScale.x = 0x1000;
        mScale.y = 0x1000;
        mScale.z = 0x1000;
        if (mSegmentCount != 0) {
            extraHeight = mSegmentCount << 16;
        }
        mScalePerCall = 256;
        mMaxScale = mScale.x * 24 / 16;
    }
    s32 scaleValue = mScale.x;
    mPulseScale.x = scaleValue;
    mPulseScale.y = scaleValue;
    mPulseScale.z = scaleValue;
    mMinScale = mPulseScale.x;
    mPulseToggle = 0;
    mPulseState = KILLER_CANNON_PULSE_STATE_IDLE;
    if (mKind == KILLER_CANNON_KIND_MAGNUM) {
        mBoundsRecord.mLeft = -0x20000;
        mBoundsRecord.mTop = 0x4e000;
        mBoundsRecord.mRight = 0x20000;
        mBoundsRecord.mBottom = 0;
    } else {
        mBoundsRecord.mLeft = -0x8000;
        mBoundsRecord.mTop = extraHeight + 0x21000;
        mBoundsRecord.mRight = 0x8000;
        mBoundsRecord.mBottom = 0;
    }
    mBoundsRecord.mTopContactFunc = FlagStrikeOrResetTimerUnlessBlocked;
    mBoundsRecord.mUndersideContactFunc = NULL;
    mBoundsRecord.mSideContactFunc = (BoundsContactFn) FlagStrikeUnlessBlockedOrResetTimer;
    mBoundsScale.x = mScale.x;
    mBoundsScale.y = mScale.y;
    mBoundsScale.z = mScale.z;
    mBounds.InitFromRecord(this, &mBoundsRecord, 0, 0, &mBoundsScale);
    if (mKind != KILLER_CANNON_KIND_MAGNUM) {
        mBounds.mTileValue = TILE_VALUE_STRIKE_USES_BREAK_TABLE;
        mBounds.mOptionFlags = BOUNDS_OPTION_FLAG_NO_BUMP;
    }
    mBounds.AddToList();
    SetCurrentFunc(&gAdvanceCreateOrBreakApartFunc);
    return 1;
}

s32 KillerCannon::AdvanceOnExecute() {
    AdvanceCurrentFuncOrDefault();
    AdvancePulseScale();
    mBounds.RefreshBounds();
    if (mIsBrokenApart == 0) {
        RequestEndIfOutOfBounds(0);
    }
    mIsStruck = 0;
    mStruckSlots[0] = -1;
    mStruckSlots[1] = -1;
    return 1;
}

s32 KillerCannon::DrawObject() {
    Rotation angles = mRotation;
    Vector drawPos(mPos);
    Vector drawScale(mScale);
    CallWrapPositionFunc(&drawPos, &angles, 1);
    if (mKind == KILLER_CANNON_KIND_MAGNUM) {
        drawPos.z = drawPos.z - 0x1000;
        WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
        ConcatRotationsYXZ(&gScratchMatrix, mRotation.mAngleX, mRotation.mAngleY, mRotation.mAngleZ);
        mBodyNsbmd.mDrawMatrix = gScratchMatrix;
        mBodyNsbmd.DrawWithScale(&drawScale);
        drawScale.x = mPulseScale.x;
        drawScale.y = mPulseScale.y;
        drawScale.z = mPulseScale.z;
        WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
        ConcatRotationsYXZ(&gScratchMatrix, mRotation.mAngleX, mRotation.mAngleY, mRotation.mAngleZ);
        mMagnumBatteryNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
        mMagnumBatteryNsbmdAndNsbca.DrawWithScale(&drawScale);
        return 1;
    } else if (mIsBrokenApart != 0) {
        if (mSegmentCount != 0) {
            for (u8 i = 0; i < mSegmentCount; i++) {
                drawPos.x = mSegmentPos[i].x;
                drawPos.y = mSegmentPos[i].y;
                angles.mAngleX = mSegmentAngle[i].mAngleX;
                angles.mAngleY = mSegmentAngle[i].mAngleY;
                angles.mAngleZ = mSegmentAngle[i].mAngleZ;
                CallWrapPositionFunc(&drawPos, &angles, 1);
                WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
                ConcatRotationsYXZ(&gScratchMatrix, angles.mAngleX, angles.mAngleY, angles.mAngleZ);
                mBodyNsbmd.mDrawMatrix = gScratchMatrix;
                mBodyNsbmd.DrawWithScale(&drawScale);
            }
        }
        drawPos.x = mMiddlePartPos.x;
        drawPos.y = mMiddlePartPos.y;
        angles.mAngleX = mMiddlePartAngle.mAngleX;
        angles.mAngleY = mMiddlePartAngle.mAngleY;
        angles.mAngleZ = mMiddlePartAngle.mAngleZ;
        CallWrapPositionFunc(&drawPos, &angles, 1);
        WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
        ConcatRotationsYXZ(&gScratchMatrix, angles.mAngleX, angles.mAngleY, angles.mAngleZ);
        mIKillerAshibaNsbmd.mDrawMatrix = gScratchMatrix;
        mIKillerAshibaNsbmd.DrawWithScale(&drawScale);
        drawPos.x = mTopPartPos.x;
        drawPos.y = mTopPartPos.y;
        angles.mAngleX = mTopPartAngle.mAngleX;
        angles.mAngleY = mTopPartAngle.mAngleY;
        angles.mAngleZ = mTopPartAngle.mAngleZ;
        CallWrapPositionFunc(&drawPos, &angles, 1);
        WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
        ConcatRotationsYXZ(&gScratchMatrix, angles.mAngleX, angles.mAngleY, angles.mAngleZ);
        mIKillerHoudaiNsbmd.mDrawMatrix = gScratchMatrix;
        mIKillerHoudaiNsbmd.DrawWithScale(&drawScale);
    } else {
        drawPos.y = drawPos.y + (drawScale.y << 3);
        if (mSegmentCount != 0) {
            for (u8 i = 0; i < mSegmentCount; i++) {
                WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
                ConcatRotationsYXZ(&gScratchMatrix, mRotation.mAngleX, mRotation.mAngleY, mRotation.mAngleZ);
                mBodyNsbmd.mDrawMatrix = gScratchMatrix;
                mBodyNsbmd.DrawWithScale(&drawScale);
                drawPos.y = drawPos.y + (drawScale.y << 4);
            }
        }
        WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
        ConcatRotationsYXZ(&gScratchMatrix, mRotation.mAngleX, mRotation.mAngleY, mRotation.mAngleZ);
        mIKillerAshibaNsbmd.mDrawMatrix = gScratchMatrix;
        mIKillerAshibaNsbmd.DrawWithScale(&mScale);
        drawScale.x = mPulseScale.x;
        drawScale.y = mPulseScale.y;
        drawScale.z = mPulseScale.z;
        drawPos.z = drawPos.z - 0x1000;
        drawPos.y = drawPos.y + (mScale.y << 4);
        WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
        ConcatRotationsYXZ(&gScratchMatrix, mRotation.mAngleX, mRotation.mAngleY, mRotation.mAngleZ);
        mIKillerHoudaiNsbmd.mDrawMatrix = gScratchMatrix;
        mIKillerHoudaiNsbmd.DrawWithScale(&drawScale);
    }
    return 1;
}

void KillerCannon::NotifyEndRequested() {}

s32 KillerCannon::Release() {
    mBounds.RemoveFromList();
    return 1;
}
