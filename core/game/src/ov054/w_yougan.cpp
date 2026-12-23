#include "ov054/w_yougan.h"
#include "main/sound_requests.h"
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
#include "ov054/checkpoint_flag.h"
#include "ov054/ef_water.h"
#include "ov054/common.h"
#include "ov000/reactive_object.h"
#include "ov054/file_table_slot_image_oam_entries.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/slot_and_material_texture_state.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/main_oam_entries.h"
#include "main/kind_overlays.h"
#include "main/emitter_managers.h"
#include "ov010/model_projectile.h"
#include "ov010/transient.h"
#include "heap_block_free_and_resize.h"
#include "model_material_set.h"
#include "main/sound_ids.h"
#include "func_step.h"

const TileBoundsRecord gWYouganKindMaskSetTopBounds = {0x86002001, -49152, 0xb000, {-32768}};
ProcessKindRecord gWYouganRecord = {{CreateWYougan, 0x79, 0x8c}, LoadWYouganNsbmdAndObjVramFiles};
const u8 gSlotKinds[100] __attribute__((aligned(4))) = {
    0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0,
    0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0,
    0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 1, 0, 0, 1, 1, 0};
const s32 gSlotVelocityY[3] = {-3328, -4864, -6400};
const s16 gSlotVelocityX[10] = {-2176, -896, -512, -128, 0x100, 0x280, 0x400, 0x800, 0x200, 0x80};
const u8 gSlotVelocityIndices[3][10] = {
    {8, 3, 6, 0, 4, 7, 2, 5, 9, 1}, {1, 5, 8, 6, 2, 0, 3, 9, 4, 7}, {4, 7, 1, 3, 2, 9, 5, 6, 0, 8}};
const u16 gSlotOffsetX[60] = {0x80, 0xa0, 0x40, 0x70, 0xc0, 0x60, 0xb0, 0x30, 0x90, 0x50, 0xf0, 0x60,
                                         0x90, 0x50, 0xc0, 0x20, 0x80, 0xa0, 0x60, 0x70, 0x40, 0xe0, 0x50, 0xf0,
                                         0x70, 0xa0, 0x60, 0xb0, 0xd0, 0xc0, 0x30, 0xb0, 0x80, 0x10, 0xe0, 0x40,
                                         0x60, 0x90, 0x50, 0x20, 0x80, 0x40, 0xe0, 0xc0, 0x90, 0x30, 0x70, 0x60,
                                         0x20, 0x40, 0xb0, 0xa0, 0x60, 0xf0, 0x30, 0xd0, 0xe0, 0x60, 0x30, 0x10};
const TileBoundsRecord gWYouganKindMaskClearTopBounds = {0x86002000, 0, -32768};

template <class T> static inline BOOL IsFuncEqual(T *firstFunc, T secondFunc) {
    return *firstFunc == secondFunc;
}

static inline BOOL IsPlayerGiant(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
}

static inline BOOL IsInvincibleTimerRunning(SlotPlayer *slotPlayer) {
    return gInvincibleTimers[slotPlayer->mOwnerSlot] != 0;
}

Process *CreateWYougan(void) {
    return new WYougan;
}

BOOL WYougan::SetCurrentFunc(WYouganFn newFunc) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)();
        }
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)();
    }
    return TRUE;
}

void WYougan::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFunc == 0) {
        SetCurrentFunc(&WYougan::AdvanceLaunchFromOwner);
    }
    (this->*mCurrentFunc)();
}

s32 WYougan::GetFreeSlotIndex() {
    s32 i;
    for (i = 0; i < 10; i++) {
        if ((u16) (mPresentMask & (u16) (1 << i)) == 0 && (u16) (mBlockedMask & (u16) (1 << i)) == 0) {
            return i;
        }
    }
    return -1;
}

void WYougan::SetupSlotAtOwner(s32 slotIndex) {
    if (((AdvanceRandomAndSetCaller() & 0x7fff) * 3) >> 15 != 0) {
        mSlotScales[slotIndex].mX = 0x200;
        mSlotScales[slotIndex].mY = 0x200;
    } else {
        mSlotScales[slotIndex].mX = 0x400;
        mSlotScales[slotIndex].mY = 0x400;
    }
    mSlotPositions[slotIndex].mX = mPos.x;
    mSlotPositions[slotIndex].mY = mPos.y;
    mSlotVelocities[slotIndex].mX = gSlotVelocityX[gSlotVelocityIndices[mUnk_d57][slotIndex]];
    mSlotVelocities[slotIndex].mY = ((((AdvanceRandomAndSetCaller() & 0x7fff) << 2) >> 15) << 9) + 0x2000;
    mSlotAngles[slotIndex].mAngleX = (((AdvanceRandomAndSetCaller() & 0x7fff) << 4) >> 15) << 12;
    mSlotDrawFlags[slotIndex] = 0x30;
    mSlotTimers[slotIndex] = 8;
    mPresentMask |= (u16) (1 << slotIndex);
    mHiddenMask &= (u16) ~(1 << slotIndex);
}

