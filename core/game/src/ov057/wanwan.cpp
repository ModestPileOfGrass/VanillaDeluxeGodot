#include "ov057/wanwan_chain.h"
#include "main/sound_requests.h"
#include "ov057/common.h"
#include "fixed12.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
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
#include "autoload_3/scratch_matrix.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "main/kind_overlays.h"
#include "ov010/course_camera.h"
#include "ov010/model_object.h"
#include "ov010/animated_model_object.h"
#include "ov010/bulge_curve_strip.h"
#include "ov010/transient.h"
#include "ov010/common.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "ov057/w_pile_quad.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "fixed_arctangent.h"
#include "ov057/wanwan.h"
#include "main/sound_ids.h"

enum {
    HANDLER_PATROL_FROM_POST_LUNGE_RIGHT,
    HANDLER_FACE_TARGET_FROM_POST_LUNGE_LEFT,
    HANDLER_FACE_TARGET_FROM_POST_LUNGE_RIGHT,
    HANDLER_FACE_TARGET_FROM_PATROL_LEFT,
    HANDLER_FLY_APART_FROM_GIANT_CONTACT,
};

enum {
    HANDLER_PATROL_FROM_INIT,
    HANDLER_MOVE_AWAY_FROM_ANCHOR_START,
    HANDLER_PATROL_FROM_POST_LUNGE_LEFT,
    HANDLER_FACE_TARGET_FROM_PATROL_RIGHT,
    HANDLER_POST_LUNGE_FROM_LUNGE,
};

enum {
    HANDLER_FLY_APART_FROM_ENEMY_CONTACT,
    HANDLER_FLY_APART_FROM_PLAYER_ATTACK,
    HANDLER_LUNGE_FROM_FACE_TARGET,
};

static inline u8 GetNearestHorizontalSignBitForPos(Vector *position, void *object) {
    return GetNearestHorizontalSignBit(object, position);
}

static inline void RequestEndUnlessAwayOrFlyApart(Wanwan *wanwanObject);

static inline void RequestEndUnlessFlyApart(Wanwan *wanwanObject) {
    if (wanwanObject->mCurrentFunc == &Wanwan::AdvanceFlyApart) {
        return;
    }
    wanwanObject->RequestEnd();
}

inline WanwanFn Wanwan::HandlerForGroup1(s32 use) {
    return use == HANDLER_FLY_APART_FROM_GIANT_CONTACT ? &Wanwan::AdvanceFlyApart
           : use == HANDLER_FACE_TARGET_FROM_PATROL_LEFT ? &Wanwan::AdvanceFaceTarget
           : use == HANDLER_FACE_TARGET_FROM_POST_LUNGE_RIGHT ? &Wanwan::AdvanceFaceTarget
           : use == HANDLER_PATROL_FROM_POST_LUNGE_RIGHT ? &Wanwan::AdvancePatrol
           : &Wanwan::AdvanceFaceTarget;
}
inline WanwanChainFn Wanwan::GetHangFunc() {
    return &WanwanChain::AdvanceHang;
}

ChainLink::ChainLink() {}

Process *CreateWanwan(void) {
    return new Wanwan;
}

BOOL LoadWanwanFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_WANWAN_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_WANWAN_NSBCA, 0);
    LoadWanwanChainNsbmd();
    return TRUE;
}

BOOL Wanwan::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_WANWAN_NSBMD);
    NNSG3dResFileHeader *animationFileData = FindSlotFileData(FILE_ENEMY_WANWAN_NSBCA);
    if (mWanwanNsbmdAndNsbca.TryInitModelAndAnm(modelFileData, animationFileData, 0, 0, 0) == 0) {
        return FALSE;
    }
    return mChain.TryInitModelRenderObject();
}

BOOL Wanwan::SetCurrentFunc(WanwanFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = -1;
            (this->*mCurrentFunc)(funcArgument);
        }
        mCurrentFunc = newFunc;
        mCurrentFuncStep = 0;
        (this->*mCurrentFunc)(funcArgument);
    }
    return TRUE;
}

void Wanwan::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

