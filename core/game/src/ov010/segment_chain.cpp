#include "ov010/tiled_part_quad_bar.h"
#include "fixed12.h"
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
#include "autoload_3/transition_view_and_toon_state.h"
#include "main/display_and_geometry_init.h"
#include "ov010/segment_chain.h"
#include "ov010/common.h"
#include "ov010/rotated_strip.h"
#include "ov010/carrying_segment_chain.h"
#include "ov010/load_idokan_nsbtx_wrapper.h"
#include "ov000/reactive_object.h"
#include "ov000/tile_contact_find.h"
#include "ov010/quad_grid.h"
#include "main/file_slot_loading.h"
#include "ov000/tile_contact.h"
#include "main/save_blocks.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/coin.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "geometry_flush_and_node_opcodes.h"
#include "angle.h"

const u8 gSingleMiddleParamIndices[2] __attribute__((aligned(4))) = {0x15, 0x17};
const u8 gSingleLastKind0ParamIndices[2] __attribute__((aligned(4))) = {0x10, 0x14};
const u8 gSingleFirstKind0ParamIndices[2] __attribute__((aligned(4))) = {0x16, 0x13};
const u8 gDoubleFirstKind2ParamIndices[3][2] __attribute__((aligned(4))) = {{0xd, 0xf}, {0x25, 0x27}, {0x35, 0x37}};
const u8 gDoubleLastKind2ParamIndices[3][2] __attribute__((aligned(4))) = {{0xc, 0xe}, {0x24, 0x26}, {0x34, 0x36}};
const u8 gDoubleLastKind0ParamIndices[3][2][2] = {
    {{0, 1}, {0xa, 9}}, {{0x18, 0x19}, {0x22, 0x21}}, {{0x28, 0x29}, {0x32, 0x31}}};
const u8 gDoubleFirstKind0ParamIndices[3][2][2] = {
    {{3, 5}, {8, 7}}, {{0x1b, 0x1d}, {0x20, 0x1f}}, {{0x2b, 0x2d}, {0x30, 0x2f}}};
const u8 gDoubleMiddleParamIndices[3][2][2] = {
    {{2, 4}, {0xb, 6}}, {{0x1a, 0x1c}, {0x23, 0x1e}}, {{0x2a, 0x2c}, {0x33, 0x2e}}};
const u8 gPartQuadBarTextureSourceIndices[56] = {
    0,    1,    0xa,  0xb,  0xc,  0xd,  0xe,  0xf,  0x10, 0x11, 0x12, 0x13, 0x18, 0x19, 0x1a, 0x1b, 0x6c, 0x6d, 0x6e,
    0x6f, 0x70, 0x72, 0x73, 0x75, 0x1c, 0x1d, 0x1e, 0x1f, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x2c, 0x2d,
    0x2e, 0x2f, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b, 0x40, 0x41, 0x42, 0x43};

static inline BOOL IsLinkSessionActive() {
    return gLinkSessionKind != 0;
}

static inline s32 ComputeFixed12ProductWide(s64 firstFactor, s64 secondFactor) {
    return (firstFactor * secondFactor + 0x800) >> 12;
}

static inline s32 ComputeFixed12ProductForChain(s32 firstFactor, s32 secondFactor) {
    return ((s64) firstFactor * secondFactor + 0x800) >> 12;
}

static inline void WriteChainPointFromXYPair(ChainPoint *chainPoint, const S32PointXY &source) {
    chainPoint->mX = source.mX >> 5;
    chainPoint->mY = source.mY >> 5;
}

static inline S32PointXY &ScaleXYPair(S32PointXY &xyPair, s32 factor) {
    xyPair.mX = ComputeFixed12ProductForChain(factor, xyPair.mX);
    xyPair.mY = ComputeFixed12ProductForChain(factor, xyPair.mY);
    return xyPair;
}

static inline S32PointXY &AddToXYPair(S32PointXY &a, s32 deltaX, s32 deltaY) {
    a.mX += deltaX;
    a.mY += deltaY;
    return a;
}

static inline S32PointXY &AddToXYPair(S32PointXY &a, const S32Point &b) {
    a.mX += b.mX;
    a.mY += b.mY;
    return a;
}

static inline S32PointXY &ShiftXYPairLeft(S32PointXY &xyPair, s32 shift) {
    xyPair.mX <<= shift;
    xyPair.mY <<= shift;
    return xyPair;
}

static inline S32PointXY &ShiftXYPairRight(S32PointXY &xyPair, s32 shift) {
    xyPair.mX >>= shift;
    xyPair.mY >>= shift;
    return xyPair;
}

static inline S32PointXY &AddXYPairInPlace(S32PointXY &xyPair, const S32PointXY &addend) {
    xyPair.mX += addend.mX;
    xyPair.mY += addend.mY;
    return xyPair;
}

static inline S32PointXY &ScaleXYPairInto(S32PointXY &result, const S32PointXY &source, s32 factor) {
    result.mX = ComputeFixed12ProductForChain(factor, source.mX);
    result.mY = ComputeFixed12ProductForChain(factor, source.mY);
    return result;
}