BOOL WYougan::IsOutsideView() {
    return mPresentMask == mHiddenMask;
}

BOOL WYougan::AdvanceLaunchFromOwner() {
    s32 i;
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mTimer = 0;
        mUnk_d57 = ((AdvanceRandomAndSetCaller() & 0x7fff) * 3) >> 15;
        mPresentMask = 0;
        mHiddenMask = 0xffff;
        mKindMask = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mPresentMask != 0 && mHiddenMask == 0xffff) {
            mPresentMask = 0;
            SetCurrentFunc(&WYougan::AdvanceStartTimerThenStartDrop);
            return TRUE;
        }
        if (mTimer != 0) {
            mTimer--;
        } else {
            mTimer = (((AdvanceRandomAndSetCaller() & 0x7fff) << 2) >> 15) + 2;
            s32 freeSlotIndex = GetFreeSlotIndex();
            if (freeSlotIndex != -1 && freeSlotIndex < 10) {
                SetupSlotAtOwner(freeSlotIndex);
            }
        }
        for (i = 0; i < 10; i++) {
            if ((u16) (mPresentMask & (u16) (1 << i)) != 0) {
                if (mSlotTimers[i] != 0) {
                    mSlotTimers[i]--;
                    if (mSlotTimers[i] == 0) {
                        mSlotDrawFlags[i] = 0x20;
                    }
                }
                mSlotPositions[i].mX += mSlotVelocities[i].mX;
                mSlotPositions[i].mY += mSlotVelocities[i].mY;
                mSlotAngles[i].mAngleX += (s16) (mSlotVelocities[i].mX >> 2);
                mSlotScales[i].mX += 16;
                if (mSlotScales[i].mX > 0x800) {
                    mSlotScales[i].mX = 0x800;
                }
                mSlotScales[i].mY = mSlotScales[i].mX;
                mHiddenMask &= (u16) ~(1 << i);
                if (mSlotPositions[i].mY - 0x20000 > -gViewTop[mViewSlot]) {
                    mHiddenMask |= (u16) (1 << i);
                }
            }
        }
    }
    return TRUE;
}

BOOL WYougan::AdvanceStartTimerThenStartDrop() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        if (gBombMenboAndWYouganActiveCount != 0) {
            RequestEndAndAdjustEntry(1);
            return TRUE;
        }
        gBombMenboAndWYouganActiveCount++;
        mFirstTimer = 0x20;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep == FUNC_STEP_EXIT) {
        gBombMenboAndWYouganActiveCount--;
    } else if (mFirstTimer == 0) {
        SetCurrentFunc(&WYougan::AdvanceDropFromViewTop);
        return TRUE;
    }
    return TRUE;
}

const ColliderParams gWYouganColliderParams = {0, 0,    0x6000, 0x6000, 9,
                                               0, 0x93, 0,      0x8000, (ColliderContactFn) ResolveWYouganContact};