BOOL Wanwan::AdvanceRotationToFacing() {
    s32 isYawAtEnd = 0;
    mRotation.mAngleY = mRotation.mAngleY + gWanwanYawPerCallByFacing[mFacing];
    s32 yaw = mRotation.mAngleY;
    if (gWanwanEndYawByFacing[0] <= yaw || yaw <= gWanwanEndYawByFacing[1]) {
        isYawAtEnd = 1;
        mRotation.mAngleY = gWanwanEndYawByFacing[mFacing];
    }
    s16 targetPitch = mTargetPitch;
    s16 pitch = mRotation.mAngleX;
    s16 nextPitch;
    if ((s16) (targetPitch - pitch) < 0) {
        nextPitch = pitch - 0x200;
        if ((s16) (targetPitch - nextPitch) > 0) {
            nextPitch = targetPitch;
        }
    } else {
        nextPitch = pitch + 0x200;
        if ((s16) (targetPitch - nextPitch) < 0) {
            nextPitch = targetPitch;
        }
    }
    mRotation.mAngleX = nextPitch;
    return isYawAtEnd;
}

void Wanwan::MarkHomePoint() {
    u32 pointValue = GetPointValue(mHomePos.x, mHomePos.y) | 0x10;
    SetPointValue(mHomePos.x, mHomePos.y, pointValue);
}

void Wanwan::StartMovingAwayFromAnchor() {
    s32 offsetFromAnchorX = mPos.x - mAnchorPos.x;
    if (offsetFromAnchorX < 0) {
        mFacing = FACING_LEFT;
    } else {
        mFacing = FACING_RIGHT;
    }
    s32 awayVelocityX = gWanwanAwayVelocityXByFacing[mFacing];
    mVelocity.x = awayVelocityX;
    mVelocity.y = 0x4000;
    mVelocity.z = 0;
    mTargetVelocity.x = awayVelocityX;
    mTargetVelocity.y = -0x8000;
    mTargetVelocity.z = 0;
    SetCurrentFunc(HandlerForGroup2(HANDLER_MOVE_AWAY_FROM_ANCHOR_START), 0);
}

void Wanwan::RequestEndUnlessFlying() {
    RequestEndUnlessAwayOrFlyApart(this);
}

u16 Wanwan::ComputeAngleToNearestSlotObject() {
    s32 horizontalDistance;
    s32 verticalDistance;
    u16 angle;
    if (FindNearestSlotObject(&horizontalDistance, &verticalDistance) == NULL) {
        angle = 0;
    } else {
        angle = FX_Atan2Idx(verticalDistance << 12, horizontalDistance << 12);
        if (angle > 0xc000) {
            angle = 0;
        } else if (angle > 0x8000) {
            angle = 0x8000;
        }
        if (angle <= 0xe38) {
            angle = (angle + (((AdvanceRandomAndSetCaller() & 0x7fff) << 1 >> 15) << 12));
        } else if (angle >= 0x71c8) {
            angle = (angle - (((AdvanceRandomAndSetCaller() & 0x7fff) << 1 >> 15) << 12));
        }
    }
    return angle;
}

void Wanwan::RefreshColliderOffset() {
    s32 pitchIndex = (u16) -mRotation.mAngleX >> 4;
    s32 yawIndex = (u16) mRotation.mAngleY >> 4;
    s32 distance = mColliderDistance;
    s32 horizontalReach = MUL_FIXED12_ROUNDED(distance, FX_SinCosTable_[pitchIndex * 2 + 1]);
    mCollider.mParams.mOffsetX = MUL_FIXED12_ROUNDED(horizontalReach, FX_SinCosTable_[yawIndex * 2]);
    mCollider.mParams.mOffsetY = MUL_FIXED12_ROUNDED(distance, FX_SinCosTable_[pitchIndex * 2]);
}

BOOL Wanwan::IsOutOfBounds(Vector *point, BoundsRect *bounds) {
    if (IsBoundsOutsideEverySlotView(point, bounds, mContainingRectId) ||
        IsBoundsOutsideRectById(point, bounds, mContainingRectId)) {
        return TRUE;
    }
    return FALSE;
}