static inline void SetTextureParamRegisters(TextureParams *textureParams) {
    reg_G3_TEXIMAGE_PARAM = textureParams->mTexImageParam;
    reg_G3_TEXPLTT_BASE = textureParams->mTexPlttBase;
}

static inline BOOL IsSlotPlayerGroupObject(ColliderObject *reactiveObject) {
    return reactiveObject->mGroup == 1;
}

BOOL SegmentChain::TryCreateModelsOrLocateTexture() {
    return TryFillIDokanTextureParams(mTextureParams);
}

BOOL SegmentChain::TryFindCarried() {
    s32 limitX;
    TileContact *boundsEntry;
    BOOL kindMatches;
    s8 slot;
    s32 ownerX;
    ColliderObject *owner;

    limitX = gViewLeft[(s8) gCurrentSlot] + 0xa000;
    if (limitX > mPos.x) {
        return FALSE;
    }
    boundsEntry = mBounds.mAttachedContacts[0];
    for (; boundsEntry != NULL; boundsEntry = boundsEntry->mNextAttached[0]) {
        owner = boundsEntry->mOwner;
        if (owner != NULL) {
            kindMatches = IsSlotPlayerGroupObject(owner);
            if (kindMatches != 0) {
                SlotPlayer *player = (SlotPlayer *) owner;
                slot = boundsEntry->mOwnerSlot;
                if ((u32) slot < 2) {
                    ownerX = owner->mPos.x;
                    Vector ownerRange;
                    TryGetTopBounds(&owner->mMainTileContact, &ownerRange);
                    if (ownerX + ownerRange.x > mPos.x - 0x10000) {
                        if (ownerX + ownerRange.y < mPos.x + 0x10000) {
                            if (player->TryClaimForApproach() == 0) {
                                continue;
                            }
                            mCarried = player;
                            mCarriedSlot = slot;
                            return TRUE;
                        }
                    }
                }
            }
        }
    }
    return FALSE;
}

Vector gDrawScale(0x40000, 0x40000, 0x40000);

BOOL SegmentChain::AdvanceAngleToTarget() {
    u16 targetAngle = mTargetAngle;
    u16 angle = mAngle;
    s32 signedTarget = targetAngle << 16 >> 16;
    s16 distance = signedTarget - angle;
    if (distance == 0) {
        return TRUE;
    }
    if (distance < 0) {
        angle -= 0x100;
        distance = signedTarget - angle;
        if (distance >= 0) {
            mAngle = targetAngle;
            return TRUE;
        }
    } else {
        angle = angle + 0x100;
        distance = signedTarget - angle;
        if (distance <= 0) {
            mAngle = targetAngle;
            return TRUE;
        }
    }
    mAngle = angle;
    return FALSE;
}

void SegmentChain::UpdateTiltAngle() {
    s16 tilt = mAngle - 0x4000;
    if (tilt < 0) {
        tilt = -tilt;
    }
    mTiltAngle = tilt;
}

void SegmentChain::UpdateSegmentsAndOffsets() {
    s32 runningAngle;
    ChainSegment *segment;
    ChainSegment *segmentsEnd;
    s32 anglePerRecord;
    s32 angleSpan = (mAngle - 0x4000) << 16;
    angleSpan >>= 4;
    mCarryOffset.x = 0;
    mCarryOffset.y = 0;
    mCarryOffset.z = 0;
    mCarryOffset.z = -0x80000;
    segment = mSegments;
    segmentsEnd = segment + 4;
    anglePerRecord = angleSpan / 4;
    runningAngle = 0x4000000;
    do {
        u16 recordAngle = runningAngle >> 12;
        segment->mLength = 0x8000;
        segment->mAngle = recordAngle;
        s32 tableIndex = (recordAngle >> 4) * 2;
        mCarryOffset.x += MUL_FIXED12_ROUNDED(0x8000, FX_SinCosTable_[tableIndex + 1]);
        mCarryOffset.y += MUL_FIXED12_ROUNDED(0x8000, FX_SinCosTable_[tableIndex]);
        segment++;
        runningAngle += anglePerRecord;
    } while (segment < segmentsEnd);
    u16 lastAngle = runningAngle >> 12;
    segment->mLength = 0x10000;
    segment->mAngle = lastAngle;
    mTipOffset.SetXY(mCarryOffset.x, mCarryOffset.y);
    s32 lastTableIndex = (lastAngle >> 4) * 2;
    s16 cosine = FX_SinCosTable_[lastTableIndex + 1];
    s16 sine = FX_SinCosTable_[lastTableIndex];
    mTipOffset.mX += MUL_FIXED12_ROUNDED(0x10000, cosine);
    mTipOffset.mY += MUL_FIXED12_ROUNDED(0x10000, sine);
    mCarryOffset.x += MUL_FIXED12_ROUNDED(0x8000, cosine);
    mCarryOffset.y += MUL_FIXED12_ROUNDED(0x8000, sine);
    mCarryOffset.y -= 0x2000;
}

s32 SegmentChain::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return 0;
    }
    mPendingReactions = 1;
    mPos.z = 0;
    mAngle = ANGLE_QUARTER_TURN;
    mSquashAmount = 0;
    UpdateSegmentsAndOffsets();
    mBounds.InitWithBounds(this, -0x10000, 0x40000, 0x10000, 0, NULL, NULL, NULL, 0, 0, NULL);
    mBounds.AddToList();
    return 1;
}

