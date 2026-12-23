#include "itcm/tile_contact_itcm.h"
#include "ov000/tile_contact.h"
#include "types.h"
#include "ov000/tile_contact_find.h"
#include "main/line_attachment.h"
#include "main/plane_vector.h"
#include "main/file_slot.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "parent_start_and_heap_forwarding.h"
#include "ov000/common.h"
#include "ov000/tile_map_view_ov000.h"
#include "main/frame_counter.h"
#include "ov010/common.h"
#include "main/second_startup_screen.h"
#include "main/common.h"
#include "registers.h"
#include "main/display_and_geometry_init.h"
#include "dma_copy_fill_wait.h"
#include "dma_busy_and_transfer_wait.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "main/save_blocks.h"
#include "main/smoothed_value.h"
#include "neighbor_slope_rules.h"
#include "slope_profiles_and_origins.h"
#include "ov000/tile_contact_tile_pairs.h"
#include "main/view_bounds_checks.h"
#include "main/slot_players.h"
#include "main/line_rider.h"
#include "main/sound_ids.h"

static inline void RunTileRankFunction(u8 *objectBytes, const MemberFunctionPointer *entry) {
    u8 *adjustedObject;
    void (*handler)(void *);

    adjustedObject = objectBytes + (entry->mThisOffsetAndVirtualFlag >> 1);
    if (entry->mThisOffsetAndVirtualFlag & 1) {
        handler = *(void (**)(void *))(*(u8 **) adjustedObject + entry->mFunctionOrVirtualOffset);
    } else {
        handler = (void (*)(void *)) entry->mFunctionOrVirtualOffset;
    }
    handler(adjustedObject);
}

u32 TileMapView::ProbeTilePointShape(TilePointRecord *pointRecord) {
    s32 currentSlot;
    s32 pointX;
    s32 attributePageIndex;
    u16 attributeValue;
    u16 testMask;
    u16 shapeIndex;
    u16 tableIndex;
    u16 rowInTile;

    currentSlot = gCurrentSlot;
    pointRecord->mAttributeValue = 0;
    pointRecord->mAttributePageIndex = 0;
    pointX = pointRecord->mPointX;
    if (pointX < pointRecord->mLeft || pointX >= pointRecord->mRight || pointRecord->mPointY < pointRecord->mTop ||
        pointRecord->mPointY >= pointRecord->mBottom) {
        return 1;
    }
    attributePageIndex = GetAttributePageIndex(pointX, pointRecord->mPointY);
    pointRecord->mAttributePageIndex = attributePageIndex;
    if (attributePageIndex == 1) {
        return 1;
    }
    if (attributePageIndex == 0) {
        return 0;
    }
    u16 attributeIndex = ((pointRecord->mPointX >> 4) & 15) + (pointRecord->mPointY & 0xf0);
    attributeValue = gAttributePages[attributePageIndex][attributeIndex];
    pointRecord->mAttributeValue = attributeValue;
    testMask = pointRecord->mTestMask;
    if ((testMask & TILE_POINT_RECORD_TEST_BOUND_MASK & attributeValue) == 0) {
        return 0;
    }
    if (testMask & TILE_ATTRIBUTE_FLAG_BOUND_GATED) {
        if ((testMask & TILE_ATTRIBUTE_FLAG_BOUND_GATED & attributeValue) == 0) {
            return 0;
        }
    }
    if (attributeValue & TILE_ATTRIBUTE_FLAG_BOUND_GATED) {
        if ((testMask & TILE_POINT_RECORD_VERTICAL_BOUND_MASK & mBoundFlags[currentSlot]) == 0) {
            return 0;
        }
    }
    shapeIndex = attributeValue & 0x7f;
    tableIndex = shapeIndex << 4;
    rowInTile = pointRecord->mPointY & 15;
    tableIndex += rowInTile;
    return (gTileShapeRowMasks[tableIndex] & gColumnBitMasks[pointRecord->mPointX & 15]) != 0;
}

void TileMapView::StepPointWhileProbeZeroThenOne(TilePointRecord *pointRecord, s32 stepXWhileZero, s32 stepXWhileOne,
                                                 s32 stepYWhileZero, s32 stepYWhileOne) {
    while (ProbeTilePointShape(pointRecord) == 0) {
        pointRecord->mPointX += stepXWhileZero;
        pointRecord->mPointY += stepYWhileZero;
    }
    if (ProbeTilePointShape(pointRecord) != 1) {
        return;
    }
    do {
        pointRecord->mPointX += stepXWhileOne;
        pointRecord->mPointY += stepYWhileOne;
    } while (ProbeTilePointShape(pointRecord) == 1);
}

void TileMapView::StopOrResetDmaChannels() {
    u16 currentSlot;

    currentSlot = gCurrentSlot;
    if (gLineScrollBufferIndex == 0) {
        if (gBg1LineScrollKinds[currentSlot] != 0) {
            if (MI_IsDmaBusy(2) == 1) {
                MI_StopDma(2);
            }
        }
        if (gBg3LineScrollKinds[currentSlot] != 0) {
            if (MI_IsDmaBusy(1) == 1) {
                MI_StopDma(1);
            }
        }
    } else {
        if (gBg1LineScrollKinds[currentSlot] != 0) {
            MI_StopDma(2);
            WaitAndStartDmaTransfer(
                2, gLineScrollBufferIndex == 1 ? gSecondBg1LineScrollBuffer : gFirstBg1LineScrollBuffer,
                (void *) &reg_G2_BG1OFS, 2);
        }
        if (gBg3LineScrollKinds[currentSlot] != 0) {
            MI_StopDma(1);
            WaitAndStartDmaTransfer(
                1, gLineScrollBufferIndex == 1 ? gSecondBg3LineScrollBuffer : gFirstBg3LineScrollBuffer,
                (void *) HW_PTR(0x04000038), 4);
        }
    }
}

