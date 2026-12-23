#include "autoload_3/course_tables_rect_entries.h"
#include "autoload_3/slot_and_material_texture_state.h"
#include "main/main_oam_entries.h"
#include "main/sound_requests.h"
#include "main/emitter_managers.h"
#include "types.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov000/tile_map_view_ov000.h"
#include "fixed12.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "autoload_2/process_create_delete.h"
#include "ov010/horizontal_mover.h"
#include "ov010/vertical_mover.h"
#include "ov010/koopa_troopa.h"
#include "ov010/carrying_segment_chain.h"
#include "ov010/horizontal_quad_mover.h"
#include "ov010/vertical_quad_mover.h"
#include "ov010/nine_part_quad_object.h"
#include "ov010/bounded_nine_part_quad_object.h"
#include "ov010/slot_shakes.h"
#include "ov000/tile_contact_find.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "ov000/reactive_object.h"
#include "ov000/tile_contact.h"
#include "main/line_attachment.h"
#include "parent_start_and_heap_forwarding.h"
#include "itcm/tile_contact_itcm.h"
#include "ov000/common.h"
#include "ov010/tiled_part_quad_bar.h"
#include "ov010/slot_player_value_tables.h"
#include "ov010/segment_chain.h"
#include "ov010/load_idokan_nsbtx_wrapper.h"
#include "main/model_render.h"
#include "ov010/common.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "ov011/common.h"
#include "registers.h"
#include "angle.h"
#include "timing.h"
#include "ov010/quad_grid.h"
#include "main/sound_ids.h"
#include "func_step.h"

PlaneVector gZeroTextureOffset(0, 0);
const ChainParams gChainParams[4] = {{0x8500, 0x2600, 0x4000, 6, 0},
                                     {0x8500, 0x5a00, -16384, 6, 0},
                                     {0x7200, 0x3800, 0x4000, 8, 0},
                                     {0x7200, 0x4800, -16384, 8, 0}};

void NinePartQuad::SetupTextureParams() {
    TextureHolder *holder;
    TextureParams *nextParams = mTextureParts[0].WriteTextureParamsForRange(&mTextureParams[0], 0x30000, 0, 9);
    holder = &mTextureParts[1];
    for (; holder < mTextureParts + 5; holder++, nextParams++) {
        WriteTextureParams(holder, nextParams, 0x30000, 0, 0);
    }
}

void NinePartQuad::RefreshExtents(s32 centerWidth, s32 centerHeight) {
    s32 centerWidthExtent = centerWidth << 16;
    s32 centerHeightExtent = centerHeight << 16;
    mCenterWidthExtent = centerWidthExtent;
    mCenterHeightExtent = centerHeightExtent;
    mOuterWidthExtent = centerWidthExtent + 0x20000;
    mOuterHeightExtent = centerHeightExtent + 0x10000;
}

void NinePartQuad::RefreshVertexCoords(s32 centerWidth, s32 centerHeight) {
    s32 halfWidth = centerWidth << 15;
    mCenterRightX = halfWidth >> 6;
    mCenterLeftX = -halfWidth >> 6;
    mOuterRightX = halfWidth + 0x10000 >> 6;
    mOuterLeftX = -(halfWidth + 0x10000) >> 6;
    mMarginRightX = halfWidth + 0x20000 >> 6;
    mMarginLeftX = -(halfWidth + 0x20000) >> 6;
    mCenterTopY = (centerHeight << 15);
    mCenterBottomY = -((centerHeight << 15));
    mOuterTopY = (centerHeight << 15) + 0x8000;
    mOuterBottomY = -((centerHeight << 15) + 0x8000);
    mMarginTopY = (centerHeight << 15) + 0x18000;
    mMarginBottomY = -((centerHeight << 15) + 0x18000);
}

static inline void WriteTexCoordNarrowed(s16 horizontalTextureCoord, s16 verticalTextureCoord) {
    reg_G3_TEXCOORD = (u16) horizontalTextureCoord | ((u16) verticalTextureCoord << 16);
}