BOOL Wanwan::TryRequestEndIfAllOutOfBounds() {
    if ((gCourseSetupFlags & 2) != 0) {
        return FALSE;
    }
    if (GetTileContactMaskedFlags(&mMainTileContact) != 0) {
        return FALSE;
    }
    BoundsRect bounds;
    bounds.mOffsetX = 0;
    bounds.mOffsetY = 0;
    bounds.mHalfWidth = 0x20000;
    bounds.mHalfHeight = 0x20000;
    if (IsOutOfBounds(&mPos, &bounds) == 0) {
        return FALSE;
    }
    bounds.mHalfWidth = 0x8000;
    bounds.mHalfHeight = 0x8000;
    s32 i = 0;
    ChainLink *link = mChain.mLinks;
    for (; i < 7; i++) {
        Vector linkCopy;
        Vector *linkPos = &link->mPos;
        linkCopy.x = linkPos->x;
        linkCopy.y = linkPos->y;
        linkCopy.z = linkPos->z;
        if (IsOutOfBounds(&linkCopy, &bounds) == 0) {
            return FALSE;
        }
        link++;
    }
    RequestEnd();
    return TRUE;
}

BOOL Wanwan::AdvancePatrol(s32 argument) {
    s8 currentStep = mCurrentFuncStep;
    if (currentStep == 0) {
        mCurrentFuncStep = currentStep + 1;
        mChain.mHandlerFunc = GetHangFunc();
        mWanwanNsbmdAndNsbca.StartAnimation(0, 0, 0x800, 0);
        mTargetPitch = 0;
        mVelocity.x = gWanwanMaxVelocityXByFacing[mFacing];
        mVelocity.y = 0xa00;
        mVelocity.z = 0;
        mTargetVelocity.x = gWanwanMaxVelocityXByFacing[mFacing];
        mTargetVelocity.y = -0x8000;
        mTargetVelocity.z = 0;
        mVerticalAcceleration = -0x80;
    } else if (currentStep != -1) {
        s32 velocityHorizontal = mVelocity.x;
        s32 facing = mFacing;
        velocityHorizontal = velocityHorizontal + gWanwanAccelerationXByFacing[facing];
        s32 maxVelocityHorizontal = gWanwanMaxVelocityXByFacing[facing];
        if (facing != 0) {
            if (velocityHorizontal < maxVelocityHorizontal) {
                velocityHorizontal = maxVelocityHorizontal;
            }
        } else {
            if (velocityHorizontal > maxVelocityHorizontal) {
                velocityHorizontal = maxVelocityHorizontal;
            }
        }
        mVelocity.x = velocityHorizontal;
        AdvanceVelocityY();
        AdvancePosByVelocity();
        s32 distanceFromAnchor = mPos.x - mAnchorPos.x;
        if (mFacing != FACING_RIGHT) {
            if (distanceFromAnchor < -0x3c000) {
                mFacing = FACING_RIGHT;
                mPos.x = mPrevPos.x;
                if (mVelocity.x < 0) {
                    mVelocity.x = -mVelocity.x;
                }
                mTargetVelocity.x = gWanwanMaxVelocityXByFacing[mFacing];
                mTargetVelocity.y = -0x8000;
                mTargetVelocity.z = 0;
            }
        } else if (distanceFromAnchor > 0x3c000) {
            mFacing = FACING_LEFT;
            mPos.x = mPrevPos.x;
            if (mVelocity.x > 0) {
                mVelocity.x = -mVelocity.x;
            }
            mTargetVelocity.x = gWanwanMaxVelocityXByFacing[mFacing];
            mTargetVelocity.y = -0x8000;
            mTargetVelocity.z = 0;
        }
        s32 groundHeight = mGroundY;
        if (mPos.y < groundHeight) {
            mPos.y = groundHeight;
            StartSoundId(SE_EMY_WANWAN_GACHI, &mPos);
            if (mFacing != FACING_RIGHT) {
                if (mPos.x <= mHomePos.x) {
                    s32 angleWhenMovingLeft = ComputeAngleToNearestSlotObject();
                    if (mHasChosenDirection != 0 || angleWhenMovingLeft > 0x4000) {
                        if (angleWhenMovingLeft < 0x5800) {
                            angleWhenMovingLeft = 0x5800;
                        }
                        mAngleToSlotObject = angleWhenMovingLeft;
                        SetCurrentFunc(HandlerForGroup1(HANDLER_FACE_TARGET_FROM_PATROL_LEFT), 0);
                    } else {
                        mFacing = FACING_RIGHT;
                        if (mVelocity.x < 0) {
                            mVelocity.x = -mVelocity.x;
                        }
                        mTargetVelocity.x = gWanwanMaxVelocityXByFacing[mFacing];
                        mTargetVelocity.y = -0x8000;
                        mTargetVelocity.z = 0;
                    }
                    mHasChosenDirection = 1;
                } else {
                    mVelocity.y = 0xa00;
                }
            } else {
                if (mPos.x >= mHomePos.x) {
                    s32 angleWhenMovingRight = ComputeAngleToNearestSlotObject();
                    if (mHasChosenDirection != 0 || angleWhenMovingRight < 0x4000) {
                        if (angleWhenMovingRight > 0x2800) {
                            angleWhenMovingRight = 0x2800;
                        }
                        mAngleToSlotObject = angleWhenMovingRight;
                        SetCurrentFunc(HandlerForGroup2(HANDLER_FACE_TARGET_FROM_PATROL_RIGHT), 0);
                    } else {
                        mFacing = FACING_LEFT;
                        if (mVelocity.x > 0) {
                            mVelocity.x = -mVelocity.x;
                        }
                        mTargetVelocity.x = gWanwanMaxVelocityXByFacing[mFacing];
                        mTargetVelocity.y = -0x8000;
                        mTargetVelocity.z = 0;
                    }
                    mHasChosenDirection = 1;
                } else {
                    mVelocity.y = 0xa00;
                }
            }
        }
        AdvanceRotationToFacing();
    }
    return TRUE;
}