u32 TileContact::RefreshTopContactFlags(u32 canRetryNeighbors) {
    u32 contactFlags;
    u32 probeFlags;
    s32 deferCode;
    u32 deferredFlags;
    u32 foundTopContacts;

    mPrevBestTileRank = mBestTileRank;
    mBestTileRank = TILE_CONTACT_RANK_UNRANKED;
    contactFlags = 0;
    mBestTileValue = 0;
    mDamageFlags &= ~1;
    deferCode = 0;
    mSlopeAngle = 0;
    mAttachedTo[0] = NULL;
    mTopTileValue = 0;
    mSlopeSideChangeFlags &= ~1;
    if (mTopBounds != NULL) {
        probeFlags = mTopBounds->mFlags;
        if (gIsTileProbeBitsMasked != 0) {
            probeFlags &= ~0x1800;
        }
        if (mPrevBestTileRank != TILE_CONTACT_RANK_SINK_DRIFT) {
            deferredFlags = mDeferredContactFlags;
            if (deferredFlags & 0x200) {
                probeFlags |= 0x20000000;
                deferCode = 2;
            } else if (mVelocity->y > 0) {
                probeFlags |= 0x40000000;
                deferCode = 1;
            } else if (deferredFlags & 0x100) {
                probeFlags |= 0x40000000;
                deferCode = 1;
            }
            mUnk_88 = 0;
        } else if (mVelocity->y > 0) {
            probeFlags |= 0x40000000;
            mUnk_88 = (0x10000 - mPosition->y) & 0xffff;
            deferCode = 1;
        }
        if (mDeferredContactFlags & 0x80) {
            probeFlags &= ~0x60000000;
        }
        contactFlags = SnapToTopSlope(probeFlags, canRetryNeighbors);
        if (contactFlags & 0x300) {
            if (!(contactFlags & 0x40000000)) {
                deferCode = 0;
            }
        }
        if (!(contactFlags & 0x08000300)) {
            mSlopeIndex = TILE_CONTACT_SLOPE_INDEX_FLAT;
            mUphillKind = TILE_CONTACT_UPHILL_KIND_NO_SLOPE;
            deferCode &= ~2;
            switch (mTopBounds->mFlags & TILE_BOUNDS_RECORD_FLAG_SPAN) {
                case 0:
                    contactFlags = ProbeTopTilePoint(mTopBounds, probeFlags);
                    break;
                case TILE_BOUNDS_RECORD_FLAG_SPAN:
                    contactFlags = ProbeTopTileSpan(mTopBounds, probeFlags);
                    break;
            }
            if (!(probeFlags & 0x200)) {
                foundTopContacts = (this->*gFindTopContactsFunc)(probeFlags, 0);
                if (foundTopContacts != 0) {
                    contactFlags = (contactFlags & ~TILE_CONTACT_TOP_MASK) | foundTopContacts;
                }
            }
        }
    }
    if (mDamageFlags & TILE_CONTACT_DAMAGE_FLAG_CLEARS_DAMAGE) {
        mDamageFlags &= ~(TILE_CONTACT_DAMAGE_FLAG_CLEARS_DAMAGE | TILE_CONTACT_DAMAGE_FLAG_TOP);
    }
    if (!(contactFlags & 0x40000000)) {
        if (mVelocity->y <= 0) {
            deferCode = 0;
        }
    }
    if (contactFlags & 0x80) {
        deferCode = 0;
        mDeferredContactFlags |= 0x80;
    } else if (mDeferredContactFlags & 0x80) {
        deferCode = 0;
        if (!(contactFlags & TILE_CONTACT_TOP_MASK)) {
            mDeferredContactFlags &= ~0x80;
        }
    }
    mContactFlags &= 0xe7ffe0bf;
    mDeferredContactFlags &= 0xe7ffe0bf;
    contactFlags &= 0x3fffff7f;
    if (deferCode != 0) {
        mDeferredContactFlags |= contactFlags;
        contactFlags = 0;
    } else {
        mContactFlags |= contactFlags;
    }
    mMoveDirectionIndex = 0;
    if (mVelocity->x < 0) {
        mMoveDirectionIndex = 1;
    }
    mSurfaceVelocity.x = 0;
    mSurfaceVelocity.y = 0;
    mSurfaceVelocity.z = 0;
    RunTileRankFunction((u8 *) this, (const MemberFunctionPointer *) &gTileRankFunctions[mBestTileRank]);
    return contactFlags;
}

u32 TileContact::ProbeTopTilePoint(const TileBoundsRecord *bounds, u32 requestFlags) {
    u32 result;
    TileStrikeRecord pending;

    result = ProbeTopTile(bounds->mFirst, bounds->mSecond, requestFlags) & ~0x80000000;
    gLastTileBlockRow = 0xffff;
    gLastTileBlockColumn = 0xffff;
    pending.mStrikeTileBits = 0;
    result |= ProbeTopBumpTile(bounds->mFirst, bounds->mSecond, requestFlags, &pending);
    if (pending.mStrikeTileBits != 0 && (pending.mStrikeTileBits & TILE_VALUE_STRIKE_BLOCK)) {
        ResolveTileStrike(pending.mStrikePosX, pending.mStrikePosY, pending.mStrikeTileBits & TILE_STRIKE_RESOLVE_MASK,
                          0, 3, 0, mOwnerSlot, GetOwnerGroup());
    }
    return result;
}

u32 TileContact::ProbeTopTileSpan(const TileBoundsRecord *bounds, u32 requestFlags) {
    u32 result;
    s32 spanCursor;
    s32 spanEnd;
    s32 firstEndpoint;
    s32 probeOffset;
    s32 offsetY;
    TileStrikeRecord pending;
    spanEnd = bounds->mSecond;
    firstEndpoint = bounds->mFirst;
    result = 0;
    if (firstEndpoint < spanEnd) {
        spanCursor = firstEndpoint;
    } else {
        spanCursor = spanEnd;
        spanEnd = firstEndpoint;
    }
    probeOffset = spanCursor;
    offsetY = bounds->mThirdValues[0];
    while (probeOffset < spanEnd) {
        result |= ProbeTopTile(probeOffset, offsetY, requestFlags);
        probeOffset += 0x10000;
    }
    result |= ProbeTopTile(spanEnd, offsetY, requestFlags);
    gLastTileBlockRow = 0xffff;
    gLastTileBlockColumn = 0xffff;
    offsetY = bounds->mThirdValues[0];
    if (result & 0x80000000) {
        spanCursor -= 0x1000;
        spanEnd += 0x1000;
        result &= ~0x80000000;
    }
    pending.mStrikeTileBits = 0;
    while (spanCursor < spanEnd) {
        result |= ProbeTopBumpTile(spanCursor, offsetY, requestFlags, &pending);
        spanCursor += 0x10000;
    }
    result |= ProbeTopBumpTile(spanEnd, offsetY, requestFlags, &pending);
    if (pending.mStrikeTileBits != 0 && pending.mStrikeTileBits & TILE_VALUE_STRIKE_BLOCK) {
        ResolveTileStrike(pending.mStrikePosX, pending.mStrikePosY, pending.mStrikeTileBits & TILE_STRIKE_RESOLVE_MASK,
                          0, 3, 0, mOwnerSlot, GetOwnerGroup());
    }
    return result;
}