static inline void WriteVtxXY(s16 x, s16 y) {
    reg_G3_VTX_XY = (u16) x | ((u16) y << 16);
}

void NinePartQuad::DrawTexturedQuad(TextureParams *textureParams, s32 startV, s32 endV, s32 uExtent, s16 upperY,
                                    s16 lowerY, s16 leftX, s16 rightX) {
    SetTexImageParamAndPlttBase(textureParams);
    s16 startTextureV = startV >> 8;
    s16 endTextureV = endV >> 8;
    s16 uTexture = uExtent >> 8;
    reg_G3_BEGIN_VTXS = 1;
    WriteTexCoordNarrowed(0, startTextureV);
    WriteVtxXY(leftX, upperY);
    WriteTexCoordNarrowed(0, endTextureV);
    WriteVtxXY(leftX, lowerY);
    WriteTexCoordNarrowed(uTexture, endTextureV);
    WriteVtxXY(rightX, lowerY);
    WriteTexCoordNarrowed(uTexture, startTextureV);
    WriteVtxXY(rightX, upperY);
    reg_G3_END_VTXS = 0;
}

static inline void WriteTexCoordAndVtx16(s16 horizontalTextureCoord, s16 verticalTextureCoord, s16 x, s16 y, s16 z) {
    reg_G3_TEXCOORD = horizontalTextureCoord | (verticalTextureCoord << 16);
    reg_G3_VTX_16 = (u16) x | ((u16) y << 16);
    reg_G3_VTX_16 = z;
}

static inline void WriteTexCoordAndVtxXY(s16 horizontalTextureCoord, s16 verticalTextureCoord, s16 x, s16 y) {
    reg_G3_TEXCOORD = horizontalTextureCoord | (verticalTextureCoord << 16);
    reg_G3_VTX_XY = (u16) x | ((u16) y << 16);
}

void NinePartQuad::DrawCorners() {
    s16 outerTop = mOuterTopY >> 6;
    s16 centerTop = mCenterTopY >> 6;
    SetTexImageParamAndPlttBase(&mTextureParams[0]);
    reg_G3_BEGIN_VTXS = 1;
    WriteTexCoordAndVtx16(0, 0x80, mOuterLeftX, outerTop, 0);
    WriteTexCoordAndVtxXY(0, 0x100, mOuterLeftX, centerTop);
    WriteTexCoordAndVtxXY(0x100, 0x100, mCenterLeftX, centerTop);
    WriteTexCoordAndVtxXY(0x100, 0x80, mCenterLeftX, outerTop);
    reg_G3_END_VTXS = 0;
    DrawTexturedQuad(outerTop ? &mTextureParams[2] : &mTextureParams[2], 0x8000, 0x10000, 0x10000, outerTop, centerTop,
                     mCenterRightX, mOuterRightX);
    s16 centerBottom = mCenterBottomY >> 6;
    s16 outerBottom = mOuterBottomY >> 6;
    DrawTexturedQuad(&mTextureParams[6], 0, 0x8000, 0x10000, centerBottom, outerBottom, mOuterLeftX, mCenterLeftX);
    DrawTexturedQuad(&mTextureParams[8], 0, 0x8000, 0x10000, centerBottom, outerBottom, mCenterRightX, mOuterRightX);
}

void NinePartQuad::DrawHorizontalEdges() {
    s32 centerWidthExtent = mCenterWidthExtent;
    DrawTexturedQuad(&mTextureParams[1], 0x8000, 0x10000, centerWidthExtent, mOuterTopY >> 6, mCenterTopY >> 6,
                     mCenterLeftX, mCenterRightX);
    DrawTexturedQuad(&mTextureParams[7], 0, 0x8000, centerWidthExtent, mCenterBottomY >> 6, mOuterBottomY >> 6,
                     mCenterLeftX, mCenterRightX);
}

