#include "ov097/height_bump_surface.h"
#include "geometry_flush_and_node_opcodes.h"
#include "background_pointer_getters.h"
#include "registers.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "main/sub_oam_entries.h"
#include "ov097/common.h"
#include "ov097/height_bump.h"
#include "ov097/three_part_height_band.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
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
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "cpu_copy_clear_16.h"
#include "main/main_oam_entries.h"
#include "ov000/reactive_object.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "heap_block_free_and_resize.h"
#include "timing.h"

inline StraightLine::StraightLine() {}

void LoadWBouNsbtx(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_W_BOU_NSBTX, 0);
}

BOOL WBouDrawer::TryLocateWBouTexture() {
    return mTextureHolder.LocateTexture(FindSlotFileData(FILE_ENEMY_W_BOU_NSBTX)) != 0;
}

void WBouDrawer::RefreshFromLength(s32 length) {
    s32 scaledLength = (length << 9) >> 16;
    mFirstQuadLength = length >> 6;
    u32 bottomLeftTextureCoord = (u16) scaledLength << 16;
    mBottomLeftTextureCoord = bottomLeftTextureCoord;
    mBottomRightTextureCoord = bottomLeftTextureCoord | 0x100;
}

void WBouDrawer::SetupTextureParams() {
    WriteTextureParams(&mTextureHolder, &mTextureParams[0], 0x20000, 0, 0);
    WriteTextureParams(&mTextureHolder, &mTextureParams[1], 0, 1, 1);
}

void WBouDrawer::SetupWithLength(s32 length) {
    RefreshFromLength(length);
    SetupTextureParams();
}

void WBouDrawer::DrawAtAngle(Vector *drawPos, u16 angle) {
    SetTranslateScaleRotZAndAttr(*drawPos, &gDrawScale, angle);
    s16 negativeQuadLength = -mFirstQuadLength;
    SetTexImageParamAndPlttBase(&mTextureParams[0]);
    reg_G3_BEGIN_VTXS = 1;
    reg_G3_TEXCOORD = 0;
    reg_G3_VTX_16 = 0xff00;
    reg_G3_VTX_16 = 0;
    reg_G3_TEXCOORD = mBottomLeftTextureCoord;
    u32 negativeEdgeVertex = ((u16) negativeQuadLength << 16) | 0xff00;
    reg_G3_VTX_XY = negativeEdgeVertex;
    reg_G3_TEXCOORD = mBottomRightTextureCoord;
    u32 positiveEdgeVertex = ((u16) negativeQuadLength << 16) | 0x100;
    reg_G3_VTX_XY = positiveEdgeVertex;
    reg_G3_TEXCOORD = 0x100;
    reg_G3_VTX_XY = 0x100;
    reg_G3_END_VTXS = 0;
    SetTexImageParamAndPlttBase(&mTextureParams[1]);
    reg_G3_BEGIN_VTXS = 1;
    reg_G3_TEXCOORD = 0;
    reg_G3_VTX_16 = negativeEdgeVertex;
    reg_G3_VTX_16 = 0;
    reg_G3_TEXCOORD = 0x1000000;
    reg_G3_VTX_XY = ((u16) (s16) (negativeQuadLength - 0x200) << 16) | 0xff00;
    reg_G3_TEXCOORD = 0x1000100;
    reg_G3_VTX_XY = ((u16) (s16) (negativeQuadLength - 0x200) << 16) | 0x100;
    reg_G3_TEXCOORD = 0x100;
    reg_G3_VTX_XY = positiveEdgeVertex;
    reg_G3_END_VTXS = 0;
}

static inline BOOL HasHeightBumpNopHandler(HeightBump *heightBump) {
    return heightBump->mHandlerFunc == &HeightBump::NopHandler;
}

static inline BOOL IsObjectInGroupOne(ColliderObject *reactiveObject) {
    return reactiveObject->mGroup == 1;
}

static inline BOOL IsObjectInReactiveObjectGroup(ColliderObject *reactiveObject) {
    return reactiveObject->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT;
}


Process *CreateHeightBumpSurface(void) {
    return new HeightBumpSurface();
}

BOOL ThreePartHeightBand::LoadThreePartHeightBandFilesWrapper() {
    LoadThreePartHeightBandFiles();
    return TRUE;
}

BOOL HeightBumpSurface::TryCreateModelsOrLocateTexture() {
    return mHeightBand.TryLocateAllTexture();
}

