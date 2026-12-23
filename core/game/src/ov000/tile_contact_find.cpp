#include "ov000/tile_contact_find.h"
#include "autoload_3/course_tables_rect_entries.h"
#include "ov011/slot_player_state.h"
#include "fixed12.h"
#include "itcm/tile_contact_itcm.h"
#include "ov000/tile_contact.h"
#include "types.h"
#include "main/save_blocks.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/display_and_geometry_init.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/file_slot.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "autoload_2/vector_arithmetic.h"

static inline BOOL IsSlotPlayerGroupObject(ColliderObject *reactiveObject) {
    return reactiveObject->mGroup == 1;
}

void SetFindContactFuncsByWrapLevel(s32 wrapLevel) {
    gFindTopContactsFunc = gFindTopContactsFuncs[wrapLevel];
    gFindUndersideContactsFunc = gFindUndersideContactsFuncs[wrapLevel];
    gFindSideContactsFunc = gFindSideContactsFuncs[wrapLevel];
    gFindSideContactsInBoundsFunc = gFindSideContactsInBoundsFuncs[wrapLevel];
}

u32 TileContact::FindTopContactsWithWrap(u32 requestFlags, s32 unused) {
    u32 result;

    result = FindTopContacts(requestFlags, 0);
    if (result == 0) {
        result = FindTopContacts(requestFlags, gWrapMask + 1);
    }
    if (result != 0) {
        return result;
    }
    return FindTopContacts(requestFlags, -(gWrapMask + 1));
}

u32 TileContact::FindTopContacts(u32 requestFlags, s32 xShift) {
    Vector topSpan;
    Vector topOffsets;
    Vector position;
    u32 hasContact;
    u32 resultFlags;
    u32 contactFlags;
    s32 boundsLeft;
    Bounds *bounds;
    s32 boundsRight;
    s32 boundsTop;
    u32 boundsValue;
    u32 boundsBottom;
    s32 verticalOverlap;
    u32 bumpKind;

    hasContact = 0;
    resultFlags = 0;
    contactFlags = 0;
    if (!TryGetTopBounds(this, &topOffsets)) {
        return 0;
    }
    position = *mPosition;
    position.x &= gWrapMask;
    mAttachedTo[0] = NULL;
    mNextAttached[0] = NULL;
    bounds = gBoundsListHead;
    mAttachCandidates[0] = NULL;
    for (; bounds != NULL; bounds = bounds->mNext) {
        if ((u8) (bounds->mOptionFlags & 1) && (requestFlags & 0x2000)) {
            continue;
        }
        if ((u8) (bounds->mScanFlags & BOUNDS_SCAN_FLAG_NO_TOP_CONTACT)) {
            continue;
        }
        if (mDepthFilter != bounds->mDepthFilter && mDepthFilter != TILE_CONTACT_DEPTH_FILTER_ANY &&
            bounds->mDepthFilter != BOUNDS_DEPTH_FILTER_ANY) {
            continue;
        }
        if ((u8) (bounds->mScanFlags & BOUNDS_SCAN_FLAGS_EXCLUDED)) {
            continue;
        }
        if (mOwner == bounds->mOwner) {
            continue;
        }
        if ((u8) (bounds->mScanFlags & 0x10) && (mContactFlags & TILE_CONTACT_FLAG_TILE_TOP_HIT)) {
            continue;
        }
        topSpan.x = topOffsets.x;
        topSpan.y = topOffsets.y;
        topSpan.z = topOffsets.z;
        topSpan.x += position.x;
        topSpan.y += position.x;
        topSpan.z += position.y;
        boundsLeft = xShift + bounds->mTopLeft.mX;
        boundsRight = xShift + bounds->mBottomRight.mX;
        if (topSpan.x > boundsRight) {
            continue;
        }
        if (topSpan.y < boundsLeft) {
            continue;
        }
        boundsTop = bounds->mTopLeft.mY;
        if (topSpan.z > boundsTop) {
            continue;
        }
        boundsBottom = bounds->mBottomRight.mY;
        if (topSpan.z < (s32) boundsBottom) {
            continue;
        }
        boundsValue = bounds->mTileValue;
        if (boundsValue & TILE_VALUE_COIN) {
            if (requestFlags & 0x100000) {
                if (boundsValue != 0x20002) {
                    Vector coinTilePos;
                    coinTilePos.x = boundsLeft;
                    coinTilePos.y = bounds->mTopLeft.mY;
                    coinTilePos.z = 0;
                    CollectCoinTile(0, 0, 0, &coinTilePos);
                }
                contactFlags = BOUNDS_CONTACT_FLAG_COIN_COLLECTED;
                bounds->mScanFlags |= BOUNDS_SCAN_FLAG_COIN_COLLECTED;
            }
        } else {
            contactFlags = 0x1000;
            if ((u8) (bounds->mOptionFlags & BOUNDS_OPTION_FLAG_ADD_TOP_CONTACT_BIT)) {
                contactFlags |= 0x40;
            }
            if ((requestFlags & 0x2002000) == 0x2002000 && (boundsValue & 0x1c0000)) {
                contactFlags = BOUNDS_CONTACT_FLAG_BUMP_HIT;
                if (!(u8) (bounds->mOptionFlags & BOUNDS_OPTION_FLAG_NO_BUMP)) {
                    bumpKind = 1;
                    if (boundsValue & TILE_VALUE_STRIKE_BLOCK) {
                        bumpKind = 0;
                    }
                    if (boundsValue & TILE_VALUE_STRIKE_USES_BREAK_TABLE) {
                        bumpKind = 2;
                    }
                    CreateTimedBumpAndAddScore((boundsLeft + boundsRight) >> 1, (boundsTop + (s32) boundsBottom) >> 1,
                                               3, bumpKind, GetOwnerGroup(), *mOwnerSlotPtr, 0);
                }
            } else {
                if ((boundsValue & TILE_VALUE_STRIKE_BLOCK) && (requestFlags & 0x400000)) {
                    contactFlags |= 0x80000000;
                } else if (boundsValue & TILE_VALUE_STRIKE_ALLOWED) {
                    if (requestFlags & 0x2000000) {
                        contactFlags |= 0x10000000;
                    } else if (requestFlags & 0x1000000) {
                        contactFlags |= 0x1000000;
                    }
                }
                if ((requestFlags & TILE_BOUNDS_RECORD_FLAGS_BOTH_HIGH_BITS) == 0) {
                    if ((boundsValue & 0x1000000) && mOwner != NULL && IsSlotPlayerGroupObject(mOwner)) {
                        verticalOverlap = topSpan.z - boundsTop;
                        bounds->mOwner->mPos.y += verticalOverlap;
                        SlotPlayerState *player = (SlotPlayerState *) mOwner;
                        if (player->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) {
                            contactFlags = 0;
                        }
                    } else {
                        position.y = boundsTop - ((const Vector *) &topOffsets)->z;
                    }
                }
            }
            if (mOwner != NULL) {
                mAttachCandidates[0] = bounds;
                mCandidateOffset = position.x - mAttachCandidates[0]->mTopLeft.mX;
            }
        }
        if (contactFlags & ~BOUNDS_CONTACT_FLAG_COIN_COLLECTED) {
            hasContact = 1;
        }
        if ((u8) (bounds->mOptionFlags & BOUNDS_OPTION_FLAG_NO_TOP_CONTACT_FLAGS)) {
            contactFlags &= ~0x1040;
        }
        bounds->mContactFlags |= contactFlags;
        resultFlags |= contactFlags & ~BOUNDS_CONTACT_FLAG_COIN_COLLECTED;
        if (bounds->mTopContactFunc != NULL && mOwner != NULL) {
            ((void (*)(void *, void *)) bounds->mTopContactFunc)(bounds->mOwner, mOwner);
        }
    }
    if (hasContact != 0) {
        s32 positionYLimit = mPosition->y + 0x8000;
        if (position.y >= positionYLimit) {
            position.y = positionYLimit;
        }
        *mPosition = position;
    }
    return resultFlags;
}