void WYougan::SetupSlotAtOffset(s32 slotIndex) {
    SlotPlayer *viewSlotPlayer = GetObjectBySlot(mViewSlot);
    s32 positionBaseY;
    s32 viewLeft;
    if (gSlotKinds[mKindIndex * 10 + slotIndex] != 0) {
        mKindMask |= (u16) (1 << slotIndex);
        mSlotScales[slotIndex].mX = 0x1000;
        mSlotScales[slotIndex].mY = 0x1000;
        positionBaseY = 0x10000;
    } else {
        mSlotScales[slotIndex].mX = 0x800;
        mSlotScales[slotIndex].mY = 0x800;
        positionBaseY = 0x8000;
    }
    u16 slotOffsetX = gSlotOffsetX[mOffsetIndex * 10 + slotIndex];
    viewLeft = gViewLeft[mViewSlot];
    mSlotPositions[slotIndex].mX = viewLeft + (viewSlotPlayer->mVelocity.x << 5) + (slotOffsetX << 12);
    mSlotPositions[slotIndex].mY = positionBaseY - gViewTop[mViewSlot];
    ReactiveObject *goalFlagObject = (ReactiveObject *) FindNextObjectOfKind(PROCESS_KIND_GOAL_FLAG, NULL);
    if (goalFlagObject != NULL && mContainingRectId == goalFlagObject->mContainingRectId &&
        mSlotPositions[slotIndex].mX > goalFlagObject->mPos.x - 0x20000) {
        mBlockedMask |= (u16) (1 << slotIndex);
        return;
    }
    mSlotVelocities[slotIndex].mX = 0;
    u32 velocityIndex = (AdvanceRandomAndSetCaller() & 0x7fff) * 3 >> 15;
    if ((u16) (mKindMask & (u16) (1 << slotIndex)) != 0 && velocityIndex == 2) {
        if (mFastDropsRemaining != 0) {
            mFastDropsRemaining--;
        } else {
            velocityIndex = (AdvanceRandomAndSetCaller() & 0x7fff) << 2 >> 15;
            if (velocityIndex != 0) {
                velocityIndex = 1;
            }
        }
    }
    mSlotVelocities[slotIndex].mY = gSlotVelocityY[velocityIndex];
    mSlotAngles[slotIndex].mAngleX = (AdvanceRandomAndSetCaller() & 0x7fff) << 4 >> 15 << 12;
    mSlotAngles[slotIndex].mAngleY = (AdvanceRandomAndSetCaller() & 0x7fff) << 4 >> 15 << 12;
    mSlotAngles[slotIndex].mAngleZ = (AdvanceRandomAndSetCaller() & 0x7fff) << 4 >> 15 << 12;
    mSlotDrawFlags[slotIndex] = 0;
    mContactMask &= (u16) (~(1 << slotIndex));
    mPresentMask |= (u16) (1 << slotIndex);
    mHiddenMask &= (u16) (~(1 << slotIndex));
    mSlotColliders[slotIndex].SetupCollider(this, &gWYouganColliderParams, 0);
    mSlotColliders[slotIndex].AddToColliderList();
    s32 colliderOffsetX = mSlotPositions[slotIndex].mX - mPos.x;
    s32 colliderOffsetY = mSlotPositions[slotIndex].mY - mPos.y;
    mSlotColliders[slotIndex].mParams.mOffsetX = colliderOffsetX;
    mSlotColliders[slotIndex].mParams.mOffsetY = colliderOffsetY;
    if ((u16) (mKindMask & (u16) (1 << slotIndex)) != 0) {
        mSlotColliders[slotIndex].mParams.mHalfWidth = 0x8000;
        mSlotColliders[slotIndex].mParams.mHalfHeight = 0x8000;
    } else {
        mSlotColliders[slotIndex].mParams.mHalfWidth = 0x4000;
        mSlotColliders[slotIndex].mParams.mHalfHeight = 0x4000;
    }
}