void HeightBumpSurface::UpdateContactsAndStartBump() {
    TileContact *chain1Contact = mBounds.mAttachedContacts[1];
    while (chain1Contact != NULL) {
        ColliderObject *chain1Owner = chain1Contact->mOwner;
        if (chain1Owner != NULL) {
            if (IsObjectInGroupOne(chain1Owner)) {
                s32 contactOwnerSlot = chain1Contact->mOwnerSlot;
                if ((u32) contactOwnerSlot < 2) {
                    s32 contactPosX = chain1Contact->mPosition->x;
                    if (mBumps[0].TryStart(contactPosX + 0x3000 - mPos.x, contactOwnerSlot)) {
                        mTileBoundsRecord.mFirst = contactPosX + 0x3000 - mPos.x;
                        mMainTileContact.SetBoundsFromObject(this, NULL, &mTileBoundsRecord, NULL, NULL);
                        mMainTileContact.mOwnerSlot = contactOwnerSlot;
                        mOwnerSlot = contactOwnerSlot;
                    }
                }
            }
        }
        chain1Contact = chain1Contact->mNextAttached[1];
    }
    TileContact *chain0Contact = mBounds.mAttachedContacts[0];
    if (chain0Contact == NULL) {
        return;
    }
    do {
        ColliderObject *chain0Owner = chain0Contact->mOwner;
        if (chain0Owner != NULL) {
            HeightBump *bump = mBumps;
            HeightBump *bumpEnd = &mBumps[1];
            do {
                if (!HasHeightBumpNopHandler(bump)) {
                    s32 bumpWorldX = bump->mCenterX + mPos.x;
                    if (IsObjectInGroupOne(chain0Owner)) {
                        s32 knockDeltaX = chain0Owner->mPos.x - bumpWorldX;
                        if (knockDeltaX >= -0x10000 && knockDeltaX < 0x10000) {
                            PlaneVector knockVector;
                            if (knockDeltaX < 0) {
                                knockVector.mX = -0xc00;
                            } else {
                                knockVector.mX = 0xc00;
                            }
                            knockVector.mY = 0x3000;
                            SlotPlayer *player = (SlotPlayer *) chain0Owner;
                            player->TryKnockBackHeavy(&knockVector, 0);
                            break;
                        }
                    } else {
                        if (IsObjectInReactiveObjectGroup(chain0Owner)) {
                            ReactiveObject *hazardObject = (ReactiveObject *) chain0Owner;
                            s32 hazardDeltaX = hazardObject->mPos.x - bumpWorldX;
                            if (hazardDeltaX >= -0x10000 && hazardDeltaX < 0x10000 &&
                                hazardObject->mBehaviorState != BEHAVIOR_STATE_BEING_CARRIED &&
                                hazardObject->mKindNumber != PROCESS_KIND_COIN && hazardObject->mHazardTimer == 0) {
                                if ((hazardObject->mFlags & 1) != 0) {
                                    hazardObject->mFlags = hazardObject->mFlags & ~1;
                                }
                                hazardObject->mHazardTimer = 8;
                                hazardObject->SetOwnerSlot(bump->mOwnerSlot);
                                hazardObject->mPendingReactions =
                                    hazardObject->mPendingReactions | PENDING_REACTION_HAZARD;
                                hazardObject->mHazardSide = (hazardDeltaX & 0x80000000) >> 31;
                                break;
                            }
                        }
                    }
                }
                bump++;
            } while (bump < bumpEnd);
        }
        chain0Contact = chain0Contact->mNextAttached[0];
    } while (chain0Contact != NULL);
}

s32 HeightBumpSurface::TryInitOnCreate() {
    if (!TryCreateFittedHeap(0x40, gProcessHeap)) {
        return FALSE;
    }
    mPendingReactions = 1;
    mHeightBand.SetupTextureParams();
    s32 extentUnits = (mCreationParam & 15) + 1;
    s32 leftX = -extentUnits << 15;
    mLeftX = leftX;
    mBounds.InitWithBounds(this, leftX + 0x2000, 0x4000, -(leftX + 0x2000), -0x8000, NULL, NULL, NULL, 0, 0, NULL);
    mBounds.AddToList();
    mColumnCount = extentUnits * 4 + 1;
    mTileBoundsRecord.mFlags = gTileBoundsRecordValues[0];
    mTileBoundsRecord.mFirst = gTileBoundsRecordValues[1];
    mTileBoundsRecord.mSecond = gTileBoundsRecordValues[2];
    mViewBoundsSize.mX = extentUnits << 4;
    mViewBoundsSize.mY = 0x20;
    HeightBump *bump = mBumps;
    HeightBump *bumpEnd = bump + 1;
    for (; bump < bumpEnd; bump++) {
        bump->Init(0);
    }
    return TRUE;
}