BOOL Wanwan::AdvanceFaceTarget(s32 argument) {
    s8 currentStep = mCurrentFuncStep;
    if (currentStep == 0) {
        mCurrentFuncStep = currentStep + 1;
        mWanwanNsbmdAndNsbca.StartAnimation(0, 0, 0x1000, 0);
        mLandingsRemaining = 2;
        s32 angleToSlotObject = mAngleToSlotObject;
        if (angleToSlotObject < 0x4000) {
            mFacing = FACING_RIGHT;
            mTargetPitch = -angleToSlotObject;
        } else {
            mFacing = FACING_LEFT;
            mTargetPitch = angleToSlotObject + 0x8000;
        }
        mVelocity.x = 0;
        mVelocity.y = 0xa00;
        mVelocity.z = 0;
        mTargetVelocity.x = 0;
        mTargetVelocity.y = -0x8000;
        mTargetVelocity.z = 0;
        mVerticalAcceleration = -0x80;
    } else if (currentStep != -1) {
        BOOL isYawAtEnd = AdvanceRotationToFacing();
        AdvanceVelocityY();
        AdvancePosByVelocity();
        s32 groundHeight = mGroundY;
        if (mPos.y < groundHeight) {
            mPos.y = groundHeight;
            StartSoundId(SE_EMY_WANWAN_GACHI, &mPos);
            if (isYawAtEnd != 0) {
                mLandingsRemaining = mLandingsRemaining - 1;
                if (mLandingsRemaining != 0) {
                    mVelocity.y = 0xa00;
                } else {
                    SetCurrentFunc(HandlerForGroup3(HANDLER_LUNGE_FROM_FACE_TARGET), 0);
                }
            } else {
                mVelocity.y = 0xa00;
            }
        }
    }
    return TRUE;
}