void NinePartQuad::DrawVerticalEdges() {
    s32 centerHeightExtent = 0;
    centerHeightExtent += mCenterHeightExtent;
    s16 centerTop = mCenterTopY >> 6;
    s16 centerBottom = mCenterBottomY >> 6;
    DrawTexturedQuad(&mTextureParams[3], 0, centerHeightExtent, 0x10000, centerTop, centerBottom, mOuterLeftX,
                     mCenterLeftX);
    DrawTexturedQuad(&mTextureParams[5], 0, centerHeightExtent, 0x10000, centerTop, centerBottom, mCenterRightX,
                     mOuterRightX);
}

static inline void WriteMtxTrans(s32 x, s32 y, s32 z) {
    Vector translation = Vector(x, y, z);
    reg_G3_MTX_TRANS = translation.x;
    reg_G3_MTX_TRANS = translation.y;
    reg_G3_MTX_TRANS = translation.z;
}

void NinePartQuad::DrawCenter() {
    s32 centerHeightExtent = 0;
    centerHeightExtent += mCenterHeightExtent;
    DrawTexturedQuad(&mTextureParams[4], 0, centerHeightExtent, mCenterWidthExtent, mCenterTopY >> 6,
                     mCenterBottomY >> 6, mCenterLeftX, mCenterRightX);
}

void NinePartQuad::DrawTopMargin() {
    DrawTexturedQuad(&mTextureParams[10], 0, 0x10000, mOuterWidthExtent, mMarginTopY >> 6, mOuterTopY >> 6, mOuterLeftX,
                     mOuterRightX);
}

void NinePartQuad::DrawBottomMargin() {
    DrawTexturedQuad(&mTextureParams[9], 0, 0x10000, mOuterWidthExtent, mOuterBottomY >> 6, mMarginBottomY >> 6,
                     mOuterLeftX, mOuterRightX);
}

void NinePartQuad::DrawRightMargin() {
    s32 outerHeightExtent = 0;
    outerHeightExtent += mOuterHeightExtent;
    DrawTexturedQuad(&mTextureParams[12], 0, outerHeightExtent, 0x10000, mOuterTopY >> 6, mOuterBottomY >> 6,
                     mOuterRightX, mMarginRightX);
}

void NinePartQuad::DrawLeftMargin() {
    s32 outerHeightExtent = 0;
    outerHeightExtent += mOuterHeightExtent;
    DrawTexturedQuad(&mTextureParams[11], 0, outerHeightExtent, 0x10000, mOuterTopY >> 6, mOuterBottomY >> 6,
                     mMarginLeftX, mOuterLeftX);
}

void NinePartQuad::SetupSize(s32 centerWidth, s32 centerHeight, s32 marginBits) {
    mCenterWidth = centerWidth;
    mCenterHeight = centerHeight;
    mMarginBits = marginBits;
    RefreshExtents(centerWidth, centerHeight);
    RefreshVertexCoords(centerWidth, centerHeight);
    SetupTextureParams();
}

void DrawNinePartQuad(NinePartQuad *ninePartQuad, Vector *pos) {
    WriteMtxTrans(pos->x, pos->y, pos->z);
    reg_G3_MTX_SCALE = 0x40000;
    reg_G3_MTX_SCALE = 0x40000;
    reg_G3_MTX_SCALE = 0x40000;
    SetDifAmbAndSpeEmi();
    reg_G3_POLYGON_ATTR = 0x1f0080;
    ResetTextureMatrix();
    ninePartQuad->DrawCorners();
    u8 centerWidth = ninePartQuad->mCenterWidth;
    if (centerWidth != 0) {
        ninePartQuad->DrawHorizontalEdges();
    }
    u8 centerHeight = ninePartQuad->mCenterHeight;
    if (centerHeight != 0) {
        ninePartQuad->DrawVerticalEdges();
    }
    if (centerWidth != 0 && centerHeight != 0) {
        ninePartQuad->DrawCenter();
    }
    u8 marginBits = ninePartQuad->mMarginBits;
    if (marginBits & 1) {
        ninePartQuad->DrawTopMargin();
    }
    if (marginBits & 2) {
        ninePartQuad->DrawBottomMargin();
    }
    if (marginBits & 4) {
        ninePartQuad->DrawRightMargin();
    }
    if (marginBits & 8) {
        ninePartQuad->DrawLeftMargin();
    }
}