BOOL WYougan::AdvanceDropFromViewTop() {
    Vector slotWorldPos;
    s32 i;
    u16 slotBit;
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mTimer = 0;
        mBlockedMask = 0;
        mKindMask = 0;
        mUnk_d57 = (((AdvanceRandomAndSetCaller() & 0x7fff) << 2) >> 15) + 7;
        mOffsetIndex = ((AdvanceRandomAndSetCaller() & 0x7fff) * 6) >> 15;
        mKindIndex = ((AdvanceRandomAndSetCaller() & 0x7fff) * 10) >> 15;
        mFastDropsRemaining = 1;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mPresentMask != 0 && mHiddenMask == 0xffff) {
            RequestEndAndAdjustEntry(1);
            return TRUE;
        }
        if (mUnk_d57 != 0) {
            if (mTimer != 0) {
                mTimer--;
            } else {
                mTimer = (((AdvanceRandomAndSetCaller() & 0x7fff) << 3) >> 15) + 16;
                s32 freeSlotIndex = GetFreeSlotIndex();
                if (freeSlotIndex != -1) {
                    SetupSlotAtOffset(freeSlotIndex);
                    mUnk_d57--;
                }
            }
        }
        for (i = 0; i < 10; i++) {
            slotBit = 1 << i;
            if ((u16) (mPresentMask & slotBit) != 0) {
                if ((u16) (mContactMask & slotBit) != 0) {
                    AddTransientAtSlot(i);
                    mSlotColliders[i].RemoveFromColliderList();
                    mPresentMask &= (u16) ~(1 << i);
                    mHiddenMask |= (u16) (1 << i);
                    if (mHiddenMask == 0xffff) {
                        RequestEndAndAdjustEntry(1);
                        return TRUE;
                    }
                } else {
                    mSlotPositions[i].mX += mSlotVelocities[i].mX;
                    mSlotPositions[i].mY += mSlotVelocities[i].mY;
                    s32 y = mSlotPositions[i].mY;
                    slotWorldPos.x = mSlotPositions[i].mX;
                    slotWorldPos.y = y;
                    slotWorldPos.z = 0x80000;
                    if ((u16) (mKindMask & slotBit) != 0) {
                        KeepEmitter212At(slotWorldPos.x, y, slotWorldPos.z);
                    } else {
                        KeepEmitter213At(slotWorldPos.x, y, slotWorldPos.z);
                    }
                    if ((u16) (mKindMask & slotBit) != 0) {
                        mMainTileContact.SetBoundsFromObject(this, &gWYouganKindMaskSetTopBounds, NULL, NULL, NULL);
                    } else {
                        mMainTileContact.SetBoundsFromObject(this, &gWYouganKindMaskClearTopBounds, NULL, NULL, NULL);
                    }
                    {
                        Vector savedPos = mPos;
                        mPos.x = mSlotPositions[i].mX;
                        mPos.y = mSlotPositions[i].mY;
                        mVelocity.y = -0x800;
                        mMainTileContact.mOwnerSlot = -1;
                        u32 contactResult = mMainTileContact.RefreshTopContactWithLine();
                        if (contactResult != 0) {
                            AddTransientAtSlot(i);
                            if ((u16) (mKindMask & slotBit) != 0) {
                                KeepEmitters111And112At(slotWorldPos.x, slotWorldPos.y, slotWorldPos.z);
                            } else {
                                KeepEmitters113And114At(slotWorldPos.x, slotWorldPos.y, slotWorldPos.z);
                            }
                            if ((contactResult & 0x10000000) == 0) {
                                StartSoundId(SE_OBJ_ROCK, &slotWorldPos);
                            }
                            mSlotColliders[i].RemoveFromColliderList();
                            mPresentMask &= (u16) ~(1 << i);
                            mHiddenMask |= (u16) (1 << i);
                            if (mHiddenMask == 0xffff) {
                                RequestEndAndAdjustEntry(1);
                                return TRUE;
                            }
                        }
                        mVelocity.y = 0;
                        mPos.x = savedPos.x;
                        mPos.y = savedPos.y;
                        mPos.z = savedPos.z;
                    }
                    mSlotAngles[i].mAngleX += 0x80;
                    mSlotAngles[i].mAngleZ += 0x700;
                    s32 colliderOffsetY = mSlotPositions[i].mY - mPos.y;
                    s32 colliderOffsetX = mSlotPositions[i].mX - mPos.x;
                    mSlotColliders[i].mParams.mOffsetX = colliderOffsetX;
                    mSlotColliders[i].mParams.mOffsetY = colliderOffsetY;
                    if ((u16) (mHiddenMask & slotBit) == 0) {
                        if (mSlotPositions[i].mY < -0x20000 - (gViewTop[mViewSlot] + gViewWidth[mViewSlot])) {
                            mHiddenMask |= (u16) (1 << i);
                            mSlotColliders[i].RemoveFromColliderList();
                        }
                    }
                }
            }
        }
    }
    return TRUE;
}