BOOL Wanwan::AdvanceLunge(s32 argument) {
    s8 currentStep = mCurrentFuncStep;
    s32 distanceSquared;
    if (currentStep == 0) {
        mCurrentFuncStep = currentStep + 1;
        mChain.mHandlerFunc = GetStretchToAnchorFunc();
        mWanwanNsbmdAndNsbca.StartAnimation(1, 0, 0x800, 0);
        s32 angleIndex = mAngleToSlotObject >> 4;
        s32 lungeStepHorizontal = FX_SinCosTable_[angleIndex * 2 + 1] << 3;
        s32 lungeStepVertical = FX_SinCosTable_[angleIndex * 2] << 3;
        mVelocity.x = lungeStepHorizontal;
        mVelocity.y = lungeStepVertical;
        mVelocity.z = 0;
        mTargetVelocity.x = lungeStepHorizontal;
        mTargetVelocity.y = lungeStepVertical;
        mTargetVelocity.z = 0;
        mLungeFrames = 0;
        mHasReachedChainEnd = 0;
    } else if (currentStep != -1) {
        AdvanceVelocityY();
        AdvancePosByVelocity();
        if (mHasReachedChainEnd == 0) {
            s32 horizontalGap = mPos.x - mAnchorPos.x;
            s32 verticalGap = mPos.y - mAnchorPos.y;
            distanceSquared = ((s64) horizontalGap * horizontalGap + 0x800 >> 12);
            distanceSquared += (s32) ((s64) verticalGap * (s64) verticalGap + 0x800 >> 12);
            if (distanceSquared > 0xe10000) {
                StartSoundId(SE_EMY_WANWAN_KUSARI, &mPos);
                StartSoundId(SE_EMY_WANWAN_GACHI, &mPos);
                mHasReachedChainEnd = 1;
                mVelocity.x = 0;
                mVelocity.y = 0;
                mVelocity.z = 0;
                mTargetVelocity.x = 0;
                mTargetVelocity.y = 0;
                mTargetVelocity.z = 0;
                mVerticalAcceleration = 0;
                Vector *prevPosPtr = &mPrevPos;
                mPos.x = prevPosPtr->x;
                mPos.y = prevPosPtr->y;
                mPos.z = prevPosPtr->z;
                mChain.StartWave();
            }
        }
        AdvanceRotationToFacing();
        if (mWanwanNsbmdAndNsbca.mFrameIndexCounter.DoesStepPassFrame(3) != 0 ||
            mWanwanNsbmdAndNsbca.mFrameIndexCounter.DoesStepPassFrame(9) != 0) {
            StartSoundId(SE_EMY_WANWAN_BARK, &mPos);
        }
        mLungeFrames = mLungeFrames + 1;
        if (mLungeFrames >= 0x80) {
            mLandingsRemaining = 4;
            SetCurrentFunc(HandlerForGroup2(HANDLER_POST_LUNGE_FROM_LUNGE), 0);
        }
    }
    return TRUE;
}