static inline BOOL HasSlotPlayerGroupForOwnerPlayer(SlotPlayer *slotPlayer) {
    return slotPlayer->mGroup == 1;
}

static inline BOOL IsSlotPlayerCurrentFunc(SlotPlayer *slotPlayer, SlotPlayerFn compareFunc) {
    return slotPlayer->mCurrentFunc == compareFunc;
}

static inline BOOL IsCurrentFuncAdvanceShootFlight(SlotPlayer *slotPlayer);

static inline BOOL HasSlotPlayerGroup(ColliderObject *reactiveObject) {
    return reactiveObject->mGroup == 1;
}

u32 TileContact::FindUndersideContactsWithWrap(u32 requestFlags, s32 unusedOffset) {
    u32 result;

    result = FindUndersideContacts(requestFlags, 0);
    if (result == 0) {
        result = FindUndersideContacts(requestFlags, gWrapMask + 1);
    }
    if (result != 0) {
        return result;
    }
    return FindUndersideContacts(requestFlags, -(gWrapMask + 1));
}

u32 TileContact::FindUndersideContacts(u32 requestFlags, s32 wrapOffset) {
    Vector undersideSegment;
    Vector undersideOffset;
    Vector position;
    u32 result;
    u32 contactBits;
    s32 left;
    Bounds *bounds;
    u32 boundsValue;
    s32 rightEdge;
    u32 tableKind;
    s32 j;
    s32 bottom;

    result = 0;
    contactBits = 0;
    if (!TryGetUndersideBounds(&undersideOffset)) {
        return 0;
    }
    SlotPlayer *ownerPlayer = (SlotPlayer *) mOwner;
    if (ownerPlayer != NULL && HasSlotPlayerGroupForOwnerPlayer(ownerPlayer)) {
        if (IsCurrentFuncAdvanceShootFlight(ownerPlayer)) {
            Vector sideOffset;
            if (TryGetSideBounds(&sideOffset, 0)) {
                j = sideOffset.x - 0x1000;
                undersideOffset.x = -j;
                undersideOffset.y = j;
            }
        }
    }
    position = *mPosition;
    position.x &= gWrapMask;
    mAttachedTo[1] = NULL;
    mNextAttached[1] = NULL;
    bounds = gBoundsListHead;
    mAttachCandidates[1] = NULL;
    for (; bounds != NULL; bounds = bounds->mNext) {
        boundsValue = bounds->mTileValue;
        if ((u8) (bounds->mOptionFlags & 1) && (requestFlags & 0x2000)) {
            continue;
        }
        if ((u8) (bounds->mScanFlags & BOUNDS_SCAN_FLAG_NO_UNDERSIDE_CONTACT)) {
            continue;
        }
        if (mDepthFilter != bounds->mDepthFilter && mDepthFilter != TILE_CONTACT_DEPTH_FILTER_ANY &&
            bounds->mDepthFilter != BOUNDS_DEPTH_FILTER_ANY) {
            continue;
        }
        if (gIsTileProbeBitsMasked != 0 && (boundsValue & 0x1c0000)) {
            continue;
        }
        if ((u8) (bounds->mScanFlags & BOUNDS_SCAN_FLAGS_EXCLUDED)) {
            continue;
        }
        if (mOwner == bounds->mOwner) {
            continue;
        }
        undersideSegment.x = undersideOffset.x;
        undersideSegment.y = undersideOffset.y;
        undersideSegment.z = undersideOffset.z;
        undersideSegment.x += position.x;
        undersideSegment.y += position.x;
        undersideSegment.z += position.y;
        left = wrapOffset + bounds->mTopLeft.mX;
        rightEdge = wrapOffset + bounds->mBottomRight.mX;
        if (undersideSegment.x > rightEdge || undersideSegment.y < left) {
            continue;
        }
        j = bounds->mTopLeft.mY;
        if (undersideSegment.z > j) {
            continue;
        }
        bottom = bounds->mBottomRight.mY;
        if (undersideSegment.z < bottom) {
            continue;
        }
        if (boundsValue & TILE_VALUE_COIN) {
            if (requestFlags & 0x100000) {
                if (boundsValue != 0x20002) {
                    Vector coinTilePos;
                    coinTilePos.x = left;
                    coinTilePos.y = bounds->mTopLeft.mY;
                    coinTilePos.z = 0;
                    CollectCoinTile(0, 0, 0, &coinTilePos);
                }
                contactBits = BOUNDS_CONTACT_FLAG_COIN_COLLECTED;
                bounds->mScanFlags |= BOUNDS_SCAN_FLAG_COIN_COLLECTED;
            }
        } else {
            contactBits = 0x2000;
            if ((requestFlags & 0x2000) && (boundsValue & 0x1c0000)) {
                contactBits = BOUNDS_CONTACT_FLAG_BUMP_HIT;
                if (!(u8) (bounds->mOptionFlags & BOUNDS_OPTION_FLAG_NO_BUMP)) {
                    tableKind = 1;
                    if (boundsValue & TILE_VALUE_STRIKE_BLOCK) {
                        tableKind = 0;
                    }
                    if (boundsValue & TILE_VALUE_STRIKE_USES_BREAK_TABLE) {
                        tableKind = 2;
                    }
                    CreateTimedBumpAndAddScore((left + rightEdge) >> 1, (j + bottom) >> 1, 2, tableKind,
                                               GetOwnerGroup(), *mOwnerSlotPtr, 0);
                }
            } else {
                if (boundsValue & TILE_VALUE_STRIKE_ALLOWED) {
                    if (requestFlags & 0x2000000) {
                        contactBits |= 0x10000000;
                    } else if (requestFlags & 0x1000000) {
                        contactBits |= 0x1000000;
                    }
                }
                if ((requestFlags & TILE_BOUNDS_RECORD_FLAGS_BOTH_HIGH_BITS) == 0) {
                    position.y -= undersideSegment.z - bottom;
                }
            }
            if (mOwner != NULL) {
                mAttachCandidates[1] = bounds;
            }
        }
        if (boundsValue == 0x5002f) {
            contactBits |= 0x80000000;
        }
        bounds->mContactFlags |= contactBits;
        result |= contactBits & 0x7fbfffff;
        if ((u8) (bounds->mOptionFlags & 1)) {
            result |= 0x100000;
        }
        if (bounds->mUndersideContactFunc != NULL && mOwner != NULL) {
            bounds->mUndersideContactFunc(bounds->mOwner, mOwner);
        }
    }
    if (result != 0) {
        s32 lowestAllowedY = mPosition->y - 0x8000;
        if (position.y <= lowestAllowedY) {
            position.y = lowestAllowedY;
        }
        *mPosition = position;
    }
    return result;
}