BOOL HeightBumpSurface::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0)) {
        return TRUE;
    }
    UpdateContactsAndStartBump();
    HeightBump *bump = mBumps;
    HeightBump *bumpEnd = bump + 1;
    for (; bump < bumpEnd; bump++) {
        BOOL isNopHandler = HasHeightBumpNopHandler(bump);
        if (!isNopHandler) {
            mMainTileContact.RefreshContactFlags(0);
        }
        bump->AdvanceHandler();
    }
    mBounds.RefreshBounds();
    return TRUE;
}

void HeightBumpSurface::UpdateColumnHeights() {
    u32 columnCount = mColumnCount;
    s16 *columnHeights = mColumnHeights;
    MIi_CpuClear16(0, columnHeights, columnCount * 2);
    HeightBump *bump = mBumps;
    HeightBump *bumpEnd = bump + 1;
    for (; bump < bumpEnd; bump++) {
        s32 bumpCenter = bump->mCenterX;
        s32 bumpHeight = bump->mHeight;
        if (gWrapLevel != 0) {
            s32 wrappedPos;
            s32 tableAngle = -0x3000;
            u32 wrapMask = gWrapMask;
            s32 wrappedOffset = (bumpCenter & wrapMask) - (mLeftX & wrapMask);
            wrappedPos = (wrappedOffset & wrapMask) - 0x10000;
            for (s32 i = 0; i < 8; i++) {
                wrappedPos &= wrapMask;
                s32 k = wrappedPos / 0x4000;
                if (k < columnCount) {
                    s32 heightScale = FX_SinIdx((u16) tableAngle) + 0x1000;
                    s32 columnHeight = (s32) (((s64) heightScale * bumpHeight + 0x800) >> 12) >> 6;
                    if (columnHeights[k] < columnHeight) {
                        columnHeights[k] = columnHeight;
                    }
                }
                tableAngle += 0x2000;
                wrappedPos += 0x4000;
            }
        } else {
            s32 j = (bumpCenter - mLeftX - 0x10000) / 0x4000;
            s32 endColumn = j + 8;
            s32 tableAngle = -0x3000;
            for (; j < endColumn; j++) {
                if (j < columnCount) {
                    s32 heightScale = FX_SinIdx((u16) tableAngle) + 0x1000;
                    s32 columnHeight = (s32) (((s64) heightScale * bumpHeight + 0x800) >> 12) >> 6;
                    if (columnHeights[j] < columnHeight) {
                        columnHeights[j] = columnHeight;
                    }
                }
                tableAngle += 0x2000;
            }
        }
    }
}

s32 HeightBumpSurface::DrawObject() {
    UpdateColumnHeights();
    HeightBump *bump = mBumps;
    HeightBump *bumpEnd = bump + 1;
    BOOL isBumpActive = FALSE;
    do {
        BOOL isNopHandler = HasHeightBumpNopHandler(bump);
        if (!isNopHandler) {
            isBumpActive = TRUE;
            break;
        }
        bump++;
    } while (bump < bumpEnd);
    NNS_G3dGeFlushBuffer();
    Vector drawPos(mPos);
    CallWrapPositionFunc(&drawPos, NULL, 1);
    G3_LoadMtx43(&gViewMatrix);
    mHeightBand.DrawWithHeights(&drawPos, mColumnHeights, mColumnCount, mLeftX, !isBumpActive);
    if (gWrapLevel == 1) {
        if ((drawPos.x >> 19) != 0) {
            drawPos.x -= 0x100000;
        } else {
            drawPos.x += 0x100000;
        }
        G3_LoadMtx43(&gViewMatrix);
        mHeightBand.DrawWithHeights(&drawPos, mColumnHeights, mColumnCount, mLeftX, !isBumpActive);
    }
    return TRUE;
}

s32 HeightBumpSurface::Release() {
    mBounds.RemoveFromList();
    return TRUE;
}

const s32 gTileBoundsRecordValues[3] = {(s32) 0x90080000, 0, 0xc000};
ProcessKindRecord gHeightBumpSurfaceRecord = {{CreateHeightBumpSurface, 0xbc, 0xea},
                                              ThreePartHeightBand::LoadThreePartHeightBandFilesWrapper};