BOOL SegmentChain::AdvanceNormalState() {
    mBounds.RefreshBounds();
    return TRUE;
}

s32 SegmentChain::DrawObject() {
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    Vector drawPos(mPos);
    if (gZoom[gCurrentSlot] != 0x1000) {
        drawPos.x += 0x1000;
        drawPos.y -= 0x1000;
    }
    if (gQuadGridFlags[gCurrentSlot] != 0) {
        drawPos.z = 0x140000;
    } else {
        drawPos.z = 0;
    }
    DrawSegmentChainAtPos(mTextureParams, &drawPos, mSegments, &mSegments[5], mSquashAmount);
    return 1;
}

s32 SegmentChain::Release() {
    mBounds.RemoveFromList();
    return 1;
}

// PORT: inline and always written, because other files define an inline copy too.
__attribute__((used)) inline SegmentChain::~SegmentChain() {}

s32 ComputeSegmentLengthSum(void *unusedArgument, ChainSegment *segment, ChainSegment *segmentsEnd) {
    s32 total = 0;
    do {
        total += segment->mLength;
        segment++;
    } while (segment < segmentsEnd);
    return total;
}

void DrawQuadFromPoints(void *unusedArgument, QuadPoint *firstPoint, QuadPoint *secondPoint, QuadPoint *fourthPoint,
                        QuadPoint *thirdPoint, s32 remainingBefore, s32 remainingAfter, TextureParams *textureParams) {
    SetTextureParamRegisters(textureParams);
    u16 firstV = (remainingBefore << 8) >> 16;
    reg_G3_BEGIN_VTXS = 1;
    reg_G3_TEXCOORD = firstV << 16;
    u16 secondV = (remainingAfter << 8) >> 16;
    reg_G3_VTX_16 = firstPoint->mX | (firstPoint->mY << 16);
    reg_G3_VTX_16 = 0;
    reg_G3_TEXCOORD = (firstV << 16) | 0x100;
    reg_G3_VTX_XY = secondPoint->mX | (secondPoint->mY << 16);
    reg_G3_TEXCOORD = (secondV << 16) | 0x100;
    reg_G3_VTX_XY = thirdPoint->mX | (thirdPoint->mY << 16);
    reg_G3_TEXCOORD = secondV << 16;
    reg_G3_VTX_XY = fourthPoint->mX | (fourthPoint->mY << 16);
    reg_G3_END_VTXS = 0;
}