u32 TileContact::FindSideContactsWithWrap(u32 requestFlags, u32 side, s32 unusedOffset) {
    u32 result;

    result = FindSideContacts(requestFlags, side, 0);
    if (result == 0) {
        result = FindSideContacts(requestFlags, side, gWrapMask + 1);
    }
    if (result != 0) {
        return result;
    }
    return FindSideContacts(requestFlags, side, -(gWrapMask + 1));
}

u32 TileContact::FindSideContacts(u32 requestFlags, u32 side, s32 wrapOffset) {
    Vector sideSegment;
    Vector sideOffset;
    Vector position;
    u32 verticalHits;
    s32 pushAmount;
    u32 contactBits;
    u32 result;
    s32 left;
    s32 rightEdge;
    u32 tableKind;
    Bounds *bounds;
    s32 bottom;
    s32 top;
    u32 boundsValue;

    result = 0;
    contactBits = 0;
    if (!TryGetSideBounds(&sideOffset, side)) {
        return 0;
    }
    position = *mPosition;
    position.x &= gWrapMask;
    mAttachedTo[2] = NULL;
    mNextAttached[2] = NULL;
    bounds = gBoundsListHead;
    mAttachCandidates[2] = NULL;
    for (; bounds != NULL; bounds = bounds->mNext) {
        boundsValue = bounds->mTileValue;
        if ((u8) (bounds->mOptionFlags & 1) && (requestFlags & 0x2000)) {
            continue;
        }
        if ((u8) (bounds->mScanFlags & BOUNDS_SCAN_FLAG_NO_SIDE_CONTACT)) {
            continue;
        }
        if (mDepthFilter != bounds->mDepthFilter && mDepthFilter != TILE_CONTACT_DEPTH_FILTER_ANY &&
            bounds->mDepthFilter != BOUNDS_DEPTH_FILTER_ANY) {
            continue;
        }
        if (gIsTileProbeBitsMasked != 0 && (boundsValue & 0x1c0000)) {
            continue;
        }
        if ((u8) (bounds->mScanFlags & BOUNDS_SCAN_FLAGS_EXCLUDED)) {
            continue;
        }
        if (mOwner == bounds->mOwner) {
            continue;
        }
        sideSegment.x = sideOffset.x;
        sideSegment.y = sideOffset.y;
        sideSegment.z = sideOffset.z;
        sideSegment.x += position.x;
        sideSegment.y += position.y;
        sideSegment.z += position.y;
        left = wrapOffset + bounds->mTopLeft.mX;
        rightEdge = wrapOffset + bounds->mBottomRight.mX;
        top = bounds->mTopLeft.mY;
        verticalHits = 0;
        if (sideSegment.y <= top) {
            if (sideSegment.y >= bounds->mBottomRight.mY) {
                verticalHits |= 1;
            }
        }
        if (sideSegment.z <= top) {
            if (sideSegment.z >= bounds->mBottomRight.mY) {
                verticalHits |= 2;
            }
        }
        if (verticalHits == 0) {
            if (sideSegment.y <= bounds->mBottomRight.mY) {
                if (sideSegment.z >= top) {
                    verticalHits = 4;
                }
            }
        }
        if (verticalHits != 0) {
            if (side != 0) {
                if (sideSegment.x > rightEdge || sideSegment.x < rightEdge - 0x10000) {
                    verticalHits = 0;
                }
            } else {
                if (sideSegment.x < left || sideSegment.x > left + 0x10000) {
                    verticalHits = 0;
                }
            }
        }
        if (verticalHits == 0) {
            continue;
        }
        if (boundsValue & TILE_VALUE_COIN) {
            if (requestFlags & 0x100000) {
                if (boundsValue != 0x20002) {
                    Vector coinTilePos;
                    coinTilePos.x = left;
                    coinTilePos.y = bounds->mTopLeft.mY;
                    coinTilePos.z = 0;
                    CollectCoinTile(0, 0, 0, &coinTilePos);
                }
                contactBits = BOUNDS_CONTACT_FLAG_COIN_COLLECTED;
                bounds->mScanFlags |= BOUNDS_SCAN_FLAG_COIN_COLLECTED;
            }
        } else {
            contactBits = 4 << side;
            pushAmount = side != 0 ? sideSegment.x - rightEdge : sideSegment.x - left;
            if (verticalHits == 3) {
                contactBits |= 16 << side;
            }
            if (pushAmount != 0) {
                if ((requestFlags & 0x2000) && (boundsValue & 0x1c0000)) {
                    contactBits = BOUNDS_CONTACT_FLAG_BUMP_HIT;
                    if (!(u8) (bounds->mOptionFlags & BOUNDS_OPTION_FLAG_NO_BUMP)) {
                        tableKind = 1;
                        if (boundsValue & TILE_VALUE_STRIKE_BLOCK) {
                            tableKind = 0;
                        }
                        if (boundsValue & TILE_VALUE_STRIKE_USES_BREAK_TABLE) {
                            tableKind = 2;
                        }
                        bottom = bounds->mBottomRight.mY;
                        CreateTimedBumpAndAddScore((left + rightEdge) >> 1, (top + bottom) >> 1, side, tableKind,
                                                   GetOwnerGroup(), *mOwnerSlotPtr, 0);
                    }
                } else {
                    if (boundsValue & TILE_VALUE_STRIKE_ALLOWED) {
                        if (requestFlags & 0x2000000) {
                            contactBits |= 0x10000000;
                        } else if (requestFlags & 0x1000000) {
                            contactBits |= 0x1000000;
                        }
                    }
                    if ((requestFlags & TILE_BOUNDS_RECORD_FLAGS_BOTH_HIGH_BITS) == 0) {
                        if (!(u8) (bounds->mOptionFlags & ((0x20 << side) & 0xff))) {
                            position.x -= pushAmount;
                        }
                    }
                    contactBits |= 1 << side;
                }
            }
            if (mOwner != NULL) {
                mAttachCandidates[2] = bounds;
            }
        }
        bounds->mContactFlags |= contactBits;
        result |= contactBits & ~BOUNDS_CONTACT_FLAG_COIN_COLLECTED;
        bounds->mScanFlags &= ~BOUNDS_SCAN_FLAG_LAST_SIDE_NONZERO;
        if (side != 0) {
            bounds->mScanFlags |= BOUNDS_SCAN_FLAG_LAST_SIDE_NONZERO;
        }
        if (bounds->mSideContactFunc != NULL && mOwner != NULL) {
            bounds->mSideContactFunc(bounds->mOwner, mOwner);
        }
    }
    if (result != 0) {
        s32 wrappedPosX = mPosition->x & gWrapMask;
        if (position.x >= wrappedPosX + 0x8000) {
            position.x = wrappedPosX + 0x8000;
        }
        if (position.x <= wrappedPosX - 0x8000) {
            position.x = wrappedPosX - 0x8000;
        }
        *mPosition = position;
    }
    return result;
}