Process *CreateCarryingSegmentChain(void) {
    return new CarryingSegmentChain();
}

BOOL SegmentChain::SetCurrentFunc(SegmentChainFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(funcArgument);
        }
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)(funcArgument);
    }
    return TRUE;
}
void SegmentChain::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

BOOL SegmentChain::AdvanceUntilCarriedFound(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (TryFindCarried() != 0) {
            SetCurrentFunc(&SegmentChain::AdvanceUntilCarriedBitSet, 0);
        }
    }
    return TRUE;
}

BOOL SegmentChain::AdvanceUntilCarriedBitSet(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        SlotPlayer *carried = mCarried;
        Vector carriedPos(mPos);
        carriedPos.y += 0x40000;
        carriedPos.z = -0x80000;
        carried->StartApproachTargetPosAndFlag(&carriedPos);
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if ((mCarried->mActionFlags & PLAYER_FLAG_APPROACH_DONE) != 0) {
            SetCurrentFunc(&SegmentChain::AdvanceCarryUntilTimer, 0);
        }
    }
    return TRUE;
}

BOOL SegmentChain::AdvanceCarryUntilTimer(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        mTimer = 0x10;
        SetParamsFromLowBits();
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        UpdateSegmentsAndOffsets();
        Vector carryPos(mCarryOffset);
        carryPos.x += mPos.x;
        carryPos.y += mPos.y;
        mCarried->TryEnterCarriedStateAtPoint(this, &carryPos, 0, mParams->mFacingAngle);
        mTimer--;
        if (mTimer == 0) {
            SetCurrentFunc(&SegmentChain::AdvanceCarryToTargetAngle, 0);
        }
    }
    return TRUE;
}

BOOL SegmentChain::AdvanceCarryToTargetAngle(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        mTargetAngle = mParams->mTargetAngle;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        BOOL reached = AdvanceAngleToTarget();
        UpdateTiltAngle();
        UpdateSegmentsAndOffsets();
        Vector carryPos(mCarryOffset);
        SlotPlayer *carried = mCarried;
        if (reached != 0) {
            SetCurrentFunc(&SegmentChain::AdvanceUntilZoomMatchesMinCalls, 0);
        } else {
            carryPos.x += mPos.x;
            carryPos.y += mPos.y;
            carried->TryEnterCarriedStateAtPoint(this, &carryPos, mTiltAngle, mParams->mFacingAngle);
            StartSoundIdUnlessRunning(SE_PLY_CANNON_READY, &mPos);
        }
    }
    return TRUE;
}

BOOL SegmentChain::AdvanceUntilZoomMatchesMinCalls(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        mTimer = 0x80;
        gIsAlternateFollowActive[mCarriedSlot] = 1;
        gZoomFactorCounts[mCarriedSlot][3]++;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        UpdateSegmentsAndOffsets();
        Vector carryPos(mCarryOffset);
        u8 carriedSlot = mCarriedSlot;
        SlotPlayer *carried = mCarried;
        mTimer--;
        if ((gZoom[carriedSlot] == gPrevZoom[carriedSlot] || mTimer == 0) && mTimer <= 0x62) {
            carryPos.x += mPos.x;
            carryPos.y += mPos.y;
            carried->TryEnterCarriedStateAtPoint(this, &carryPos, mTiltAngle, mParams->mFacingAngle);
            SetCurrentFunc(&SegmentChain::AdvanceSquashGrowth, 0);
        } else {
            carryPos.x += mPos.x;
            carryPos.y += mPos.y;
            carried->TryEnterCarriedStateAtPoint(this, &carryPos, mTiltAngle, mParams->mFacingAngle);
        }
    }
    return TRUE;
}