void DrawSegmentChain(TextureParams *textureParams, ChainSegment *segment, ChainSegment *segmentsEnd,
                      s32 squashAmount) {
    ChainPoint centerPoint;
    ChainPoint plusEdgePoint;
    ChainPoint minusEdgePoint;
    ChainPoint nextCenterPoint;
    ChainPoint nextPlusEdgePoint;
    ChainPoint nextMinusEdgePoint;
    ChainPoint arcCenterPoint;
    ChainPoint arcPlusEdgePoint;
    ChainPoint arcMinusEdgePoint;
    ChainPoint endCenterPoint;
    ChainPoint endPlusEdgePoint;
    ChainPoint endMinusEdgePoint;
    s32 remainingLength = ComputeSegmentLengthSum(textureParams, segment, segmentsEnd);
    s32 segmentAngle = segment->mAngle;
    s32 nextRemainingLength;
    s32 positionX = 0;
    s32 positionY = 0;
    s32 segmentLength = segment->mLength;
    segment++;
    {
        S32PointXY pointVector(FX_SinCosTable_[(((u16) (segmentAngle + 0x4000) >> 4) << 1) + 1],
                               FX_SinCosTable_[((u16) (segmentAngle + 0x4000) >> 4) << 1]);
        S32PointXY scaledVector(pointVector.mX << 4, pointVector.mY << 4);
        WriteChainPointFromXYPair(&plusEdgePoint, scaledVector);
    }
    {
        S32PointXY pointVector(FX_SinCosTable_[(((u16) (segmentAngle - 0x4000) >> 4) << 1) + 1],
                               FX_SinCosTable_[((u16) (segmentAngle - 0x4000) >> 4) << 1]);
        S32PointXY scaledVector(pointVector.mX << 4, pointVector.mY << 4);
        WriteChainPointFromXYPair(&minusEdgePoint, scaledVector);
    }
    {
        S32PointXY pointVector(positionX, positionY);
        WriteChainPointFromXYPair(&centerPoint, pointVector);
    }
    u16 nextSegmentAngle;
    do {
        nextRemainingLength = remainingLength - segmentLength;
        {
            S32PointXY pointVector(
                ComputeFixed12ProductForChain(FX_SinCosTable_[((segmentAngle >> 4) << 1) + 1], segmentLength),
                ComputeFixed12ProductForChain(FX_SinCosTable_[(segmentAngle >> 4) << 1], segmentLength));
            AddToXYPair(pointVector, positionX, positionY);
            positionX = pointVector.mX;
            positionY = pointVector.mY;
        }
        {
            S32PointXY pointVector(positionX, positionY);
            WriteChainPointFromXYPair(&nextCenterPoint, pointVector);
        }
        nextSegmentAngle = segment->mAngle;
        u16 midAngle = segmentAngle + ((u32) (((u16) (nextSegmentAngle - segmentAngle) << 16) >> 1) >> 16);
        {
            S32PointXY pointVector(FX_SinCosTable_[(((u16) (midAngle + 0x4000) >> 4) << 1) + 1],
                                   FX_SinCosTable_[((u16) (midAngle + 0x4000) >> 4) << 1]);
            WriteChainPointFromXYPair(&nextPlusEdgePoint,
                                      AddToXYPair(ShiftXYPairLeft(pointVector, 4), positionX, positionY));
        }
        {
            S32PointXY pointVector(FX_SinCosTable_[(((u16) (midAngle - 0x4000) >> 4) << 1) + 1],
                                   FX_SinCosTable_[((u16) (midAngle - 0x4000) >> 4) << 1]);
            WriteChainPointFromXYPair(&nextMinusEdgePoint,
                                      AddToXYPair(ShiftXYPairLeft(pointVector, 4), positionX, positionY));
        }
        DrawQuadFromPoints(textureParams, (QuadPoint *) &plusEdgePoint, (QuadPoint *) &centerPoint,
                           (QuadPoint *) &nextPlusEdgePoint, (QuadPoint *) &nextCenterPoint, remainingLength,
                           nextRemainingLength, textureParams);
        DrawQuadFromPoints(textureParams, (QuadPoint *) &centerPoint, (QuadPoint *) &minusEdgePoint,
                           (QuadPoint *) &nextCenterPoint, (QuadPoint *) &nextMinusEdgePoint, remainingLength,
                           nextRemainingLength, (textureParams + 2));
        centerPoint.mX = nextCenterPoint.mX;
        centerPoint.mY = nextCenterPoint.mY;
        plusEdgePoint.mX = nextPlusEdgePoint.mX;
        plusEdgePoint.mY = nextPlusEdgePoint.mY;
        minusEdgePoint.mX = nextMinusEdgePoint.mX;
        minusEdgePoint.mY = nextMinusEdgePoint.mY;
        remainingLength = nextRemainingLength;
        segmentAngle = nextSegmentAngle;
        segmentLength = segment->mLength;
        segment++;
    } while (segment < segmentsEnd);
    s32 arcLength = segmentLength - squashAmount;
    u16 arcAngle = 0x6000;
    s32 arcStepCount = 0;
    s16 lastSine = FX_SinCosTable_[(nextSegmentAngle >> 4) << 1];
    s16 lastCosine = FX_SinCosTable_[((nextSegmentAngle >> 4) << 1) + 1];
    s16 plusSine = FX_SinCosTable_[((u16) (segmentAngle + 0x4000) >> 4) << 1];
    s16 plusCosine = FX_SinCosTable_[(((u16) (segmentAngle + 0x4000) >> 4) << 1) + 1];
    s16 minusSine = FX_SinCosTable_[((u16) (segmentAngle - 0x4000) >> 4) << 1];
    s16 minusCosine = FX_SinCosTable_[(((u16) (segmentAngle - 0x4000) >> 4) << 1) + 1];
    S32Point arcPosition;
    do {
        s32 arcSine = FX_SinCosTable_[(arcAngle >> 4) << 1];
        s32 arcCosine = FX_SinCosTable_[((arcAngle >> 4) << 1) + 1];
        s32 arcDistance;
        {
            S32PointXY arcProjection(ComputeFixed12ProductWide(arcCosine, arcLength >> 1), 0);
            S32PointXY arcLengthVector(arcLength, 0);
            AddXYPairInPlace(arcProjection, ShiftXYPairRight(arcLengthVector, 1));
            arcDistance = arcProjection.mX;
        }
        s32 arcRemainingLength = nextRemainingLength - arcDistance;
        {
            S32PointXY pointVector(ComputeFixed12ProductWide(lastCosine, arcDistance),
                                   ComputeFixed12ProductWide(lastSine, arcDistance));
            arcPosition = AddToXYPair(pointVector, positionX, positionY);
        }
        {
            S32PointXY pointVector(arcPosition.mX, arcPosition.mY);
            WriteChainPointFromXYPair(&arcCenterPoint, pointVector);
        }
        s32 edgeScale = ComputeFixed12ProductWide(squashAmount, arcSine) + 0x10000;
        {
            S32PointXY pointVector;
            pointVector.mY = plusSine;
            pointVector.mX = plusCosine;
            WriteChainPointFromXYPair(&arcPlusEdgePoint, AddToXYPair(ScaleXYPair(pointVector, edgeScale), arcPosition));
        }
        {
            S32PointXY pointVector;
            pointVector.mY = minusSine;
            pointVector.mX = minusCosine;
            WriteChainPointFromXYPair(&arcMinusEdgePoint,
                                      AddToXYPair(ScaleXYPair(pointVector, edgeScale), arcPosition));
        }
        DrawQuadFromPoints(textureParams, (QuadPoint *) &plusEdgePoint, (QuadPoint *) &centerPoint,
                           (QuadPoint *) &arcPlusEdgePoint, (QuadPoint *) &arcCenterPoint, remainingLength,
                           arcRemainingLength, textureParams);
        DrawQuadFromPoints(textureParams, (QuadPoint *) &centerPoint, (QuadPoint *) &minusEdgePoint,
                           (QuadPoint *) &arcCenterPoint, (QuadPoint *) &arcMinusEdgePoint, remainingLength,
                           arcRemainingLength, (textureParams + 2));
        centerPoint.mX = arcCenterPoint.mX;
        centerPoint.mY = arcCenterPoint.mY;
        plusEdgePoint.mX = arcPlusEdgePoint.mX;
        plusEdgePoint.mY = arcPlusEdgePoint.mY;
        minusEdgePoint.mX = arcMinusEdgePoint.mX;
        minusEdgePoint.mY = arcMinusEdgePoint.mY;
        arcAngle = arcAngle - 0x2000;
        arcStepCount++;
        remainingLength = arcRemainingLength;
    } while (arcStepCount < 4);
    S32Point endPosition;
    {
        S32PointXY scaledVector((s64) lastCosine, (s64) lastSine);
        S32PointXY pointVector;
        AddToXYPair(ScaleXYPairInto(pointVector, scaledVector, 0x10000), arcPosition);
        endPosition = pointVector;
    }
    {
        S32PointXY pointVector(endPosition.mX, endPosition.mY);
        WriteChainPointFromXYPair(&endCenterPoint, pointVector);
    }
    {
        S32PointXY pointVector(FX_SinCosTable_[(((u16) (nextSegmentAngle + 0x4000) >> 4) << 1) + 1],
                               FX_SinCosTable_[((u16) (nextSegmentAngle + 0x4000) >> 4) << 1]);
        WriteChainPointFromXYPair(&endPlusEdgePoint, AddToXYPair(ShiftXYPairLeft(pointVector, 4), endPosition));
    }
    {
        S32PointXY pointVector(FX_SinCosTable_[(((u16) (nextSegmentAngle - 0x4000) >> 4) << 1) + 1],
                               FX_SinCosTable_[((u16) (nextSegmentAngle - 0x4000) >> 4) << 1]);
        WriteChainPointFromXYPair(&endMinusEdgePoint, AddToXYPair(ShiftXYPairLeft(pointVector, 4), endPosition));
    }
    DrawQuadFromPoints(textureParams, (QuadPoint *) &plusEdgePoint, (QuadPoint *) &centerPoint,
                       (QuadPoint *) &endPlusEdgePoint, (QuadPoint *) &endCenterPoint, 0x10000, 0, (textureParams + 1));
    DrawQuadFromPoints(textureParams, (QuadPoint *) &centerPoint, (QuadPoint *) &minusEdgePoint,
                       (QuadPoint *) &endCenterPoint, (QuadPoint *) &endMinusEdgePoint, 0x10000, 0,
                       (textureParams + 3));
}