BOOL Wanwan::AdvancePatrolAfterLunge(s32 argument) {
    s8 currentStep = mCurrentFuncStep;
    if (currentStep == 0) {
        mCurrentFuncStep = currentStep + 1;
        mChain.mHandlerFunc = GetHangFunc();
        mWanwanNsbmdAndNsbca.StartAnimation(0, 0, 0x800, 0);
        mTargetPitch = 0;
        mHasLandedOnce = 0;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mTargetVelocity.x = gWanwanMaxVelocityXByFacing[mFacing];
        mTargetVelocity.y = -0x8000;
        mTargetVelocity.z = 0;
        mVerticalAcceleration = -0x300;
    } else if (currentStep != -1) {
        s32 velocityHorizontal = mVelocity.x;
        s32 facing = mFacing;
        velocityHorizontal = velocityHorizontal + gWanwanAccelerationXByFacing[facing];
        s32 maxVelocityHorizontal = gWanwanMaxVelocityXByFacing[facing];
        if (facing != 0) {
            if (velocityHorizontal < maxVelocityHorizontal) {
                velocityHorizontal = maxVelocityHorizontal;
            }
        } else {
            if (velocityHorizontal > maxVelocityHorizontal) {
                velocityHorizontal = maxVelocityHorizontal;
            }
        }
        mVelocity.x = velocityHorizontal;
        AdvanceVelocityY();
        AdvancePosByVelocity();
        s32 distanceFromAnchor = mPos.x - mAnchorPos.x;
        if (mFacing != FACING_RIGHT) {
            if (distanceFromAnchor < -0x3c000) {
                mFacing = FACING_RIGHT;
                mPos.x = mPrevPos.x;
                if (mVelocity.x < 0) {
                    mVelocity.x = -mVelocity.x;
                }
                mTargetVelocity.x = gWanwanMaxVelocityXByFacing[mFacing];
                mTargetVelocity.y = -0x8000;
                mTargetVelocity.z = 0;
            }
        } else if (distanceFromAnchor > 0x3c000) {
            mFacing = FACING_LEFT;
            mPos.x = mPrevPos.x;
            if (mVelocity.x > 0) {
                mVelocity.x = -mVelocity.x;
            }
            mTargetVelocity.x = gWanwanMaxVelocityXByFacing[mFacing];
            mTargetVelocity.y = -0x8000;
            mTargetVelocity.z = 0;
        }
        s32 groundHeight = mGroundY;
        if (mPos.y < groundHeight) {
            mPos.y = groundHeight;
            StartSoundId(SE_EMY_WANWAN_GACHI, &mPos);
            if (mHasLandedOnce != 0) {
                if (mFacing != FACING_RIGHT) {
                    if (mPos.x <= mHomePos.x - 0x8000) {
                        s32 angleWhenMovingLeft = ComputeAngleToNearestSlotObject();
                        if (angleWhenMovingLeft <= 0x4000) {
                            mFacing = FACING_RIGHT;
                            mHasChosenDirection = 1;
                            SetCurrentFunc(HandlerForGroup2(HANDLER_PATROL_FROM_POST_LUNGE_LEFT), 0);
                        } else {
                            if (angleWhenMovingLeft < 0x5800) {
                                angleWhenMovingLeft = 0x5800;
                            }
                            mAngleToSlotObject = angleWhenMovingLeft;
                            SetCurrentFunc(HandlerForGroup1(HANDLER_FACE_TARGET_FROM_POST_LUNGE_LEFT), 0);
                        }
                    } else {
                        mVelocity.y = 0x2000;
                    }
                } else {
                    if (mPos.x >= mHomePos.x + 0x8000) {
                        s32 angleWhenMovingRight = ComputeAngleToNearestSlotObject();
                        if (angleWhenMovingRight >= 0x4000) {
                            mFacing = FACING_LEFT;
                            mHasChosenDirection = 1;
                            SetCurrentFunc(HandlerForGroup1(HANDLER_PATROL_FROM_POST_LUNGE_RIGHT), 0);
                        } else {
                            if (angleWhenMovingRight > 0x2800) {
                                angleWhenMovingRight = 0x2800;
                            }
                            mAngleToSlotObject = angleWhenMovingRight;
                            SetCurrentFunc(HandlerForGroup1(HANDLER_FACE_TARGET_FROM_POST_LUNGE_RIGHT), 0);
                        }
                    } else {
                        mVelocity.y = 0x2000;
                    }
                }
            } else {
                mHasLandedOnce = 1;
                if (mPos.x < mHomePos.x) {
                    mFacing = FACING_RIGHT;
                    if (mVelocity.x < 0) {
                        mVelocity.x = -mVelocity.x;
                    }
                } else {
                    mFacing = FACING_LEFT;
                    if (mVelocity.x > 0) {
                        mVelocity.x = -mVelocity.x;
                    }
                }
                mVelocity.y = 0x2000;
                mTargetVelocity.x = gWanwanMaxVelocityXByFacing[mFacing];
                mTargetVelocity.y = -0x8000;
                mTargetVelocity.z = 0;
            }
        }
        AdvanceRotationToFacing();
    }
    return TRUE;
}

BOOL Wanwan::AdvanceMoveAwayFromAnchor(s32 argument) {
    s8 currentStep = mCurrentFuncStep;
    if (currentStep == 0) {
        mCurrentFuncStep = currentStep + 1;
        MarkHomePoint();
        mChain.StartFollowTrail(&mPos);
        mWanwanNsbmdAndNsbca.StartAnimation(0, 0, 0x800, 0);
        mTargetPitch = 0;
        mVerticalAcceleration = -0x300;
    } else if (currentStep != -1) {
        AdvanceVelocityY();
        AdvancePosByVelocity();
        if (mVelocity.y < 0 && mPos.y < mGroundY) {
            mPos.y = mGroundY;
            mVelocity.y = 0x4000;
            mGroundY = mGroundY + 0x20000;
            StartSoundId(SE_EMY_WANWAN_KUSARI, &mPos);
            StartSoundId(SE_EMY_WANWAN_GACHI, &mPos);
        }
        AdvanceRotationToFacing();
    }
    return TRUE;
}