u32 TileContact::ProbeTopTile(s32 offsetX, s32 offsetY, u32 requestFlags) {
    s32 positionY;
    s32 probeY;
    s32 passesTileTest;
    s32 yMask;
    Vector *position;
    u16 tileX;
    u16 tileY;
    u32 tileValue;
    u32 result;
    s32 cellNegY;
    s32 cellX;
    s32 cellY;
    u32 tileTestMask;
    s32 tableKind;
    s32 maskedTileBits;
    s32 prevPosY;
    s32 deltaLimit;
    s32 snappedPosY;
    s32 snapDeltaY;
    s32 isBlockFlagAllowed;

    position = mPosition;
    positionY = position->y;
    probeY = -(positionY + offsetY);
    tileX = (position->x + offsetX) >> 12;
    tileY = probeY >> 12;
    tileValue = GetTileValueAt(tileX, tileY);
    if (tileValue == 0x100007) {
        return 0;
    }
    if (mTopTileValue == 0) {
        mTopTileValue = tileValue;
    }
    result = 0;
    passesTileTest = 0;
    cellNegY = (tileY & 0xfff0) << 12;
    cellX = (tileX & 0xfff0) << 12;
    cellY = -cellNegY;
    tileTestMask = 0x88990000;
    if (requestFlags & 0x4000) {
        tileTestMask |= 0x400;
    }
    if (requestFlags & 0x400) {
        tileTestMask |= 0x400000;
    }
    Vector cellCenter(cellX + 0x8000, cellY - 0x8000, 0);
    if (tileValue >= 0x28 && tileValue < 0x2b) {
        if (requestFlags & 0x200000) {
            gTileMapView->QueueTileWriteWithTimer(tileValue, tileX, tileY);
        }
    } else if (tileValue & TILE_VALUE_COIN) {
        if (requestFlags & 0x100000) {
            CollectCoinTile(tileX, tileY, tileValue, &cellCenter);
        }
    } else if ((requestFlags & 0x02002000) == 0x02002000 && (tileValue & 0x1c0000) && !(tileValue & 0x20000000)) {
        tableKind = 1;
        if (tileValue & TILE_VALUE_STRIKE_BLOCK) {
            tableKind = 0;
        }
        if (tileValue & TILE_VALUE_STRIKE_USES_BREAK_TABLE) {
            tableKind = 2;
        }
        WriteTileAndBreakBlock(cellX, cellY, tileValue & 0xff, tableKind, 3, mOwnerSlot, GetOwnerGroup());
        if (GetOwnerGroup() == 1) {
            AddGaugeValueClamped(mOwnerSlot, 10);
        }
        if (requestFlags & 0x4000000) {
            StartSoundId(SE_PLY_STAR_ATTACK, &cellCenter);
        }
        result |= 0x10000000;
        if (!(requestFlags & 0x10000000)) {
            result |= 0x100;
        }
    } else if ((requestFlags & 0x02002000) == 0x02002000 && (requestFlags & 0x1800) &&
               IsTileRunKind(tileValue, tileX, tileY) != 0 &&
               CreateTileRun(tileValue, tileX, tileY, 2, mOwnerSlot) != -1) {
    } else {
        if ((tileValue & 0x10000000) && ((tileValue & 4) || (tileValue & 3) == 2)) {
            mDamageFlags |= TILE_CONTACT_DAMAGE_FLAG_TOP;
            if (mDamageKind < (s8) (tileValue & 0xff)) {
                mDamageKind = tileValue & 0xff;
            }
        } else if (tileValue & tileTestMask) {
            mDamageFlags |= TILE_CONTACT_DAMAGE_FLAG_CLEARS_DAMAGE;
        }
        if ((tileValue & (tileTestMask & 0x7ffffbff)) != 0 ||
            ((tileValue & tileTestMask) != 0 && (tileValue & 0x200000) == 0)) {
            if (tileValue & 0x140000) {
                result |= 0x80000000;
            }
            isBlockFlagAllowed = DoesRequestAllowTile(tileValue, requestFlags);
            if (isBlockFlagAllowed != 0 && (requestFlags & 0x10000000)) {
                return 0;
            }
            if (tileValue & 0x8000000) {
                if ((tileValue & 0xf) & (1 << (((tileX & 8) >> 3) + ((tileY & 8) >> 2)))) {
                    passesTileTest = 1;
                    yMask = 0x7000;
                }
            } else {
                yMask = 0xf000;
                passesTileTest = 1;
            }
            maskedTileBits = tileValue & 0x80000400;
            if (maskedTileBits != 0 && (tileValue & 0xf000) != 0x3000) {
                prevPosY = mPrevPos.mY;
                if (prevPosY != 0) {
                    if (-prevPosY > cellNegY) {
                        passesTileTest = 0;
                    }
                } else if (mOwner != NULL) {
                    if (-mOwner->mPrevPos.y > cellNegY) {
                        passesTileTest = 0;
                    }
                }
            }
            if (passesTileTest != 0) {
                if (maskedTileBits != 0) {
                    result |= 0x40000000;
                } else {
                    requestFlags &= ~0x40000000;
                }
                if (TryStoreBestTileSevenAsZero(tileValue) != 0 &&
                    (requestFlags & TILE_BOUNDS_RECORD_FLAGS_BOTH_HIGH_BITS) == 0) {
                    snappedPosY = -positionY & -0x1000;
                    snapDeltaY = -(probeY & yMask);
                    if (mPosDelta.mY != 0) {
                        deltaLimit = mPosDelta.mY - 0x1000;
                        if (deltaLimit > -0x2000) {
                            deltaLimit = -0x2000;
                        }
                        if (snapDeltaY < deltaLimit) {
                            snapDeltaY = deltaLimit;
                        }
                        if (snapDeltaY > 0) {
                            snapDeltaY = 0;
                        }
                    }
                    mPosition->y = -(snappedPosY + snapDeltaY);
                }
                result |= 0x100;
            }
        }
    }
    return result;
}