void DrawSegmentChainAtPos(TextureParams *textureParams, Vector *pos, ChainSegment *segments, ChainSegment *segmentsEnd,
                           s32 squashAmount) {
    s32 posZ = pos->z;
    s32 posY = pos->y;
    s32 posX = pos->x;
    reg_G3_MTX_TRANS = posX;
    reg_G3_MTX_TRANS = posY;
    reg_G3_MTX_TRANS = posZ;
    reg_G3_MTX_SCALE = 0x20000;
    reg_G3_MTX_SCALE = 0x20000;
    reg_G3_MTX_SCALE = 0x20000;
    reg_G3_DIF_AMB = 0xffff;
    reg_G3_SPE_EMI = 0;
    reg_G3_POLYGON_ATTR = 0x1f00c0;
    reg_G3_MTX_MODE = 3;
    reg_G3_MTX_IDENTITY = 0;
    reg_G3_MTX_MODE = 2;
    DrawSegmentChain(textureParams, segments, segmentsEnd, squashAmount);
}

void PartQuadBar::SetupPartTextureParams(u32 setIndex, u32 singleBit, u32 horizontalBit, u32 firstPartKind,
                                         u32 lastPartKind) {
    TextureParams **partCursor = mPartTextureParams;
    if (firstPartKind == 0) {
        if (singleBit != 0) {
            *partCursor++ = &mTextureParams[gSingleFirstKind0ParamIndices[horizontalBit]];
        } else {
            *partCursor++ = &mTextureParams[gDoubleFirstKind0ParamIndices[setIndex][horizontalBit][0]];
            TextureParams *secondTextureParams = mTextureParams;
            secondTextureParams += gDoubleFirstKind0ParamIndices[setIndex][horizontalBit][1];
            *partCursor++ = secondTextureParams;
        }
    } else if (firstPartKind == 2) {
        if (singleBit != 0) {
            *partCursor++ = &mTextureParams[0x12];
        } else {
            *partCursor++ = &mTextureParams[gDoubleFirstKind2ParamIndices[setIndex][0]];
            TextureParams *secondTextureParams = mTextureParams;
            secondTextureParams += gDoubleFirstKind2ParamIndices[setIndex][1];
            *partCursor++ = secondTextureParams;
        }
    }
    if (singleBit != 0) {
        *partCursor++ = &mTextureParams[gSingleMiddleParamIndices[horizontalBit]];
    } else {
        *partCursor++ = &mTextureParams[gDoubleMiddleParamIndices[setIndex][horizontalBit][0]];
        TextureParams *secondTextureParams = mTextureParams;
        secondTextureParams += gDoubleMiddleParamIndices[setIndex][horizontalBit][1];
        *partCursor++ = secondTextureParams;
    }
    if (lastPartKind == 0) {
        if (singleBit != 0) {
            *partCursor++ = &mTextureParams[gSingleLastKind0ParamIndices[horizontalBit]];
        } else {
            *partCursor++ = &mTextureParams[gDoubleLastKind0ParamIndices[setIndex][horizontalBit][0]];
            TextureParams *secondTextureParams = mTextureParams;
            secondTextureParams += gDoubleLastKind0ParamIndices[setIndex][horizontalBit][1];
            *partCursor++ = secondTextureParams;
        }
    } else if (lastPartKind == 2) {
        if (singleBit != 0) {
            *partCursor++ = &mTextureParams[0x11];
        } else {
            *partCursor++ = &mTextureParams[gDoubleLastKind2ParamIndices[setIndex][0]];
            TextureParams *secondTextureParams = mTextureParams;
            secondTextureParams += gDoubleLastKind2ParamIndices[setIndex][1];
            *partCursor++ = secondTextureParams;
        }
    }
    mPartTextureParamsEnd = partCursor;
}