ProcessKindRecord gCarryingSegmentChainRecord = {{CreateCarryingSegmentChain, 0xca, 0xf9}, LoadIDokanNsbtxWrapper};

BOOL SegmentChain::AdvanceSquashGrowth(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        mTimer = 8;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        UpdateSegmentsAndOffsets();
        Vector carryPos(mCarryOffset);
        SlotPlayer *carried = mCarried;
        mSquashAmount += 0x1000;
        mTimer--;
        if (mTimer == 0) {
            carried->TryLaunchFromCarriedState(this, mParams->mLaunchSpeed, mTiltAngle, mParams->mFacingAngle, 0, 1,
                                               mParams->mVerticalHoldFrameCount);
            StartSoundIdStacked(gSoundIdsByCharacter[GetSlotCharacter(mCarriedSlot)], &mPos);
            {
                Vector tipPos(mPos.x + mTipOffset.mX, mPos.y + mTipOffset.mY, mPos.z + 0x1000);
                s16 angleSineCosine[3];
                angleSineCosine[0] = FX_CosIdx((u16) mAngle);
                angleSineCosine[1] = FX_SinIdx((u16) mAngle);
                angleSineCosine[2] = 0;
                CreateEmitterAtWithThreeHalfwords(0x98, &tipPos, angleSineCosine);
                CreateEmitterAtWithThreeHalfwords(0x99, &tipPos, angleSineCosine);
            }
            SetCurrentFunc(&SegmentChain::AdvanceSquashShrink, 0);
        } else {
            carryPos.x += mPos.x;
            carryPos.y += mPos.y;
            if (mTiltAngle == 0) {
                carryPos.x -= 0x8000;
            }
            carried->TryEnterCarriedStateAtPoint(this, &carryPos, mTiltAngle, mParams->mFacingAngle);
        }
    }
    return TRUE;
}

BOOL SegmentChain::AdvanceSquashShrink(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        mTimer = 8;
    } else if (mCurrentFuncStep == FUNC_STEP_EXIT) {
        mSquashAmount = 0;
    } else {
        mSquashAmount -= 0x1000;
        mTimer--;
        if (mTimer == 0) {
            SetCurrentFunc(&SegmentChain::AdvanceAngleToUpright, 0);
        }
    }
    return TRUE;
}

BOOL SegmentChain::AdvanceAngleToUpright(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        mTargetAngle = ANGLE_QUARTER_TURN;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        BOOL reached = AdvanceAngleToTarget();
        if (reached != 0) {
            SetCurrentFunc(&SegmentChain::AdvanceUntilCarriedFound, 0);
        }
        UpdateSegmentsAndOffsets();
    }
    return TRUE;
}

const u32 gSoundIdsByCharacter[2] = {0x45, 0x141};

void SegmentChain::SetParamsFromLowBits() {
    s32 lowBits = mCreationParam & 7;
    if ((u32) lowBits < 6) {
        // PORT: the table has 4 entries. On the console gDefaultChainParams lies right behind it and gives 4 and 5
        mParams = lowBits < 4 ? gChainParams + lowBits : gDefaultChainParams + (lowBits - 4);
    } else {
        mParams = gDefaultChainParams;
    }
}

s32 CarryingSegmentChain::TryInitOnCreate() {
    if (SegmentChain::TryInitOnCreate() == 0) {
        return 0;
    }
    s32 endBoundsHeight =
        ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_SHORT_VIEW_PADDING) != 0) ? 0x1e0 : 0x260;
    mEndBoundsSize.mX = 0x260;
    mEndBoundsSize.mY = endBoundsHeight;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0x20;
    mViewBoundsSize.mX = 0x80;
    mViewBoundsSize.mY = 0x60;
    mCurrentFunc = 0;
    SetCurrentFunc(&SegmentChain::AdvanceUntilCarriedFound, 0);
    return 1;
}

BOOL CarryingSegmentChain::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    AdvanceCurrentFunc(0);
    return SegmentChain::AdvanceNormalState();
}

inline SegmentChain::~SegmentChain() {}