u32 TileContact::FindSideContactsInBoundsWithWrap(Bounds *bounds, u32 side, s32 unusedOffset) {
    u32 result;

    result = FindSideContactsInBounds(bounds, side, 0);
    if (result == 0) {
        result = FindSideContactsInBounds(bounds, side, gWrapMask + 1);
    }
    if (result != 0) {
        return result;
    }
    return FindSideContactsInBounds(bounds, side, -(gWrapMask + 1));
}

u32 TileContact::FindSideContactsInBounds(Bounds *bounds, u32 side, s32 wrapOffset) {
    Vector sideSegment;
    Vector sideOffset;
    Vector position;
    s32 left;
    s32 rightLimit;
    s32 top;
    u32 result;
    u32 contactBits;
    u32 verticalHits;
    s32 pushAmount;
    Vector *positionPtr;
    s32 rightEdge;
    result = 0;
    if (!TryGetSideBounds(&sideOffset, side)) {
        return 0;
    }
    positionPtr = mPosition;
    position.x = positionPtr->x;
    position.y = positionPtr->y;
    position.z = positionPtr->z;
    position.x &= gWrapMask;
    if ((mDepthFilter == bounds->mDepthFilter || mDepthFilter == TILE_CONTACT_DEPTH_FILTER_ANY ||
         bounds->mDepthFilter == BOUNDS_DEPTH_FILTER_ANY) &&
        !(u8) (bounds->mScanFlags & BOUNDS_SCAN_FLAGS_EXCLUDED) && mOwner != bounds->mOwner) {
        sideSegment.x = sideOffset.x;
        sideSegment.y = sideOffset.y;
        sideSegment.z = sideOffset.z;
        sideSegment.x += position.x;
        sideSegment.y += position.y;
        sideSegment.z += position.y;
        left = wrapOffset + bounds->mTopLeft.mX;
        rightEdge = wrapOffset + bounds->mBottomRight.mX;
        rightLimit = rightEdge;
        top = bounds->mTopLeft.mY;
        verticalHits = 0;
        if (sideSegment.y <= top) {
            if (sideSegment.y >= bounds->mBottomRight.mY) {
                verticalHits |= 1;
            }
        }
        if (sideSegment.z <= top) {
            if (sideSegment.z >= bounds->mBottomRight.mY) {
                verticalHits |= 2;
            }
        }
        if (verticalHits == 0) {
            if (sideSegment.y <= bounds->mBottomRight.mY) {
                top = bounds->mTopLeft.mY;
                if (sideSegment.z >= top) {
                    verticalHits = 4;
                }
            }
        }
        if (verticalHits != 0) {
            if (sideSegment.x >= left) {
                if (sideSegment.x <= rightLimit) {
                    contactBits = 4 << side;
                    pushAmount = (side != 0) ? (sideSegment.x - rightLimit) : (sideSegment.x - left);
                    if (verticalHits == 3) {
                        contactBits |= 16 << side;
                    }
                    if (pushAmount != 0) {
                        position.x -= pushAmount;
                        contactBits |= 1 << side;
                    }
                    result |= contactBits;
                }
            }
        }
    }
    if (result != 0) {
        s32 wrappedPosX = mPosition->x & gWrapMask;
        if (position.x >= wrappedPosX + 0x8000) {
            position.x = wrappedPosX + 0x8000;
        }
        if (position.x <= wrappedPosX - 0x8000) {
            position.x = wrappedPosX - 0x8000;
        }
        positionPtr = mPosition;
        positionPtr->x = position.x;
        positionPtr->y = position.y;
        positionPtr->z = position.z;
    }

    return result;
}