BOOL ResolveWYouganContact(Collider *slotCollider, Collider *otherCollider) {
    WYougan *wYougan = (WYougan *) slotCollider->mOwner;
    SlotPlayer *otherObject = (SlotPlayer *) otherCollider->mOwner;
    s32 y;
    PlaneVector *slotPosition;
    if (otherObject->mGroup == 1) {
        if (IsColliderOffViewTop(wYougan->mPos.y, slotCollider, otherObject->mOwnerSlot) != 0) {
            return TRUE;
        }
        if (IsPlayerGiant(otherObject) || IsInvincibleTimerRunning(otherObject)) {
            s32 contactSlot = wYougan->GetColliderSlotIndex(slotCollider);
            if (contactSlot != -1) {
                PlaneVector *slotPositionPtr = &wYougan->mSlotPositions[contactSlot];
                Vector slotContactPos;
                wYougan->mContactMask |= (u16) (1 << contactSlot);
                slotPosition = &wYougan->mSlotPositions[contactSlot];
                y = slotPosition->mY;
                slotContactPos.x = slotPositionPtr->mX;
                slotContactPos.y = y;
                slotContactPos.z = 0x80000;
                StartSoundId(SE_PLY_STAR_ATTACK, &slotContactPos);
                StartSoundId(SE_OBJ_ROCK, &slotContactPos);
                slotContactPos.x -= wYougan->mPos.x;
                slotContactPos.y -= wYougan->mPos.y;
                wYougan->AddScoreAtOffsetUnlessTwoSlots(1, slotContactPos.x, slotContactPos.y, otherObject->mOwnerSlot);
            }
            slotCollider->mDisabledBits |= COLLIDER_DISABLED_UNTIL_CONTACTS_CLEARED;
            return TRUE;
        }
        otherObject->TryTakeDamage(wYougan, 0, 0x4000, 0);
    } else if (otherObject->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT) {
        if (otherObject->mKindNumber == PROCESS_KIND_CONTENT_BLOCK || otherObject->mKindNumber == PROCESS_KIND_HANABI) {
            s32 contactSlot = wYougan->GetColliderSlotIndex(slotCollider);
            if (contactSlot != -1) {
                wYougan->mContactMask |= (u16) (1 << contactSlot);
                StartSoundId(SE_OBJ_ROCK, &wYougan->mPos);
            }
        }
    }
    return TRUE;
}

BOOL LoadWYouganNsbmdAndObjVramFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_W_YOUGAN_NSBMD, 0);
    LoadFileTableToObjVramOnce(0x14);
    return TRUE;
}

BOOL WYougan::TryCreateModelsOrLocateTexture() {
    return mWYouganNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_W_YOUGAN_NSBMD), 0, 0) != 0;
}

s32 WYougan::TryInitOnCreate() {
    PlaneVector mainScroll;
    PlaneVector bg3Scroll;
    s32 currentSlot = gCurrentSlot;
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return 0;
    }
    CombineOrClearAllMaterialFlags(mWYouganNsbmd.mModelResource, 1, 0x80);
    CombineOrClearAllMaterialFlags(mWYouganNsbmd.mModelResource, 1, 0x400);
    mViewSlot = FindNearestSlotObject(NULL, NULL)->mOwnerSlot;
    mainScroll.mX = gHorizontalScrolls[currentSlot].mMainScroll;
    mainScroll.mY = gVerticalScrolls[currentSlot].mMainScroll;
    bg3Scroll.mX = gHorizontalScrolls[currentSlot].mBg3Scroll;
    bg3Scroll.mY = gVerticalScrolls[currentSlot].mBg3Scroll;
    mPos.x = bg3Scroll.mX + (mPos.x - mainScroll.mX);
    mPos.y = -(bg3Scroll.mY - (mPos.y + mainScroll.mY));
    SetCurrentFunc(&WYougan::AdvanceLaunchFromOwner);
    return 1;
}

BOOL WYougan::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault();
    return TRUE;
}

s32 WYougan::DrawObject() {
    Vector drawPos;
    Rotation rotation;
    PlaneVector scrolledPos;
    PlaneVector mainScroll;
    PlaneVector bg3Scroll;
    s32 currentSlot = gCurrentSlot;
    if (IsFuncEqual(&mCurrentFunc, &WYougan::AdvanceStartTimerThenStartDrop)) {
        return 1;
    }
    if (IsFuncEqual(&mCurrentFunc, &WYougan::AdvanceLaunchFromOwner)) {
        mainScroll.mX = gHorizontalScrolls[currentSlot].mMainScroll;
        mainScroll.mY = gVerticalScrolls[currentSlot].mMainScroll;
        bg3Scroll.mX = gHorizontalScrolls[currentSlot].mBg3Scroll;
        bg3Scroll.mY = gVerticalScrolls[currentSlot].mBg3Scroll;
    }
    s32 i;
    for (i = 0; i < 10; i++) {
        u16 slotBit = 1 << i;
        if ((u16) (mHiddenMask & slotBit) == 0) {
            if (IsFuncEqual(&mCurrentFunc, &WYougan::AdvanceLaunchFromOwner)) {
                scrolledPos.mX = mSlotPositions[i].mX - bg3Scroll.mX + mainScroll.mX;
                s32 k = mSlotPositions[i].mY;
                scrolledPos.mY = -(mainScroll.mY - (k + bg3Scroll.mY));
                AddMainOamEntriesScrolled(&gWYouganSlotEntry, scrolledPos.mX, scrolledPos.mY, mSlotDrawFlags[i], 0, 0,
                                          &mSlotScales[i], mSlotAngles[i].mAngleX, NULL, 0);
            } else {
                drawPos.SetComponents(mSlotPositions[i].mX, mSlotPositions[i].mY, 0x80000);
                rotation.mAngleX = mSlotAngles[i].mAngleX;
                rotation.mAngleY = mSlotAngles[i].mAngleY;
                rotation.mAngleZ = mSlotAngles[i].mAngleZ;
                mScale.SetComponents(mSlotScales[i].mX, mSlotScales[i].mX, mSlotScales[i].mX);
                CallWrapPositionFunc(&drawPos, &rotation, 1);
                WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
                ConcatRotationsYXZ(&gScratchMatrix, rotation.mAngleX, rotation.mAngleY, rotation.mAngleZ);
                mWYouganNsbmd.mDrawMatrix = gScratchMatrix;
                mWYouganNsbmd.DrawWithScale(&mScale);
            }
        }
    }
    return 1;
}