u32 TileContact::ProbeTopBumpTile(s32 offsetX, s32 offsetY, u32 requestFlags, TileStrikeRecord *pending) {
    Vector *position;
    s32 probeY;
    u16 tileY;
    u16 tileX;
    u32 tileValue;
    u32 result;
    s32 cellNegY;
    s32 cellX;
    s32 cellY;
    s32 isBlockFlagAllowed;

    position = mPosition;
    probeY = -(position->y + offsetY);
    tileX = (position->x + offsetX) >> 12;
    tileY = probeY >> 12;
    tileValue = GetTileValueAt(tileX, tileY);
    cellNegY = (tileY & 0xfff0) << 12;
    cellX = (tileX & 0xfff0) << 12;
    cellY = -cellNegY;
    result = 0;
    if (TrySetTileBlock(tileX, tileY) != 0) {
        Vector tilePosition(tileX << 12, -(tileY << 12), 0);
        if ((tileValue & 0x200) && !(requestFlags & 0x40000000)) {
            if (requestFlags & 0x800000) {
                CreateFallingBlockOrPlatform(cellX, cellY, tileValue & 0xff);
            }
        } else if ((tileValue & TILE_VALUE_STRIKE_BLOCK) && !(tileValue & 0x20000000)) {
            if (requestFlags & 0x400000) {
                ResolveTileStrike(cellX, cellY, tileValue & 0x3f, 0, 3, 0, mOwnerSlot, GetOwnerGroup());
                result |= 0x80000000;
            }
        } else if (tileValue & TILE_VALUE_STRIKE_ALLOWED) {
            isBlockFlagAllowed = DoesRequestAllowTile(tileValue, requestFlags);
            if (isBlockFlagAllowed != 0) {
                if (ResolveTileStrike(cellX, cellY, tileValue & 0xff, 1, 3, 0, mOwnerSlot, GetOwnerGroup()) != 0) {
                    result |= 0x80000000;
                } else if (requestFlags & 0x4000000) {
                    StartSoundId(SE_PLY_STAR_ATTACK, &tilePosition);
                }
                if (tileValue == 0x100003) {
                    result |= 0x1000000;
                }
                result |= 0x10000000;
            } else if (requestFlags & 0x1000000) {
                ResolveTileStrike(cellX, cellY, tileValue & 0xff, 1, 3, 1, mOwnerSlot, GetOwnerGroup());
                result |= 0x80000000;
            }
        }
    }
    if (pending != NULL && pending->mStrikeTileBits != 0) {
        if (pending->mStrikeTileBits & TILE_VALUE_STRIKE_BLOCK) {
            ResolveTileStrike(pending->mStrikePosX, pending->mStrikePosY,
                              pending->mStrikeTileBits & TILE_STRIKE_RESOLVE_MASK, 0, 3, 0, mOwnerSlot,
                              GetOwnerGroup());
        }
        pending->mStrikeTileBits = 0;
    }
    return result;
}

u32 ApplyNeighborSlopeRule(u32 tileValue, s32 positionInTile, u32 ruleIndex, u32 sideIndex) {
    u32 isOnRuleSide;

    isOnRuleSide = 0;
    if (sideIndex != 0) {
        if (positionInTile < gNeighborSlopeRules[ruleIndex][sideIndex].mSplitPosX) {
            isOnRuleSide = 1;
        }
    } else {
        if (positionInTile >= gNeighborSlopeRules[ruleIndex][sideIndex].mSplitPosX) {
            isOnRuleSide = 1;
        }
    }
    if (isOnRuleSide != 0 && (tileValue & 0x200000)) {
        if ((tileValue & 0xff) == gNeighborSlopeRules[ruleIndex][sideIndex].mMatchShape) {
            return (tileValue & ~0xff) | gNeighborSlopeRules[ruleIndex][sideIndex].mReplacementShape;
        }
    }
    return 0;
}