BOOL Wanwan::AdvanceFlyApart(s32 argument) {
    s8 currentStep = mCurrentFuncStep;
    if (currentStep == 0) {
        mCurrentFuncStep = currentStep + 1;
        MarkHomePoint();
        mPos.z = mHomePos.z;
        mChain.StartFlyingApart();
        mAlwaysInView = 1;
        mCollider.RemoveFromColliderList();
        s32 horizontalVelocity = (((mFacing ^ 1) * 2) - 1) << 12;
        mVelocity.x = horizontalVelocity;
        mVelocity.y = 0x4000;
        mVelocity.z = 0;
        mTargetVelocity.x = horizontalVelocity;
        mTargetVelocity.y = -0x8000;
        mTargetVelocity.z = 0;
        mVerticalAcceleration = -0x300;
    } else if (currentStep != -1) {
        AdvanceVelocityY();
        AdvancePosByVelocity();
        AdvanceRotationToFacing();
    }
    return TRUE;
}

s32 Wanwan::TryInitOnCreate() {
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    if ((GetPointValue(mHomePos.x, mHomePos.y) & 0x10) != 0) {
        return FALSE;
    }
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    mPendingReactions = 1;
    mEndBoundsSize.mX = 0x100;
    mEndBoundsSize.mY = 0x100;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0;
    mViewBoundsSize.mX = 0x100;
    mViewBoundsSize.mY = 0x100;
    mFlags = 0x220;
    mUnk_2c8 = 0;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = 0;
    mTargetPitch = 0;
    s32 uniformScale = gWanwanScale;
    mScale.x = uniformScale;
    mScale.y = uniformScale;
    mScale.z = uniformScale;
    mGroundY = mHomePos.y + gWanwanGroundOffsetY;
    mAnchorPos.x = mHomePos.x;
    mAnchorPos.y = mHomePos.y;
    mAnchorPos.z = mHomePos.z;
    mAnchorPos.y = mAnchorPos.y + gWanwanAnchorOffsetY;
    mColliderDistance = gWanwanColliderDistance;
    mPos.y = mPos.y + gWanwanStartOffsetY;
    mCollider.SetupCollider(this, &gWanwanColliderParams, 0);
    mCollider.mShapeKind = COLLIDER_SHAPE_KIND_CENTER_DISTANCE;
    mCollider.AddToColliderList();
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mChain.Init(&mAnchorPos);
    mContactTimer = 0;
    mCurrentFunc = 0;
    mLandingsRemaining = 0;
    mHasLandedOnce = 0;
    mHasChosenDirection = 0;
    SetCurrentFunc(HandlerForGroup2(HANDLER_PATROL_FROM_INIT), 0);
    return TRUE;
}

BOOL Wanwan::AdvanceNormalState() {
    if (mCurrentFunc == &Wanwan::AdvanceMoveAwayFromAnchor) {
        if (RequestEndIfOutOfBounds(0) != 0) {
            return TRUE;
        }
    } else if (mCurrentFunc == &Wanwan::AdvanceFlyApart) {
        if (TryRequestEndIfAllOutOfBounds() != 0) {
            return TRUE;
        }
    }
    AdvanceCurrentFunc(0);
    mChain.Update(&mPos);
    RefreshColliderOffset();
    mWanwanNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    if (mContactTimer != 0) {
        mContactTimer = mContactTimer - 1;
    }
    return TRUE;
}

inline WanwanFn Wanwan::HandlerForGroup2(s32 use) {
    return use == HANDLER_POST_LUNGE_FROM_LUNGE ? &Wanwan::AdvancePatrolAfterLunge
           : use == HANDLER_FACE_TARGET_FROM_PATROL_RIGHT ? &Wanwan::AdvanceFaceTarget
           : use == HANDLER_PATROL_FROM_POST_LUNGE_LEFT ? &Wanwan::AdvancePatrol
           : use == HANDLER_PATROL_FROM_INIT ? &Wanwan::AdvancePatrol
           : &Wanwan::AdvanceMoveAwayFromAnchor;
}