void WYougan::NotifyEndRequested() {}

s32 WYougan::Release() {
    s32 i;
    for (i = 0; i < 10; i++) {
        mSlotColliders[i].RemoveFromColliderList();
    }
    return 1;
}

Process *TryCreateWYouganWithSound(Vector &pos, u8 rectId) {
    BoundsRect bounds;
    bounds.mOffsetX = 0;
    bounds.mOffsetY = 0;
    bounds.mHalfWidth = 0x8000;
    bounds.mHalfHeight = 0x8000;
    if (IsBoundsOutsideEverySlotView(&pos, &bounds, rectId) != 0) {
        return NULL;
    }
    StartSoundId(SE_AMB_ERUPT, &pos);
    return CreateWithStartValues(PROCESS_KIND_W_YOUGAN, 0, &pos, NULL, NULL, NULL);
}

void WYougan::RequestEndOnEvent(SlotPlayer *reactiveObject) {
    s32 i;
    for (i = 0; i < 10; i++) {
        if ((u16) (mPresentMask & (u16) (1 << i)) != 0 && (u16) (mHiddenMask & (u16) (1 << i)) == 0) {
            AddTransientAtSlot(i);
            mSlotColliders[i].RemoveFromColliderList();
            mHiddenMask |= (u16) (1 << i);
            mPresentMask &= (u16) ~(1 << i);
        }
    }
    this->RequestEnd();
}

void WYougan::AddTransientAtSlot(s32 slotIndex) {
    Vector transientPos;
    PlaneVector mainScroll;
    PlaneVector bg3Scroll;
    s32 currentSlot = gCurrentSlot;
    transientPos.z = 0x200000;
    if (IsFuncEqual(&mCurrentFunc, &WYougan::AdvanceLaunchFromOwner)) {
        mainScroll.mX = gHorizontalScrolls[currentSlot].mMainScroll;
        mainScroll.mY = gVerticalScrolls[currentSlot].mMainScroll;
        bg3Scroll.mX = gHorizontalScrolls[currentSlot].mBg3Scroll;
        bg3Scroll.mY = gVerticalScrolls[currentSlot].mBg3Scroll;
    }
    if (IsFuncEqual(&mCurrentFunc, &WYougan::AdvanceLaunchFromOwner)) {
        transientPos.x = mainScroll.mX + (mSlotPositions[slotIndex].mX - bg3Scroll.mX);
        s32 k = mSlotPositions[slotIndex].mY;
        transientPos.y = -(mainScroll.mY - (k + bg3Scroll.mY));
    } else {
        transientPos.x = mSlotPositions[slotIndex].mX;
        transientPos.y = mSlotPositions[slotIndex].mY;
    }
    AddTransientToPool(0x17, &transientPos, 0, 0, -1, (u16) (mKindMask & (u16) (1 << slotIndex)) != 0);
}

s32 WYougan::GetColliderSlotIndex(Collider *collider) {
    s32 i;
    for (i = 0; i < 10; i++) {
        if ((u16) (mPresentMask & (u16) (1 << i)) != 0 && collider == &mSlotColliders[i]) {
            return i;
        }
    }
    return -1;
}

s32 WYougan::ReactToHazard() {}