u32 TileContact::SnapToTopSlope(u32 requestFlags, s32 canRetryNeighbors) {
    u32 neighborTile;
    u32 z;
    s32 slopeShape;
    u32 resultBits;
    s32 passCount;
    s32 hasPendingProbe;
    s32 isVelocityXNegative;
    s32 slopeSideBefore;
    s32 slopeIndexBefore;
    s32 savedY;
    u16 columnToStore;
    u16 rowToStore;
    s32 passIndex;
    u16 neighborColumn;
    u16 tileRow;
    s32 surfaceDepth;
    s32 workY;
    s32 posX;
    u16 tileColumn;
    u16 workRow;
    s32 isSlopeSideSame;
    s32 subTileX;
    u32 tileValue;
    Vector *position;
    u16 x;
    s32 aboveY;
    s32 ruleIndex;
    s32 isLeftNeighbor;
    s32 slopeSnapSkipBits;
    s32 surfaceY;

    position = mPosition;
    workY = -position->y;
    posX = position->x;
    resultBits = 0;
    hasPendingProbe = 0;
    isVelocityXNegative = 0;
    passCount = 1;
    if (mVelocity->x < 0) {
        isVelocityXNegative = 1;
    }
    slopeSideBefore = GetSlopeSide();
    slopeIndexBefore = mSlopeIndex;
    isSlopeSideSame = 1;
    tileColumn = (posX & ~0xffff) >> 12;
    tileRow = (workY & ~0xffff) >> 12;
    workRow = tileRow;
    tileValue = GetTileValueAt(tileColumn, workRow);
    if (tileValue != 0x80000000 && tileValue != 0x10000) {
        if (tileColumn != mSlopeTileColumn || tileRow != mSlopeTileRow) {
            mUnk_b5 = mUnk_b4;
            mUnk_b4 = 0;
            if (tileRow > mSlopeTileRow) {
                if (gSlopeSideByShape[slopeIndexBefore] != gSlopeSideByShape[tileValue & 0xff]) {
                    isSlopeSideSame = 0;
                }
            }
        }
        if ((tileValue & 0xf000) == 0xd000) {
            mUnk_b4 = 1;
        }
        if (isSlopeSideSame != 0 && mVelocity->y <= 0 && mHadSlopeContact != 0) {
            passCount = 2;
            hasPendingProbe = 1;
            workY = (workY & 0xffff0000) + 0xffff;
        }
        savedY = workY;
        columnToStore = tileColumn;
        rowToStore = tileRow;
        subTileX = posX & 0xf000;
    again:
        for (passIndex = 0; passIndex < passCount; passIndex++) {
            if (mUnk_b5 != 0) {
                if (GetTileValueAt(tileColumn, workRow - 16) & 0x200000) {
                    tileValue = 0x20000a;
                }
            }
            if (tileValue & 0x200000) {
                if ((tileValue & 0x002000ff) == 0x0020000a) {
                    aboveY = (workY & 0xffff0000) - 1;
                    x = (aboveY & ~0xffff) >> 12;
                    z = GetTileValueAt(tileColumn, x);
                    if (z & 0x200000) {
                        tileValue = z;
                        workY = aboveY;
                        workRow = x;
                        rowToStore = x;
                    }
                }
                slopeShape = tileValue & 0xff;
                surfaceDepth =
                    gTopSlopeProfiles[slopeShape].mLeftDepth +
                    (s32) (((s64) (posX & 0xffff) * gTopSlopeProfiles[slopeShape].mDepthSlope + 0x800) >> 12);
                if ((workY & 0xffff) >= surfaceDepth - 1) {
                    slopeSnapSkipBits = GetSlopeSnapSkipBits(tileValue, requestFlags);
                    if (slopeSnapSkipBits != 0) {
                        resultBits = slopeSnapSkipBits & 0x8000000;
                        goto done;
                    }
                    resultBits = 0x200;
                    if (tileValue & 0x80000000) {
                        resultBits |= 0x40000000;
                    } else {
                        requestFlags &= ~0x60000000;
                    }
                    if (requestFlags & 0x20000000) {
                        if (mOwner != NULL && mVelocity->y > 0) {
                            PlaneVector ownerOffset = ComputeRotatedPair(
                                mOwner->mPrevPos.x - (gSlopeOrigins[slopeShape].mOffsetX + (tileColumn << 12)),
                                mOwner->mPrevPos.y - (gSlopeOrigins[slopeShape].mOffsetY + (-workRow << 12)),
                                -gSlopeAnglesByShape[slopeShape].mAngle);
                            if (ownerOffset.mY > -0x1000) {
                                mVelocity->y = -128;
                                requestFlags &= ~0x20000000;
                                resultBits |= 0x80;
                            }
                        }
                    }
                    if (!(requestFlags & 0xe0000000)) {
                        surfaceY = (workY & 0xffff0000) + surfaceDepth;
                        if (surfaceY + mPosition->y > 0xc000) {
                            goto done;
                        }
                        mPosition->y = -surfaceY;
                        mSlopeIndex = slopeShape;
                        if (slopeShape == TILE_CONTACT_SLOPE_INDEX_FLAT) {
                            mUphillKind = TILE_CONTACT_UPHILL_KIND_NO_SLOPE;
                        } else {
                            mUphillKind = IsUphillToward(isVelocityXNegative);
                        }
                    } else {
                        mSlopeIndex = TILE_CONTACT_SLOPE_INDEX_FLAT;
                        mUphillKind = TILE_CONTACT_UPHILL_KIND_NO_SLOPE;
                    }
                    TryStoreBestTile(tileValue);
                    if (slopeIndexBefore != TILE_CONTACT_SLOPE_INDEX_FLAT) {
                        if (GetSlopeSide() != slopeSideBefore) {
                            mSlopeSideChangeFlags |= 1;
                        }
                    }
                    if (mBestTileRank == 6) {
                        mVelocity->y = 0;
                    }
                    mHadSlopeContact = 1;
                    goto fin;
                }
            }
            if (tileValue & 0x88990000) {
                break;
            }
            if (hasPendingProbe != 0) {
                hasPendingProbe = 0;
                workY += 0x4000;
                workRow = (workY & ~0xffff) >> 12;
                rowToStore = workRow;
                tileValue = GetTileValueAt(tileColumn, workRow);
            }
        }
        if (canRetryNeighbors != 0) {
            canRetryNeighbors = 0;
            isLeftNeighbor = 0;
            workRow = tileRow;
            workY = savedY;
            neighborColumn = tileColumn + 16;
            if (subTileX < 0x8000) {
                neighborColumn = tileColumn - 16;
                isLeftNeighbor = 1;
            }
            neighborTile = GetTileValueAt(neighborColumn, tileRow);
            for (ruleIndex = 0; ruleIndex < 4; ruleIndex++) {
                tileValue = ApplyNeighborSlopeRule(neighborTile, subTileX, ruleIndex, isLeftNeighbor);
                if (tileValue != 0) {
                    goto again;
                }
            }
            tileValue = GetTileValueAt(neighborColumn, tileRow - 16);
            for (; ruleIndex < 8; ruleIndex++) {
                z = ApplyNeighborSlopeRule(tileValue, subTileX, ruleIndex, isLeftNeighbor);
                if (z != 0) {
                    tileValue = z;
                    goto again;
                }
            }
        }
    done:
        mHadSlopeContact = 0;
    }
fin:
    mSlopeTileColumn = columnToStore;
    mSlopeTileRow = rowToStore;
    if (resultBits & 0x200) {
        if (mTopTileValue == 0) {
            mTopTileValue = tileValue;
        }
    }
    return resultBits;
}

u32 TileContact::RefreshSideContactFlags(s32 *velocityPtr, u32 extraFlags) {
    u32 result;
    u32 requestFlags;
    s32 side;
    u32 resultPart;
    s32 velocityX;
    s32 clearedBits;
    mDamageFlags &= ~0xc;
    mUnk_a8 &= ~2;
    result = 0;
    mAttachedTo[2] = NULL;
    if (velocityPtr != NULL) {
        velocityX = *velocityPtr;
    } else {
        velocityX = mVelocity->x;
    }
    if (velocityX < 0) {
        side = 1;
    } else {
        side = 0;
    }
    if (mSideBounds != NULL) {
        requestFlags = mSideBounds->mFlags | extraFlags;
        if (gIsTileProbeBitsMasked != 0) {
            requestFlags &= ~0x1800;
        }
        *(mSideTileRanks + side + 2) = mSideTileRanks[side];
        mSideTileRanks[side] = 0x10;
        mSideTileValues[side] = 0;
        switch (requestFlags & 1) {
            case 0:
                result = ProbeSideTilePoint(mSideBounds, side, requestFlags);
                break;

            case 1:
                result = ProbeSideTileSpan(mSideBounds, side, requestFlags);
                break;
        }

        if ((requestFlags & 0x200) == 0) {
            resultPart = (this->*gFindSideContactsFunc)(requestFlags, side, 0);
            if (resultPart != 0) {
                clearedBits = result & ~(0x15 << side);
                result = clearedBits | resultPart;
            }
        }
    }
    if (mDamageFlags & TILE_CONTACT_DAMAGE_FLAG_CLEARS_DAMAGE) {
        mDamageFlags &= ~0x8c;
    }
    mContactFlags &= ~(TILE_CONTACT_SIDE_RIGHT_MASK << side);
    mContactFlags |= result & ~0x80000000;
    return result & ~0x80000000;
}