s32 Wanwan::DrawObject() {
    RefreshDrawScale();
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    ConcatRotationMatrixY(&gScratchMatrix, mRotation.mAngleY);
    ConcatRotationMatrixX(&gScratchMatrix, mRotation.mAngleX);
    mWanwanNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    mWanwanNsbmdAndNsbca.DrawWithScale(&mDrawScale);
    mChain.DrawLinks();
    return TRUE;
}

void Wanwan::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    if (mContactTimer != 0) {
        return;
    }
    SlotPlayer *slotPlayer = reactiveObject;
    if (slotPlayer->IsAnyInvulnerableTimerRunning() != 0) {
        return;
    }
    if (GetBlueShellSlideKind(reactiveObject) == 1) {
        PlaneVector knockBackVector(gWanwanKnockBackXBySide[GetNearestHorizontalSignBitForPos(&mPos, this)], 0x4000);
        slotPlayer->KnockBackOrNudgeLight(&knockBackVector);
        mContactTimer = 0x40;
    } else {
        slotPlayer->TryTakeDamage(this, 0, 0x4000, 0);
    }
}

void Wanwan::ReactToEnemyContact() {
    ReactiveObject::ReactToEnemyContact();
    mBehaviorState = 0;
    SetCurrentFunc(HandlerForGroup3(HANDLER_FLY_APART_FROM_ENEMY_CONTACT), 0);
}

void Wanwan::ReactToPlayerAttack() {
    ReactiveObject::ReactToPlayerAttack();
    mBehaviorState = 0;
    SetCurrentFunc(HandlerForGroup3(HANDLER_FLY_APART_FROM_PLAYER_ATTACK), 0);
}

void Wanwan::ReactToBlueShellSlide() {
    ReactiveObject::ReactToBlueShellSlide();
    mBehaviorState = 0;
    SetCurrentFunc(FlyApartFromBlueShellSlide(), 0);
}

void Wanwan::ReactToGiantContact() {
    ReactiveObject::ReactToGiantContact();
    mBehaviorState = 0;
    SetCurrentFunc(HandlerForGroup1(HANDLER_FLY_APART_FROM_GIANT_CONTACT), 0);
}

ChainLink::~ChainLink() {}

ProcessKindRecord gWanwanRecord = {{CreateWanwan, 0x2d, 0x3b}, LoadWanwanFiles};
const s16 gWanwanKnockBackXBySide[2] = {0x4000, -0x4000};
const s32 gWanwanGroundOffsetY = 0x8000;
const s32 gWanwanStartOffsetY = 0x8000;
const s16 gWanwanEndYawByFacing[2] = {0x4000, -0x4000};
const s16 gWanwanYawPerCallByFacing[2] = {0x200, -0x200};
const s32 gWanwanScale = 0x1000;
const s32 gWanwanAnchorOffsetY = 0x2000;
const s32 gWanwanColliderDistance = 0x10000;
const s32 gWanwanAwayVelocityXByFacing[2] = {0x4000, -0x4000};
const s32 gWanwanAccelerationXByFacing[2] = {0x20, -0x20};
const s32 gWanwanMaxVelocityXByFacing[2] = {0x999, -0x999};
const ColliderParams gWanwanColliderParams = {0, 0, 0xc000, 0xc000, 5, 0, 0x91, 0x400, 0, ResolveEnemyOrPlayerContact};

inline WanwanFn Wanwan::FlyApartFromBlueShellSlide() {
    return &Wanwan::AdvanceFlyApart;
}

static inline void RequestEndUnlessAwayOrFlyApart(Wanwan *wanwanObject) {
    if (wanwanObject->mCurrentFunc == &Wanwan::AdvanceMoveAwayFromAnchor) {
        return;
    }
    RequestEndUnlessFlyApart(wanwanObject);
}

inline WanwanFn Wanwan::HandlerForGroup3(s32 use) {
    return use == HANDLER_LUNGE_FROM_FACE_TARGET ? &Wanwan::AdvanceLunge
           : use == HANDLER_FLY_APART_FROM_ENEMY_CONTACT ? &Wanwan::AdvanceFlyApart
           : &Wanwan::AdvanceFlyApart;
}
inline WanwanChainFn Wanwan::GetStretchToAnchorFunc() {
    return &WanwanChain::AdvanceStretchToAnchor;
}