void PartQuadBar::DrawTexturedQuad(PlaneVector *pos, TextureParams *textureParams, s32 centerWidth, s32 centerHeight,
                                   PlaneVector *textureOffset) {
    SetTexImageParamAndPlttBase(textureParams);
    s32 posX = pos->mX;
    s32 posY = pos->mY;
    s32 startX = (s16) (posX >> 6);
    s32 startY = (s16) (posY >> 6);
    reg_G3_BEGIN_VTXS = 1;
    s32 endY = (s16) (posY - centerHeight >> 6);
    s32 endX = (s16) (posX + centerWidth >> 6);
    reg_G3_TEXCOORD = (u16) ((s16) (textureOffset->mX >> 8)) | (u16) ((s16) (textureOffset->mY >> 8)) << 16;
    reg_G3_VTX_16 = (u16) startX | (u16) startY << 16;
    reg_G3_VTX_16 = 0;
    reg_G3_TEXCOORD = (u16) ((s16) (textureOffset->mX >> 8)) | (u16) ((s16) (textureOffset->mY + centerHeight >> 8))
                                                                   << 16;
    reg_G3_VTX_XY = (u16) startX | (u16) endY << 16;
    reg_G3_TEXCOORD = (u16) ((s16) (textureOffset->mX + centerWidth >> 8)) |
                      (u16) ((s16) (textureOffset->mY + centerHeight >> 8)) << 16;
    reg_G3_VTX_XY = (u16) endX | (u16) endY << 16;
    reg_G3_TEXCOORD = (u16) ((s16) (textureOffset->mX + centerWidth >> 8)) | (u16) ((s16) (textureOffset->mY >> 8))
                                                                                 << 16;
    reg_G3_VTX_XY = (u16) endX | (u16) startY << 16;
    reg_G3_END_VTXS = 0;
}

void PartQuadBar::DrawSingleVertical(Vector *pos, u16 angle) {
    s32 remaining = mLength;
    if (remaining <= 0) {
        return;
    }
    SetTranslateScaleRotZAndAttr(*pos, &gDrawScale, angle);
    PlaneVector drawPos(-0x8000, remaining >> 1);
    TextureParams **partCursor = mPartTextureParams;
    s32 partLength;
    if (mFirstPartKind != 1) {
        partLength = 0x10000;
        if (remaining < 0x10000) {
            partLength = remaining;
        }
        DrawTexturedQuad(&drawPos, *partCursor++, 0x10000, partLength, &gZeroTextureOffset);
        remaining -= partLength;
        if (remaining <= 0) {
            return;
        }
        drawPos.mY -= partLength;
    }
    partLength = remaining;
    if (mLastPartKind != 1) {
        partLength = remaining - 0x10000;
    }
    DrawTexturedQuad(&drawPos, *partCursor, 0x10000, partLength, &gZeroTextureOffset);
    s32 lastPartLength = remaining - partLength;
    if (lastPartLength <= 0) {
        return;
    }
    drawPos.mY -= partLength;
    DrawTexturedQuad(&drawPos, partCursor[1], 0x10000, lastPartLength, &gZeroTextureOffset);
}

void PartQuadBar::DrawSingleHorizontal(Vector *pos, u16 angle) {
    s32 remaining = mLength;
    if (remaining <= 0) {
        return;
    }
    SetTranslateScaleRotZAndAttr(*pos, &gDrawScale, angle);
    PlaneVector drawPos(-remaining >> 1, 0x8000);
    TextureParams **partCursor = mPartTextureParams;
    s32 partLength;
    if (mFirstPartKind != 1) {
        partLength = 0x10000;
        if (remaining < 0x10000) {
            partLength = remaining;
        }
        DrawTexturedQuad(&drawPos, *partCursor++, partLength, 0x10000, &gZeroTextureOffset);
        remaining -= partLength;
        if (remaining <= 0) {
            return;
        }
        drawPos.mX += partLength;
    }
    partLength = remaining;
    if (mLastPartKind != 1) {
        partLength = remaining - 0x10000;
    }
    DrawTexturedQuad(&drawPos, *partCursor, partLength, 0x10000, &gZeroTextureOffset);
    s32 lastPartLength = remaining - partLength;
    if (lastPartLength <= 0) {
        return;
    }
    drawPos.mX += partLength;
    DrawTexturedQuad(&drawPos, partCursor[1], lastPartLength, 0x10000, &gZeroTextureOffset);
}