void ClearAttachCandidates(TileContact *contact) {
    s32 i;

    for (i = 0; i < 3; i++) {
        contact->mAttachCandidates[i] = NULL;
    }
}

BOOL TryAddToParentLists(TileContact *contact) {
    BOOL added;
    BOOL notYetLinked;
    Bounds *bounds;
    TileContact *linkedContact;
    s32 i;

    added = FALSE;
    for (i = 0; i < 3; i++) {
        bounds = contact->mAttachCandidates[i];
        if (bounds != NULL) {
            notYetLinked = TRUE;
            linkedContact = bounds->mAttachedContacts[i];
            while (linkedContact != NULL) {
                if (linkedContact == contact) {
                    notYetLinked = FALSE;
                    break;
                }
                linkedContact = linkedContact->mNextAttached[i];
            }
            if (notYetLinked) {
                if (i == 0) {
                    contact->mAttachOffset = contact->mCandidateOffset;
                }
                contact->mAttachedTo[i] = bounds;
                contact->mNextAttached[i] = bounds->mAttachedContacts[i];
                added = TRUE;
                bounds->mAttachedContacts[i] = contact;
            }
        }
    }
    return added;
}

BOOL IsPointInsideAnyBoundsWithFilter(s32 pointX, s32 pointY, u32 depthFilter) {
    Bounds *bounds;

    pointX &= gWrapMask;
    bounds = gBoundsListHead;
    while (bounds != NULL) {
        if (depthFilter == bounds->mDepthFilter) {
            if (!(u8) (bounds->mScanFlags & BOUNDS_SCAN_FLAGS_EXCLUDED)) {
                if (!(bounds->mTileValue & TILE_VALUE_COIN)) {
                    if (pointX >= bounds->mTopLeft.mX) {
                        if (pointY <= bounds->mTopLeft.mY) {
                            if (pointX < bounds->mBottomRight.mX) {
                                if (pointY > bounds->mBottomRight.mY) {
                                    return TRUE;
                                }
                            }
                        }
                    }
                }
            }
        }
        bounds = bounds->mNext;
    }
    return FALSE;
}