u32 TileContact::ProbeSideTilePoint(const TileBoundsRecord *bounds, u32 side, u32 requestFlags) {
    u32 result;
    s32 column;

    column = bounds->mFirst;
    if (side == 1) {
        column = -0x1000 - column;
    }
    result = ProbeSideTile(column, bounds->mSecond, requestFlags, side, side);
    if (result & 0xc) {
        result |= 0x10 << side;
    }
    return result;
}

u32 TileContact::ProbeSideTileSpan(const TileBoundsRecord *bounds, u32 side, u32 requestFlags) {
    s32 column;
    u32 result;
    s32 rowStart;
    s32 rowEnd;
    s32 sampleCount;
    u32 fullCount;
    u32 sampleResult;
    rowEnd = bounds->mSecond;
    column = bounds->mFirst;
    if (column < rowEnd) {
        rowStart = column;
    } else {
        rowStart = rowEnd;
        rowEnd = column;
    }
    result = 0;
    column = bounds->mThirdValues[0];
    fullCount = (sampleCount = result);
    if (side == 1) {
        column = -0x1000 - column;
    }
    while (rowStart < rowEnd) {
        sampleResult = ProbeSideTile(column, rowStart, requestFlags, side, side);
        result |= sampleResult;
        if (sampleResult & 0xc) {
            fullCount++;
        }
        rowStart += 0x10000;
        sampleCount++;
    }
    sampleResult = ProbeSideTile(column, rowEnd, requestFlags, side, side);
    result |= sampleResult;
    if (sampleResult & 0xc) {
        fullCount++;
    }
    if (sampleCount + 1 == fullCount) {
        result |= 0x10 << side;
    }
    return result;
}

u32 TileContact::ProbeSideTile(s32 columnOffset, s32 rowOffset, u32 requestFlags, u32 side, u32 wallSide) {
    u32 pushed;
    s32 sampleColumn;
    u16 tileColumn;
    u16 tileRow;
    s32 tileLeft;
    s32 tileTop;
    u32 solidMask;
    s32 sampleRow;
    Vector *positionPtr;
    u32 resultBits;
    s32 column;
    u32 tileValue;
    u32 sampleColumnMask;
    s32 tableKind;
    s32 isRequestAllowed;
    s32 tileRunResult;
    s32 deltaLimit;
    s32 columnDelta;
    s32 isDamaging;

    positionPtr = mPosition;
    resultBits = 0;
    column = positionPtr->x;
    sampleRow = positionPtr->y + rowOffset;
    sampleColumn = column + columnOffset;
    tileColumn = sampleColumn >> 12;
    tileRow = -sampleRow >> 12;
    tileLeft = (tileColumn & 0xfff0) << 12;
    tileTop = -((tileRow & 0xfff0) << 12);
    pushed = 0;
    tileValue = GetTileValueAt(tileColumn, tileRow);
    solidMask = 0x08990000;
    if (mContactFlags & TILE_CONTACT_FLAG_SLOPE) {
        solidMask &= ~0x800000;
    }
    if (gIsTileProbeBitsMasked != 0) {
        if (tileValue & TILE_VALUE_STRIKE_BLOCK) {
            tileValue &= ~0x10000;
        }
        tileValue &= ~0x1c0000;
    }
    Vector tileCenterPos(tileLeft + 0x8000, tileTop - 0x8000, 0);
    if (tileValue >= 0x28 && tileValue < 0x2b) {
        if (requestFlags & 0x200000) {
            gTileMapView->QueueTileWriteWithTimer(tileValue, tileColumn, tileRow);
        }
    } else if (tileValue & TILE_VALUE_COIN) {
        if (requestFlags & 0x100000) {
            CollectCoinTile(tileColumn, tileRow, tileValue, &tileCenterPos);
        }
    } else if ((requestFlags & 0x2000) && (tileValue & 0x1c0000) && !(tileValue & 0x20000000)) {
        tableKind = 1;
        if (tileValue & TILE_VALUE_STRIKE_BLOCK) {
            tableKind = 0;
        }
        if (tileValue & TILE_VALUE_STRIKE_USES_BREAK_TABLE) {
            tableKind = 2;
        }
        WriteTileAndBreakBlock(tileLeft, tileTop, tileValue & 0xff, tableKind, side & 0xff, mOwnerSlot,
                               GetOwnerGroup());
        if (GetOwnerGroup() == 1) {
            AddGaugeValueClamped(mOwnerSlot, 10);
        }
        if (requestFlags & 0x4000000) {
            StartSoundId(SE_PLY_STAR_ATTACK, &tileCenterPos);
        }
        resultBits |= 0x10000000;
    } else {
        if (tileValue & TILE_VALUE_STRIKE_BLOCK) {
            if (tileValue >= 0x20040030) {
                return 0;
            }
            if (requestFlags & 0x400000) {
                ResolveTileStrike(tileLeft, tileTop, tileValue & 0xff, 0, side & 0xff, 0, mOwnerSlot, GetOwnerGroup());
                resultBits |= 0x80000000;
            }
        }
        if (tileValue & solidMask) {
            isRequestAllowed = DoesRequestAllowTile(tileValue, requestFlags);
            if (isRequestAllowed != 0) {
                if (ResolveTileStrike(tileLeft, tileTop, tileValue & 0xff, 1, side & 0xff, 0, mOwnerSlot,
                                      GetOwnerGroup()) != 0) {
                    resultBits |= 0x80000000;
                }
                if (requestFlags & 0x4000000) {
                    StartSoundId(SE_PLY_STAR_ATTACK, &tileCenterPos);
                }
                if (requestFlags & 0x10000000) {
                    return 0;
                }
                if ((tileValue & 0x100) && (requestFlags & 0x8000000)) {
                    return 0;
                }
            } else if ((tileValue & 0x1000000) && (requestFlags & 0x1800) && !(u8) (mUnk_a8 & 2)) {
                u8 direction = 0;
                if (mVelocity->x < 0) {
                    direction = 1;
                }
                tileRunResult = CreateTileRun(tileValue, tileColumn, tileRow, direction, mOwnerSlot);
                if (tileRunResult >= 0) {
                    mUnk_a8 |= 2;
                    if (tileRunResult == 0) {
                        return 0x200000;
                    }
                }
            }
            if (tileValue & 0x8000000) {
                if ((tileValue & 0xf) & (1 << (((tileColumn & 8) >> 3) + ((tileRow & 8) >> 2)))) {
                    pushed = 1;
                    sampleColumnMask = 0x7000;
                }
            } else {
                sampleColumnMask = 0xf000;
                pushed = 1;
            }
            if (pushed != 0) {
                column &= ~0xfff;
                if (side != 0) {
                    deltaLimit = mPosDelta.mX;
                    columnDelta = sampleColumnMask - (sampleColumnMask & sampleColumn);
                    if (deltaLimit != 0) {
                        deltaLimit = -deltaLimit;
                        if (deltaLimit < 0x2000) {
                            deltaLimit = 0x2000;
                        }
                        if (columnDelta > deltaLimit) {
                            columnDelta = deltaLimit;
                        }
                    }
                } else {
                    deltaLimit = mPosDelta.mX;
                    columnDelta = -(sampleColumn & sampleColumnMask);
                    if (deltaLimit != 0) {
                        deltaLimit = -deltaLimit;
                        if (deltaLimit > -0x2000) {
                            deltaLimit = -0x2000;
                        }
                        if (columnDelta < deltaLimit) {
                            columnDelta = deltaLimit;
                        }
                    }
                    column += 0xfffLL;
                }
                column += columnDelta;
                if (columnDelta != 0 && !(requestFlags & TILE_BOUNDS_RECORD_FLAGS_BOTH_HIGH_BITS)) {
                    mPosition->x = column;
                }
                if (columnDelta != 0) {
                    if (side != 0) {
                        resultBits |= 2;
                    } else {
                        resultBits |= 1;
                    }
                }
                if (side != 0) {
                    resultBits |= 8;
                } else {
                    resultBits |= 4;
                }
                KeepBestSideTile(tileValue, side);
            }
        }
        isDamaging = 0;
        if (tileValue & 0x10000000) {
            if (tileValue & 4) {
                isDamaging = 1;
            } else if (side == wallSide && (tileValue & 3) == wallSide) {
                if ((side == 0 && mPosDelta.mX > 0) || (side == 1 && mPosDelta.mX < 0)) {
                    isDamaging = 1;
                }
            }
        }
        if (isDamaging != 0) {
            if (wallSide != 0) {
                mDamageFlags |= TILE_CONTACT_DAMAGE_FLAG_SIDE_NONZERO;
            } else {
                mDamageFlags |= TILE_CONTACT_DAMAGE_FLAG_SIDE_ZERO;
            }
            if (mDamageKind < (s8) (u8) tileValue) {
                mDamageKind = (u8) tileValue;
            }
        } else if (tileValue & 0x08990000) {
            mDamageFlags |= TILE_CONTACT_DAMAGE_FLAG_CLEARS_DAMAGE;
        }
    }
    return resultBits;
}