void PartQuadBar::DrawDoubleVertical(Vector *pos, u16 angle) {
    s32 remaining = mLength;
    if (remaining <= 0) {
        return;
    }
    SetTranslateScaleRotZAndAttr(*pos, &gDrawScale, angle);
    PlaneVector firstColumnPos(-0x10000, remaining >> 1);
    PlaneVector secondColumnPos(0, remaining >> 1);
    TextureParams **partCursor = mPartTextureParams;
    s32 partLength;
    if (mFirstPartKind != 1) {
        partLength = 0x10000;
        if (remaining < 0x10000) {
            partLength = remaining;
        }
        DrawTexturedQuad(&firstColumnPos, *partCursor++, 0x10000, partLength, &gZeroTextureOffset);
        DrawTexturedQuad(&secondColumnPos, *partCursor++, 0x10000, partLength, &gZeroTextureOffset);
        remaining -= partLength;
        if (remaining <= 0) {
            return;
        }
        firstColumnPos.mY -= partLength;
        secondColumnPos.mY -= partLength;
    }
    partLength = remaining;
    if (mLastPartKind != 1) {
        partLength = remaining - 0x10000;
    }
    DrawTexturedQuad(&firstColumnPos, partCursor[0], 0x10000, partLength, &gZeroTextureOffset);
    DrawTexturedQuad(&secondColumnPos, partCursor[1], 0x10000, partLength, &gZeroTextureOffset);
    remaining -= partLength;
    if (remaining <= 0) {
        return;
    }
    firstColumnPos.mY -= partLength;
    secondColumnPos.mY -= partLength;
    DrawTexturedQuad(&firstColumnPos, partCursor[2], 0x10000, remaining, &gZeroTextureOffset);
    DrawTexturedQuad(&secondColumnPos, partCursor[3], 0x10000, remaining, &gZeroTextureOffset);
}

void PartQuadBar::DrawDoubleHorizontal(Vector *pos, u16 angle) {
    s32 remaining = mLength;
    if (remaining <= 0) {
        return;
    }
    SetTranslateScaleRotZAndAttr(*pos, &gDrawScale, angle);
    if (mReversed != 0) {
        TextureParams **reverseCursor = mPartTextureParamsEnd;
        PlaneVector reverseHighYPos(remaining >> 1, 0x10000);
        PlaneVector reverseLowYPos(remaining >> 1, 0);
        s32 reversePartLength;
        if (mLastPartKind != 1) {
            reversePartLength = 0x10000;
            if (remaining < 0x10000) {
                reversePartLength = remaining;
            }
            {
                reverseHighYPos.mX -= reversePartLength;
                reverseLowYPos.mX -= reversePartLength;
                PlaneVector reverseLastPartOffset(0x10000 - reversePartLength, 0);
                DrawTexturedQuad(&reverseLowYPos, reverseCursor[-1], reversePartLength, 0x10000,
                                 &reverseLastPartOffset);
                reverseCursor -= 2;
                DrawTexturedQuad(&reverseHighYPos, *reverseCursor, reversePartLength, 0x10000, &reverseLastPartOffset);
                remaining -= reversePartLength;
            }
            if (remaining <= 0) {
                return;
            }
        }
        reversePartLength = remaining;
        if (mFirstPartKind != 1) {
            reversePartLength = remaining - 0x10000;
        }
        reverseHighYPos.mX -= reversePartLength;
        reverseLowYPos.mX -= reversePartLength;
        DrawTexturedQuad(&reverseLowYPos, reverseCursor[-1], reversePartLength, 0x10000, &gZeroTextureOffset);
        DrawTexturedQuad(&reverseHighYPos, reverseCursor[-2], reversePartLength, 0x10000, &gZeroTextureOffset);
        remaining -= reversePartLength;
        if (remaining <= 0) {
            return;
        }
        reverseHighYPos.mX -= remaining;
        reverseLowYPos.mX -= remaining;
        PlaneVector reverseFirstPartOffset(0x10000 - remaining, 0);
        DrawTexturedQuad(&reverseLowYPos, reverseCursor[-3], remaining, 0x10000, &reverseFirstPartOffset);
        DrawTexturedQuad(&reverseHighYPos, reverseCursor[-4], remaining, 0x10000, &reverseFirstPartOffset);
    } else {
        PlaneVector forwardHighYPos(-remaining >> 1, 0x10000);
        PlaneVector forwardLowYPos(-remaining >> 1, 0);
        TextureParams **forwardCursor = mPartTextureParams;
        s32 forwardPartLength = 0x10000;
        if (mFirstPartKind != 1) {
            if (remaining < 0x10000) {
                forwardPartLength = remaining;
            }
            DrawTexturedQuad(&forwardHighYPos, *forwardCursor++, forwardPartLength, 0x10000, &gZeroTextureOffset);
            DrawTexturedQuad(&forwardLowYPos, *forwardCursor++, forwardPartLength, 0x10000, &gZeroTextureOffset);
            remaining -= forwardPartLength;
            if (remaining <= 0) {
                return;
            }
            forwardHighYPos.mX += forwardPartLength;
            forwardLowYPos.mX += forwardPartLength;
        }
        forwardPartLength = remaining;
        if (mLastPartKind != 1) {
            forwardPartLength = remaining - 0x10000;
        }
        DrawTexturedQuad(&forwardHighYPos, forwardCursor[0], forwardPartLength, 0x10000, &gZeroTextureOffset);
        DrawTexturedQuad(&forwardLowYPos, forwardCursor[1], forwardPartLength, 0x10000, &gZeroTextureOffset);
        remaining -= forwardPartLength;
        if (remaining <= 0) {
            return;
        }
        forwardHighYPos.mX += forwardPartLength;
        forwardLowYPos.mX += forwardPartLength;
        DrawTexturedQuad(&forwardHighYPos, forwardCursor[2], remaining, 0x10000, &gZeroTextureOffset);
        DrawTexturedQuad(&forwardLowYPos, forwardCursor[3], remaining, 0x10000, &gZeroTextureOffset);
    }
}