Bounds::Bounds() {
    ClearLinks();
}

Bounds::~Bounds() {
    RemoveFromList();
}

void Bounds::ClearLinks() {
    mNext = NULL;
    mPrev = NULL;
    mAttachedContacts[0] = NULL;
    mAttachedContacts[1] = NULL;
    mAttachedContacts[2] = NULL;
    mInList = 0;
}

void Bounds::InitWithBounds(WorldObject *owner, s32 left, s32 top, s32 right, s32 bottom, void *topContactFunc,
                            BoundsContactFn undersideContactFunc, BoundsContactFn sideContactFunc, u32 boundsValue,
                            u8 depthFilter, Vector *scale) {
    mOwner = owner;
    mOptionFlags = 0;
    SetLocalBoundsFromInts(left, top, right, bottom, scale);
    mPendingShift.mX = 0;
    mPendingShift.mY = 0;
    mTopContactFunc = topContactFunc;
    mUndersideContactFunc = undersideContactFunc;
    mSideContactFunc = sideContactFunc;
    mTileValue = boundsValue;
    mDepthFilter = depthFilter;
    RefreshBounds();
}

void Bounds::InitFromRecord(WorldObject *owner, BoundsRecord *record, u32 boundsValue, u8 depthFilter, Vector *scale) {
    mOwner = owner;
    mOptionFlags = 0;
    SetBoundsFromRecord(record, scale);
    mPendingShift.mX = 0;
    mPendingShift.mY = 0;
    mTopContactFunc = record->mTopContactFunc;
    mUndersideContactFunc = record->mUndersideContactFunc;
    mSideContactFunc = record->mSideContactFunc;
    mTileValue = boundsValue;
    mDepthFilter = depthFilter;
    RefreshBounds();
}