void TileContact::KeepBestSideTile(u32 tileValue, u32 side) {
    u32 tileKey;
    u8 rank;

    tileKey = tileValue & 0xf0ff;
    rank = gTileRankByKind[tileKey >> 12];
    if (mSideTileRanks[side] > rank) {
        mSideTileRanks[side] = rank;
        mSideTileValues[side] = tileKey;
    }
}

void RecordAllPairContacts(void) {
    Collider *collider;
    Collider *otherCollider;
    u8 secondCategory;
    u16 categoryBit;
    u16 secondCategoryBit;
    u16 secondCategoryMask;
    u16 categoryMask;
    u16 otherCategoryBit;
    u8 category;
    u8 otherCategory;
    u16 k;
    s32 otherCategoryMask;
    collider = gColliderHead;
    if (collider == NULL) {
        return;
    }
    do {
        category = collider->mParams.mCategory;
        secondCategory = collider->mParams.mSecondCategory;
        otherCollider = collider->mNext;
        categoryBit = 1 << category;
        secondCategoryBit = 1 << secondCategory;
        categoryMask = collider->mParams.mCategoryMask;
        secondCategoryMask = collider->mParams.mSecondCategoryMask;
        while (otherCollider != NULL) {
            if ((u8) (collider->mDisabledBits & COLLIDER_DISABLED_ANY) == 0 &&
                (u8) (otherCollider->mDisabledBits & COLLIDER_DISABLED_ANY) == 0) {
                otherCategory = otherCollider->mParams.mCategory;
                otherCategoryBit = 1 << otherCategory;
                otherCategoryMask = otherCollider->mParams.mCategoryMask;
                if ((categoryMask & otherCategoryBit) != 0 && (otherCategoryMask & categoryBit) != 0) {
                    k = collider->mDepthFilter;
                    if (k == COLLIDER_DEPTH_FILTER_ANY ||
                        otherCollider->mDepthFilter == COLLIDER_DEPTH_FILTER_ANY ||
                        k == otherCollider->mDepthFilter) {
                        if (gOverlapFuncs[(u8) (collider->mShapeKind + (otherCollider->mShapeKind << 2))](
                                collider, otherCollider) != 0) {
                            collider->mContactCategoryBits |= otherCategoryBit;
                            otherCollider->mContactCategoryBits |= categoryBit;
                            if (secondCategory != 0) {
                                if ((otherCollider->mParams.mSecondCategoryMask & secondCategoryBit) != 0) {
                                    otherCollider->mContactSecondCategoryBits =
                                        otherCollider->mContactSecondCategoryBits | secondCategoryBit;
                                } else {
                                    collider->mSecondMismatchBits |= COLLIDER_SECOND_MISMATCH_FIRST_BIT;
                                    otherCollider->mSecondMismatchBits |= COLLIDER_SECOND_MISMATCH_SECOND_BIT;
                                }
                            }
                            if (otherCollider->mParams.mSecondCategory != 0) {
                                k = 1 << otherCollider->mParams.mSecondCategory;
                                if ((secondCategoryMask & k) != 0) {
                                    collider->mContactSecondCategoryBits |= k;
                                } else {
                                    otherCollider->mSecondMismatchBits |= COLLIDER_SECOND_MISMATCH_FIRST_BIT;
                                    collider->mSecondMismatchBits |= COLLIDER_SECOND_MISMATCH_SECOND_BIT;
                                }
                            }
                            if (collider->mParams.mContactCallback != NULL) {
                                collider->mParams.mContactCallback(collider, otherCollider);
                            }
                            if (otherCollider->mParams.mContactCallback != NULL) {
                                otherCollider->mParams.mContactCallback(otherCollider, collider);
                            }
                        }
                    }
                }
            }
            otherCollider = otherCollider->mNext;
        }
        collider = collider->mNext;
    } while (collider != NULL);
}