void LoadPartQuadBarFiles(void) {
    BOOL hasSmallLimit = gLinkSessionKind != 0;
    const u8 *indexCursor = gPartQuadBarTextureSourceIndices;
    const u8 *indexEnd = gPartQuadBarTextureSourceIndices + 56;
    u32 rowLimit = hasSmallLimit != 0 ? 0x44 : 0x8e;
    do {
        if (*indexCursor < rowLimit) {
            AcquireHeapFileInActiveSlots(gTextureSourceTable[*indexCursor].mFileId, 0);
        }
        indexCursor++;
    } while (indexCursor < indexEnd);
}

BOOL TryFillPartQuadBarTextureParams(TextureParams *textureParams) {
    const u8 *indexCursor = gPartQuadBarTextureSourceIndices;
    NNSG3dResTex *texture;
    const TextureSource *row;
    u32 rowLimit = IsLinkSessionActive() ? 0x44 : 0x8e;
    do {
        if (*indexCursor < rowLimit) {
            row = &gTextureSourceTable[*indexCursor];
            texture = NNS_G3dGetTex(FindSlotFileData(row->mFileId));
            if (TryReadTextureImageParam(texture, row->mTextureIndex, &textureParams->mTexImageParam) == 0) {
                return FALSE;
            }
            if (TryReadTexturePaletteBase(texture, 0, &textureParams->mTexPlttBase) == 0) {
                return FALSE;
            }
            textureParams->mTexPlttBase = textureParams->mTexPlttBase + row->mPlttBaseOffset;
        }
        indexCursor++;
        textureParams++;
    } while (indexCursor < gPartQuadBarTextureSourceIndices + 56);
    return TRUE;
}

static inline PartQuadBarFn DrawSingleHorizontalPtr() {  // PORT: by value, was a reference to a temporary
    return &PartQuadBar::DrawSingleHorizontal;
}

static inline PartQuadBarFn DrawSingleVerticalPtr() {  // PORT: by value, was a reference to a temporary
    return &PartQuadBar::DrawSingleVertical;
}

static inline PartQuadBarFn DrawDoubleVerticalPtr() {  // PORT: by value, was a reference to a temporary
    return &PartQuadBar::DrawDoubleVertical;
}

static inline PartQuadBarFn DrawDoubleHorizontalPtr() {  // PORT: by value, was a reference to a temporary
    return &PartQuadBar::DrawDoubleHorizontal;
}

void PartQuadBar::SetupLengthAndParts(s32 length, u32 setIndex, u32 shapeBits, u32 firstPartKind, u32 lastPartKind,
                                      u32 reversed) {
    u32 horizontalBit = shapeBits & 1;
    u32 singleBit;
    mLength = length;
    if (setIndex >= 3) {
        setIndex = 0;
    }
    mShapeBits = shapeBits & 3;
    mReversed = reversed;
    singleBit = shapeBits & 2;
    if (firstPartKind >= 3) {
        firstPartKind = 1;
    }
    if (lastPartKind >= 3) {
        lastPartKind = 1;
    }
    if (horizontalBit != 0) {
        if (firstPartKind == 2) {
            firstPartKind = 1;
        }
        if (lastPartKind == 2) {
            lastPartKind = 1;
        }
    }
    mFirstPartKind = firstPartKind;
    mLastPartKind = lastPartKind;
    SetupPartTextureParams(setIndex, singleBit, horizontalBit, firstPartKind, lastPartKind);
    if (singleBit != 0) {
        if (horizontalBit != 0) {
            mDrawFunc = DrawSingleHorizontalPtr();
        } else {
            mDrawFunc = DrawSingleVerticalPtr();
        }
    } else if (horizontalBit != 0) {
        mDrawFunc = DrawDoubleHorizontalPtr();
    } else {
        mDrawFunc = DrawDoubleVerticalPtr();
    }
}