void Bounds::SetLocalBoundsFromInts(s32 left, s32 top, s32 right, s32 bottom, Vector *scale) {
    if (scale == NULL) {
        if (mOptionFlags & BOUNDS_OPTION_FLAG_STORE_PENDING_SHIFT) {
            mPendingShift.mX = left - mLocalTopLeft.mX;
            mPendingShift.mY = top - mLocalTopLeft.mY;
        }
        mLocalTopLeft.mX = left;
        mLocalTopLeft.mY = top;
        mLocalBottomRight.mX = right;
        mLocalBottomRight.mY = bottom;
    } else {
        s32 x = MUL_FIXED12_ROUNDED(left, scale->x);
        s32 y = MUL_FIXED12_ROUNDED(top, scale->y);
        if (mOptionFlags & BOUNDS_OPTION_FLAG_STORE_PENDING_SHIFT) {
            mPendingShift.mX = x - mLocalTopLeft.mX;
            mPendingShift.mY = y - mLocalTopLeft.mY;
        }
        mLocalTopLeft.mX = x;
        mLocalTopLeft.mY = y;
        mLocalBottomRight.mX = MUL_FIXED12_ROUNDED(right, scale->x);
        mLocalBottomRight.mY = MUL_FIXED12_ROUNDED(bottom, scale->y);
    }
}

void Bounds::SetLocalBoundsFromVectors(PlaneVector *topLeft, PlaneVector *bottomRight, PlaneVector *scale) {
    if (scale == NULL) {
        if (mOptionFlags & BOUNDS_OPTION_FLAG_STORE_PENDING_SHIFT) {
            mPendingShift = ComputePairDifference(topLeft, &mLocalTopLeft.mX);
        }
        mLocalTopLeft.mX = topLeft->mX;
        mLocalTopLeft.mY = topLeft->mY;
        mLocalBottomRight.mX = bottomRight->mX;
        mLocalBottomRight.mY = bottomRight->mY;
    } else {
        PlaneVector scaledTopLeft;
        scaledTopLeft.mX = MUL_FIXED12_ROUNDED(topLeft->mX, scale->mX);
        scaledTopLeft.mY = MUL_FIXED12_ROUNDED(topLeft->mY, scale->mY);
        if (mOptionFlags & BOUNDS_OPTION_FLAG_STORE_PENDING_SHIFT) {
            mPendingShift = ComputePairDifference(&scaledTopLeft, &mLocalTopLeft.mX);
        }
        mLocalTopLeft.mX = scaledTopLeft.mX;
        mLocalTopLeft.mY = scaledTopLeft.mY;
        mLocalBottomRight.mX = MUL_FIXED12_ROUNDED(bottomRight->mX, scale->mX);
        mLocalBottomRight.mY = MUL_FIXED12_ROUNDED(bottomRight->mY, scale->mY);
    }
}

void Bounds::SetBoundsFromRecord(const BoundsRecord *record, Vector *scale) {
    if (scale == NULL) {
        if (mOptionFlags & BOUNDS_OPTION_FLAG_STORE_PENDING_SHIFT) {
            mPendingShift.mX = record->mLeft - mLocalTopLeft.mX;
            mPendingShift.mY = record->mTop - mLocalTopLeft.mY;
        }
        s32 y = record->mTop;
        s32 x = record->mLeft;
        mLocalTopLeft.mX = x;
        mLocalTopLeft.mY = y;
        s32 bottom = record->mBottom;
        s32 z = record->mRight;
        mLocalBottomRight.mX = z;
        mLocalBottomRight.mY = bottom;
    } else {
        PlaneVector scaledTopLeft;
        scaledTopLeft.mX = MUL_FIXED12_ROUNDED(record->mLeft, scale->x);
        scaledTopLeft.mY = MUL_FIXED12_ROUNDED(record->mTop, scale->y);
        if (mOptionFlags & BOUNDS_OPTION_FLAG_STORE_PENDING_SHIFT) {
            PlaneVector pairDifference = ComputePairDifference(&scaledTopLeft, &mLocalTopLeft.mX);
            mPendingShift.mX = pairDifference.mX;
            mPendingShift.mY = pairDifference.mY;
        }
        mLocalTopLeft.mX = scaledTopLeft.mX;
        mLocalTopLeft.mY = scaledTopLeft.mY;
        mLocalBottomRight.mX = MUL_FIXED12_ROUNDED(record->mRight, scale->x);
        mLocalBottomRight.mY = MUL_FIXED12_ROUNDED(record->mBottom, scale->y);
    }
}