BOOL TrySetPairOverlap(Collider *first, Collider *second) {
    ColliderParams *firstBox;
    ColliderParams *secondBox;
    WorldObject *secondOwner;
    WorldObject *firstOwner;
    s32 firstColumn;
    s32 firstRow;
    s32 secondColumn;
    s32 secondRow;
    s32 diffColumn;
    s32 diffRow;
    s32 negatedColumn;
    s32 negatedRow;
    s32 extentColumn;
    s32 extentRow;
    s32 halfOverlapColumn;
    s32 halfOverlapRow;

    firstOwner = first->mOwner;
    secondOwner = second->mOwner;
    if (firstOwner == secondOwner) {
        return FALSE;
    }
    firstBox = &first->mParams;
    secondBox = &second->mParams;
    firstColumn = firstBox->mOffsetX + firstOwner->mPos.x;
    firstRow = firstBox->mOffsetY + firstOwner->mPos.y;
    secondColumn = secondBox->mOffsetX + secondOwner->mPos.x;
    secondRow = secondBox->mOffsetY + secondOwner->mPos.y;
    negatedColumn = 0;
    negatedRow = 0;
    diffColumn = firstColumn - secondColumn;
    if (diffColumn < 0) {
        diffColumn = -diffColumn;
        negatedColumn = 1;
    }
    diffRow = firstRow - secondRow;
    if (diffRow < 0) {
        diffRow = -diffRow;
        negatedRow = 1;
    }
    extentColumn = firstBox->mHalfWidth + secondBox->mHalfWidth;
    if (diffColumn - extentColumn < 0) {
        extentRow = firstBox->mHalfHeight + secondBox->mHalfHeight;
        if (diffRow - extentRow < 0) {
            if ((firstBox->mFlags & 1) == 0 && (secondBox->mFlags & 1) == 0) {
                halfOverlapColumn = (extentColumn - diffColumn) / 2;
                halfOverlapRow = (extentRow - diffRow) / 2;
                if (negatedColumn != 0) {
                    halfOverlapColumn = -halfOverlapColumn;
                }
                if (negatedRow != 0) {
                    halfOverlapRow = -halfOverlapRow;
                }
                first->mHalfOverlapColumns[secondBox->mCategory] = halfOverlapColumn;
                second->mHalfOverlapColumns[firstBox->mCategory] = -halfOverlapColumn;
                first->mHalfOverlapRows[secondBox->mCategory] = halfOverlapRow;
                second->mHalfOverlapRows[firstBox->mCategory] = -halfOverlapRow;
                first->mBoxCenter.mX = firstColumn;
                first->mBoxCenter.mY = firstRow;
                second->mBoxCenter.mX = secondColumn;
                second->mBoxCenter.mY = secondRow;
            }
            return TRUE;
        }
    }
    return FALSE;
}

BOOL TrySetPairOverlapWrapped(Collider *first, Collider *second) {
    s32 firstX;
    s32 secondX;
    u32 wrapMask;
    u32 secondUnmaskedX;
    WorldObject *firstOwner;
    firstOwner = first->mOwner;
    if (firstOwner == second->mOwner) {
        return FALSE;
    }
    firstX = first->mParams.mOffsetX + firstOwner->mPos.x & (wrapMask = gWrapMask);
    secondUnmaskedX = second->mParams.mOffsetX + second->mOwner->mPos.x;
    secondX = secondUnmaskedX & wrapMask;
    if (first->TrySetPairOverlapAtX(second, firstX, secondX) != 0) {
        return TRUE;
    }
    if (firstX < secondX) {
        firstX += gWrapMask + 1;
    } else {
        secondX += gWrapMask + 1;
    }
    return first->TrySetPairOverlapAtX(second, firstX, secondX);
}

BOOL Collider::TrySetPairOverlapAtX(Collider *otherCollider, s32 thisColumn, s32 otherColumn) {
    ColliderParams *box;
    ColliderParams *otherBox;
    s32 thisRow;
    s32 otherRow;
    s32 diffColumn;
    s32 diffRow;
    s32 negatedColumn;
    s32 negatedRow;
    s32 extentColumn;
    s32 extentRow;
    s32 halfOverlapColumn;
    s32 halfOverlapRow;

    box = &mParams;
    otherBox = &otherCollider->mParams;
    thisRow = box->mOffsetY + mOwner->mPos.y;
    otherRow = otherBox->mOffsetY + otherCollider->mOwner->mPos.y;
    negatedColumn = 0;
    negatedRow = 0;
    diffColumn = thisColumn - otherColumn;
    if (diffColumn < 0) {
        diffColumn = -diffColumn;
        negatedColumn = 1;
    }
    diffRow = thisRow - otherRow;
    if (diffRow < 0) {
        diffRow = -diffRow;
        negatedRow = 1;
    }
    extentColumn = box->mHalfWidth + otherBox->mHalfWidth;
    if (diffColumn - extentColumn < 0) {
        extentRow = box->mHalfHeight + otherBox->mHalfHeight;
        if (diffRow - extentRow < 0) {
            if ((box->mFlags & 1) == 0 && (otherBox->mFlags & 1) == 0) {
                halfOverlapColumn = (extentColumn - diffColumn) / 2;
                halfOverlapRow = (extentRow - diffRow) / 2;
                if (negatedColumn != 0) {
                    halfOverlapColumn = -halfOverlapColumn;
                }
                if (negatedRow != 0) {
                    halfOverlapRow = -halfOverlapRow;
                }
                mHalfOverlapColumns[otherBox->mCategory] = halfOverlapColumn;
                otherCollider->mHalfOverlapColumns[box->mCategory] = -halfOverlapColumn;
                mHalfOverlapRows[otherBox->mCategory] = halfOverlapRow;
                otherCollider->mHalfOverlapRows[box->mCategory] = -halfOverlapRow;
                mBoxCenter.mX = thisColumn;
                mBoxCenter.mY = thisRow;
                otherCollider->mBoxCenter.mX = otherColumn;
                otherCollider->mBoxCenter.mY = otherRow;
            }
            return TRUE;
        }
    }
    return FALSE;
}