void Bounds::AddToList() {
    if (mInList == 0) {
        mNext = gBoundsListHead;
        gBoundsListHead = this;
        if (mNext == NULL) {
            mPrev = gBoundsListTail;
            gBoundsListTail = this;
        } else {
            mPrev = mNext->mPrev;
            mNext->mPrev = this;
        }
        mInList = 1;
    }
}

void Bounds::RemoveFromList() {
    if (mInList == 0) {
        return;
    }
    if (mNext != NULL) {
        mNext->mPrev = mPrev;
    } else {
        gBoundsListTail = mPrev;
    }
    if (mPrev != NULL) {
        mPrev->mNext = mNext;
    } else {
        gBoundsListHead = mNext;
    }
    ClearLinks();
}

void Bounds::RefreshBounds() {
    Vector *pos = &mOwner->mPos;
    s32 wrappedPosX = pos->x & gWrapMask;

    mTopLeft.mX = mLocalTopLeft.mX + wrappedPosX;
    mTopLeft.mY = mLocalTopLeft.mY + pos->y;
    mBottomRight.mX = mLocalBottomRight.mX + wrappedPosX;
    mBottomRight.mY = mLocalBottomRight.mY + pos->y;
    OffsetMembersByOwnerDelta();
    mAttachedContacts[0] = NULL;
    mAttachedContacts[1] = NULL;
    mAttachedContacts[2] = NULL;
    mScanFlags &= ~BOUNDS_SCAN_FLAG_COIN_COLLECTED;
    mContactFlags = 0;
}

void Bounds::OffsetMembersByOwnerDelta() {
    Vector vectorDifference = ComputeVectorDifference(mOwner->mPos, mOwner->mPrevPos);
    BOOL shiftsX;
    s32 deltaX;
    TileContact *attachedContact;
    Vector *position;
    ColliderObject *owner;

    deltaX = vectorDifference.x + mPendingShift.mX;
    for (attachedContact = mAttachedContacts[0]; attachedContact != NULL;
         attachedContact = attachedContact->mNextAttached[0]) {
        position = attachedContact->mPosition;
        shiftsX = TRUE;
        if (mOptionFlags & BOUNDS_OPTION_FLAG_NO_ATTACHED_X_SHIFT) {
            shiftsX = FALSE;
        } else {
            owner = attachedContact->mOwner;
            if (owner != NULL && HasSlotPlayerGroup(owner) && deltaX != 0 && (deltaX < 0 ? -deltaX : deltaX) <= 0x800) {
                SlotPlayerState *player = (SlotPlayerState *) owner;
                if (player->IsRightKeyDown() != 0 &&
                    (owner->mMainTileContact.mContactFlags & TILE_CONTACT_SIDE_RIGHT_MASK) && deltaX < 0) {
                    shiftsX = FALSE;
                } else if (player->IsLeftKeyDown() != 0 &&
                           (owner->mMainTileContact.mContactFlags & TILE_CONTACT_SIDE_LEFT_MASK) && deltaX > 0) {
                    shiftsX = FALSE;
                }
            }
        }
        if (shiftsX) {
            position->x += deltaX;
        }
        position->y += vectorDifference.y + mPendingShift.mY;
    }
    mPendingShift.mX = 0;
    mPendingShift.mY = 0;
}

Bounds *gBoundsListTail;
static inline BOOL IsCurrentFuncAdvanceShootFlight(SlotPlayer *slotPlayer) {
    return IsSlotPlayerCurrentFunc(slotPlayer, &SlotPlayer::AdvanceShootFlight);
}
Bounds *gBoundsListHead;
TileContactFindContactsFn gFindTopContactsFunc;
TileContactFindContactsFn gFindUndersideContactsFunc;
TileContactSideContactsFn gFindSideContactsFunc;
TileContactSideContactsInBoundsFn gFindSideContactsInBoundsFunc;
TileContactFindContactsFn gFindTopContactsFuncs[3] = {
    &TileContact::FindTopContacts,
    &TileContact::FindTopContactsWithWrap,
    &TileContact::FindTopContactsWithWrap,
};
TileContactFindContactsFn gFindUndersideContactsFuncs[3] = {
    &TileContact::FindUndersideContacts,
    &TileContact::FindUndersideContactsWithWrap,
    &TileContact::FindUndersideContactsWithWrap,
};
TileContactSideContactsFn gFindSideContactsFuncs[3] = {
    &TileContact::FindSideContacts,
    &TileContact::FindSideContactsWithWrap,
    &TileContact::FindSideContactsWithWrap,
};
TileContactSideContactsInBoundsFn gFindSideContactsInBoundsFuncs[3] = {
    &TileContact::FindSideContactsInBounds,
    &TileContact::FindSideContactsInBoundsWithWrap,
    &TileContact::FindSideContactsInBoundsWithWrap,
};
