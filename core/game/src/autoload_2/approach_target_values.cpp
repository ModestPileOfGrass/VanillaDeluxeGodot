#include "autoload_2/approach_target_values.h"
#include "types.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "main/s16_point_xy.h"
#include "main/sub_screen_animation.h"
#include "fixed_vector_math_3.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"

void ApproachTargetPairByFractionNoMin(PlaneVector *position, PlaneVector *target, s32 fraction, s32 maxLength) {
    PlaneVector offset;

    if (position->IsNotEqualTo(&target->mX)) {
        offset = (ComputePairDifference(position, &target->mX)).ComputeMultiplied(fraction);
        if (offset.ComputeLength() > maxLength) {
            offset.Normalize();
            offset.MultiplyInPlace(maxLength);
        }
        position->mX = position->mX - offset.mX;
        position->mY = position->mY - offset.mY;
    }
}

BOOL ApproachTargetVectorByDistance(Vector *position, Vector *target, s32 distance) {
    if (distance != 0) {
        Vector difference = ComputeVectorDifference(*position, *target);
        s32 remaining = difference.ComputeLength();
        if (remaining == 0 || remaining <= distance) {
            position->x = target->x;
            position->y = target->y;
            position->z = target->z;
            return TRUE;
        }
        Vector step = difference.ComputeMultiplied(FX_Div(distance, remaining));
        VEC_Subtract(position, &step, position);
    } else {
        if (position->IsEqualTo((Vec3 *) &target->x)) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOL ApproachTargetPairByDistance(PlaneVector *position, PlaneVector *target, s32 distance) {
    if (distance != 0) {
        PlaneVector difference = ComputePairDifference(position, &target->mX);
        s32 remaining = difference.ComputeLength();
        if (remaining == 0 || remaining <= distance) {
            position->mX = target->mX;
            position->mY = target->mY;
            return TRUE;
        }
        PlaneVector step = difference.ComputeMultiplied(FX_Div(distance, remaining));
        position->mX = position->mX - step.mX;
        position->mY = position->mY - step.mY;
    } else {
        if (position->IsEqualTo(&target->mX)) {
            return TRUE;
        }
    }
    return FALSE;
}

s16 ComputeAngleToPointXZ(Vector *startPoint, Vector *endPoint) {
    return ComputeAngleFromComponents(endPoint->x - startPoint->x, endPoint->z - startPoint->z);
}

void ClearElapsedFramesAndWord(void) {
    gElapsedFrames = 0;
    gUnreadClearedWithElapsedFrames = 0;
}

s16 ComputeAngleFromComponents(s32 firstComponent, s32 secondComponent) {
    s32 angle;

    if (firstComponent == 0) {
        angle = secondComponent >= 0 ? 0 : 0x8000;
    } else if (secondComponent == 0) {
        angle = firstComponent >= 0 ? 0x4000 : 0xc000;
    } else if (firstComponent >= 0) {
        if (secondComponent >= 0) {
            if (secondComponent >= firstComponent) {
                angle = gAngleByRatioTable[FX_Div(firstComponent, secondComponent) >> 2];
            } else {
                angle = 0x4000 - gAngleByRatioTable[FX_Div(secondComponent, firstComponent) >> 2];
            }
        } else if (-secondComponent < firstComponent) {
            angle = 0x4000 + gAngleByRatioTable[FX_Div(-secondComponent, firstComponent) >> 2];
        } else {
            angle = 0x8000 - gAngleByRatioTable[FX_Div(firstComponent, -secondComponent) >> 2];
        }
    } else if (secondComponent < 0.0f) {
        if (secondComponent <= firstComponent) {
            angle = 0x8000 + gAngleByRatioTable[FX_Div(-firstComponent, -secondComponent) >> 2];
        } else {
            angle = 0xc000 - gAngleByRatioTable[FX_Div(-secondComponent, -firstComponent) >> 2];
        }
    } else if (secondComponent < -firstComponent) {
        angle = 0xc000 + gAngleByRatioTable[FX_Div(secondComponent, -firstComponent) >> 2];
    } else {
        angle = -gAngleByRatioTable[FX_Div(-firstComponent, secondComponent) >> 2];
    }
    return (s16) angle;
}

TreeLink *ClearTreeLinksAndReturnLink(TreeLink *link) {
    ClearTreeLinks(link);
    return link;
}

void ClearTreeLinks(TreeLink *link) {
    link->mParent = NULL;
    link->mFirstChild = NULL;
    link->mPrevSibling = NULL;
    link->mNextSibling = NULL;
}

BOOL ObjectTree::AddTreeLinkAsLastChildOrRoot(ObjectTreeLink *link, ObjectTreeLink *parent) {
    ObjectTreeLink *sibling;

    if (link != NULL) {
        if (parent != NULL) {
            link->mParent = parent;
            sibling = parent->mFirstChild;
            if (sibling == NULL) {
                parent->mFirstChild = link;
            } else {
                while (sibling->mNextSibling != NULL) {
                    sibling = sibling->mNextSibling;
                }
                sibling->mNextSibling = link;
                link->mPrevSibling = sibling;
            }
        } else {
            if (mRootLink != NULL) {
                return FALSE;
            }
            mRootLink = link;
        }
    } else {
        return FALSE;
    }
    return TRUE;
}

BOOL ObjectTree::TryRemoveLeafTreeLink(TreeLink *link) {
    ObjectTreeLink *neighborLink;

    if (link != NULL) {
        if (link->mFirstChild != NULL) {
            return FALSE;
        }
        neighborLink = link->mPrevSibling;
        if (neighborLink != NULL) {
            neighborLink->mNextSibling = link->mNextSibling;
        } else {
            neighborLink = link->mParent;
            if (neighborLink != NULL) {
                neighborLink->mFirstChild = link->mNextSibling;
            } else {
                mRootLink = NULL;
            }
        }
        neighborLink = link->mNextSibling;
        if (neighborLink != NULL) {
            neighborLink->mPrevSibling = link->mPrevSibling;
        }
        link->mPrevSibling = NULL;
        link->mNextSibling = NULL;
        link->mParent = NULL;
    } else {
        return FALSE;
    }
    return TRUE;
}

ObjectTreeLink *TreeLink::ComputeNextLinkDepthFirst() {
    ObjectTreeLink *nextLink;

    nextLink = mFirstChild;
    if (nextLink == NULL) {
        nextLink = ComputeNextLinkAfterSubtree();
    }
    return nextLink;
}

ObjectTreeLink *TreeLink::ComputeNextLinkAfterSubtree() {
    ObjectTreeLink *nextLink;

    nextLink = mNextSibling;
    if (nextLink != NULL) {
        return nextLink;
    }
    nextLink = mParent;
    while (nextLink != NULL) {
        if (nextLink->mNextSibling != NULL) {
            return nextLink->mNextSibling;
        }
        nextLink = nextLink->mParent;
    }
    return NULL;
}

BOOL LinkList::AddAfterOrToFront(ObjectLink *link, ObjectLink *anchorLink) {
    ObjectLink *followingLink;

    if (anchorLink == NULL) {
        return AddToFront(link);
    }
    if (link != NULL) {
        link->mNextLink = anchorLink->mNextLink;
        link->mPrevLink = anchorLink;
        anchorLink->mNextLink = link;
        followingLink = link->mNextLink;
        if (followingLink != NULL) {
            followingLink->mPrevLink = link;
        } else {
            mLastLink = link;
        }
    } else {
        return FALSE;
    }
    return TRUE;
}

BOOL LinkList::Remove(ObjectLink *link) {
    ObjectLink *neighborLink;

    if (link != NULL) {
        neighborLink = link->mPrevLink;
        if (neighborLink != NULL) {
            neighborLink->mNextLink = link->mNextLink;
        } else if (link == mUnk_00) {
            mUnk_00 = link->mNextLink;
        }
        neighborLink = link->mNextLink;
        if (neighborLink != NULL) {
            neighborLink->mPrevLink = link->mPrevLink;
        } else if (link == mLastLink) {
            mLastLink = link->mPrevLink;
        }
        link->mPrevLink = NULL;
        link->mNextLink = NULL;
    } else {
        return FALSE;
    }
    return TRUE;
}

BOOL LinkList::AddToBack(ObjectLink *link) {
    ObjectLink *lastLink;

    if (link != NULL) {
        lastLink = mLastLink;
        if (lastLink != NULL) {
            lastLink->mNextLink = link;
            link->mPrevLink = mLastLink;
        } else {
            mUnk_00 = link;
        }
        mLastLink = link;
    } else {
        return FALSE;
    }
    return TRUE;
}

BOOL LinkList::AddToFront(ObjectLink *link) {
    ObjectLink *firstLink;

    if (link != NULL) {
        firstLink = mUnk_00;
        if (firstLink != NULL) {
            firstLink->mPrevLink = link;
            link->mNextLink = mUnk_00;
        } else {
            mLastLink = link;
        }
        mUnk_00 = link;
    } else {
        return FALSE;
    }
    return TRUE;
}

static inline s32 ScaleFixed12Rounded(s32 value, s32 factor) {
    return ((s64) value * factor + 0x800) >> 12;
}

s32 ApproachTargetValueByFraction(s32 *value, s32 target, s32 fraction, s32 maxStep, s32 minStep) {
    s32 currentValue;
    s32 step;

    currentValue = *value;
    if (currentValue != target) {
        step = ScaleFixed12Rounded(target - currentValue, fraction);
        if (step >= minStep || step <= -minStep) {
            if (step > maxStep) {
                step = maxStep;
            }
            if (step < -maxStep) {
                step = -maxStep;
            }
            *value = *value + step;
        } else if (step > 0) {
            if (step < minStep) {
                *value = currentValue + minStep;
                if (*value > target) {
                    *value = target;
                }
            }
        } else {
            s32 negatedMinStep = -minStep;
            if (step > negatedMinStep) {
                *value = currentValue + negatedMinStep;
                if (*value < target) {
                    *value = target;
                }
            }
        }
    }
    currentValue = target - *value;
    if (currentValue < 0) {
        currentValue = -currentValue;
    }
    return currentValue;
}

void ApproachTargetValueByFractionNoMin(s32 *value, s32 target, s32 fraction, s32 maxStep) {
    s32 step;
    s32 gap;
    if (*value != target) {
        gap = target - *value;
        step = (s32) (gap * (s64) fraction + 0x800 >> 12);
        if (step > maxStep) {
            step = maxStep;
        } else if (step < -maxStep) {
            step = -maxStep;
        }
        *value = *value + step;
    }
}

s32 ComputeAbsoluteAngleDifference(s32 angle, s32 otherAngle) {
    s32 difference;

    difference = (s16) (angle - otherAngle);
    if (difference < 0) {
        difference = -difference;
    }
    return difference;
}

BOOL IsValueBetweenInclusive(s32 value, s32 firstEnd, s32 secondEnd) {
    if (firstEnd < secondEnd) {
        BOOL isBetween = FALSE;
        if ((value >= firstEnd && value <= secondEnd) != 0) {
            isBetween = TRUE;
        }
        return isBetween;
    } else {
        BOOL isBetween = FALSE;
        if ((value >= secondEnd && value <= firstEnd) != 0) {
            isBetween = TRUE;
        }
        return isBetween;
    }
}

s32 ApproachTargetAngleByDivisor(s16 *angle, s32 target, s32 divisor, s32 maxStep, s32 minStep) {
    s16 difference;
    s32 step;
    difference = target - *angle;
    if (*angle != target) {
        step = (s16) (difference / divisor);
        if (step > minStep || step < -minStep) {
            if (step > maxStep) {
                step = maxStep;
            } else if (step < -maxStep) {
                step = (s16) -maxStep;
            }
            *angle += step;
        } else if (difference >= (u8) 0) {
            *angle += minStep;
            if ((s16) (target - *angle) <= 0) {
                *angle = target;
            }
        } else {
            *angle -= minStep;
            if ((s16) (target - *angle) >= 0) {
                *angle = target;
            }
        }
    }
    return target - *angle;
}

void ApproachTargetAngleByDivisorNoMin(s16 *angle, s32 target, s32 divisor, s32 maxStep) {
    s16 step;
    step = (s16) (target - *angle) / divisor;
    if (step > maxStep) {
        *angle += maxStep;
    } else if (step < -maxStep) {
        *angle -= maxStep;
    } else {
        *angle += step;
    }
}

BOOL ApproachTargetValueByte(u8 *value, s32 target, s32 amount) {
    s16 nextValue;

    if (amount != 0) {
        if (*value > target) {
            amount = (s16) -amount;
        }
        nextValue = *value + amount;
        if (amount * (nextValue - target) >= 0) {
            *value = target;
            return TRUE;
        }
        *value = nextValue;
    } else if (*value == target) {
        return TRUE;
    }
    return FALSE;
}

BOOL ApproachTargetValueHalfword(s16 *value, s32 target, s32 amount) {
    if (amount != 0) {
        if (*value > target) {
            amount = (s16) (-amount);
        }
        *value += amount;
        if (amount * (*value - target) >= 0) {
            *value = target;
            return TRUE;
        }
    } else if (*value == target) {
        return TRUE;
    }
    return FALSE;
}

BOOL ApproachTargetValue2(s32 *value, s32 target, s32 amount) {
    if (amount != 0) {
        if (*value > target) {
            amount = -amount;
        }
        *value = *value + amount;
        if ((s64) amount * (*value - target) >= 0) {
            *value = target;
            return TRUE;
        }
    } else if (*value == target) {
        return TRUE;
    }
    return FALSE;
}

BOOL ApproachTargetValue(s32 *value, s32 target, s32 amount) {
    if (amount != 0) {
        if (*value > target) {
            amount = -amount;
        }
        *value = *value + amount;
        if ((s64) amount * (*value - target) >= 0) {
            *value = target;
            return TRUE;
        }
    } else if (*value == target) {
        return TRUE;
    }
    return FALSE;
}

BOOL ApproachTargetAngle(s16 *value, s16 target, s16 amount) {
    if (amount != 0) {
        if ((s16) (*value - target) > 0) {
            amount = -amount;
        }
        *value += amount;
        if (amount * (s16) (*value - target) >= 0) {
            *value = target;
            return TRUE;
        }
    } else if (*value == target) {
        return TRUE;
    }
    return FALSE;
}

s8 DecrementSignedByteUnlessZero(s8 *counter) {
    if (*counter != 0) {
        *counter = *counter - 1;
    }
    return *counter;
}

u8 DecrementByteUnlessZero(u8 *counter) {
    if (*counter != 0) {
        *counter = *counter - 1;
    }
    return *counter;
}

s16 DecrementSignedHalfwordUnlessZero(s16 *counter) {
    if (*counter != 0) {
        *counter = *counter - 1;
    }
    return *counter;
}

u16 DecrementHalfwordUnlessZero(u16 *counter) {
    if (*counter != 0) {
        *counter = *counter - 1;
    }
    return *counter;
}

u32 DecrementWordUnlessZero(u32 *counter) {
    if (*counter != 0) {
        *counter = *counter - 1;
    }
    return *counter;
}

inline S16PointXY::S16PointXY(s16 initialX, s16 initialY) {
    x = initialX;
    y = initialY;
}

s32 gElapsedFrames;
S16PointXY gZeroPoint(0, 0);
u16 gAngleByRatioTable[1026] = {
    0x0,    0xa,    0x14,   0x1f,   0x29,   0x33,   0x3d,   0x47,   0x51,   0x5c,   0x66,   0x70,   0x7a,   0x84,
    0x8f,   0x99,   0xa3,   0xad,   0xb7,   0xc2,   0xcc,   0xd6,   0xe0,   0xea,   0xf4,   0xff,   0x109,  0x113,
    0x11d,  0x127,  0x131,  0x13c,  0x146,  0x150,  0x15a,  0x164,  0x16f,  0x179,  0x183,  0x18d,  0x197,  0x1a1,
    0x1ac,  0x1b6,  0x1c0,  0x1ca,  0x1d4,  0x1de,  0x1e9,  0x1f3,  0x1fd,  0x207,  0x211,  0x21b,  0x226,  0x230,
    0x23a,  0x244,  0x24e,  0x258,  0x262,  0x26d,  0x277,  0x281,  0x28b,  0x295,  0x29f,  0x2a9,  0x2b4,  0x2be,
    0x2c8,  0x2d2,  0x2dc,  0x2e6,  0x2f0,  0x2fb,  0x305,  0x30f,  0x319,  0x323,  0x32d,  0x337,  0x341,  0x34c,
    0x356,  0x360,  0x36a,  0x374,  0x37e,  0x388,  0x392,  0x39c,  0x3a7,  0x3b1,  0x3bb,  0x3c5,  0x3cf,  0x3d9,
    0x3e3,  0x3ed,  0x3f7,  0x401,  0x40c,  0x416,  0x420,  0x42a,  0x434,  0x43e,  0x448,  0x452,  0x45c,  0x466,
    0x470,  0x47a,  0x484,  0x48e,  0x499,  0x4a3,  0x4ad,  0x4b7,  0x4c1,  0x4cb,  0x4d5,  0x4df,  0x4e9,  0x4f3,
    0x4fd,  0x507,  0x511,  0x51b,  0x525,  0x52f,  0x539,  0x543,  0x54d,  0x557,  0x561,  0x56b,  0x575,  0x57f,
    0x589,  0x593,  0x59d,  0x5a7,  0x5b1,  0x5bb,  0x5c5,  0x5cf,  0x5d9,  0x5e3,  0x5ed,  0x5f7,  0x601,  0x60b,
    0x615,  0x61f,  0x629,  0x633,  0x63d,  0x647,  0x651,  0x65b,  0x665,  0x66e,  0x678,  0x682,  0x68c,  0x696,
    0x6a0,  0x6aa,  0x6b4,  0x6be,  0x6c8,  0x6d2,  0x6dc,  0x6e5,  0x6ef,  0x6f9,  0x703,  0x70d,  0x717,  0x721,
    0x72b,  0x735,  0x73e,  0x748,  0x752,  0x75c,  0x766,  0x770,  0x77a,  0x783,  0x78d,  0x797,  0x7a1,  0x7ab,
    0x7b5,  0x7be,  0x7c8,  0x7d2,  0x7dc,  0x7e6,  0x7ef,  0x7f9,  0x803,  0x80d,  0x817,  0x820,  0x82a,  0x834,
    0x83e,  0x848,  0x851,  0x85b,  0x865,  0x86f,  0x878,  0x882,  0x88c,  0x896,  0x89f,  0x8a9,  0x8b3,  0x8bd,
    0x8c6,  0x8d0,  0x8da,  0x8e3,  0x8ed,  0x8f7,  0x901,  0x90a,  0x914,  0x91e,  0x927,  0x931,  0x93b,  0x944,
    0x94e,  0x958,  0x961,  0x96b,  0x975,  0x97e,  0x988,  0x992,  0x99b,  0x9a5,  0x9ae,  0x9b8,  0x9c2,  0x9cb,
    0x9d5,  0x9de,  0x9e8,  0x9f2,  0x9fb,  0xa05,  0xa0e,  0xa18,  0xa22,  0xa2b,  0xa35,  0xa3e,  0xa48,  0xa51,
    0xa5b,  0xa64,  0xa6e,  0xa77,  0xa81,  0xa8b,  0xa94,  0xa9e,  0xaa7,  0xab1,  0xaba,  0xac4,  0xacd,  0xad7,
    0xae0,  0xae9,  0xaf3,  0xafc,  0xb06,  0xb0f,  0xb19,  0xb22,  0xb2c,  0xb35,  0xb3f,  0xb48,  0xb51,  0xb5b,
    0xb64,  0xb6e,  0xb77,  0xb80,  0xb8a,  0xb93,  0xb9d,  0xba6,  0xbaf,  0xbb9,  0xbc2,  0xbcb,  0xbd5,  0xbde,
    0xbe7,  0xbf1,  0xbfa,  0xc03,  0xc0d,  0xc16,  0xc1f,  0xc29,  0xc32,  0xc3b,  0xc45,  0xc4e,  0xc57,  0xc60,
    0xc6a,  0xc73,  0xc7c,  0xc86,  0xc8f,  0xc98,  0xca1,  0xcab,  0xcb4,  0xcbd,  0xcc6,  0xccf,  0xcd9,  0xce2,
    0xceb,  0xcf4,  0xcfd,  0xd07,  0xd10,  0xd19,  0xd22,  0xd2b,  0xd34,  0xd3e,  0xd47,  0xd50,  0xd59,  0xd62,
    0xd6b,  0xd74,  0xd7d,  0xd87,  0xd90,  0xd99,  0xda2,  0xdab,  0xdb4,  0xdbd,  0xdc6,  0xdcf,  0xdd8,  0xde1,
    0xdea,  0xdf3,  0xdfc,  0xe05,  0xe0f,  0xe18,  0xe21,  0xe2a,  0xe33,  0xe3c,  0xe45,  0xe4e,  0xe56,  0xe5f,
    0xe68,  0xe71,  0xe7a,  0xe83,  0xe8c,  0xe95,  0xe9e,  0xea7,  0xeb0,  0xeb9,  0xec2,  0xecb,  0xed4,  0xedc,
    0xee5,  0xeee,  0xef7,  0xf00,  0xf09,  0xf12,  0xf1b,  0xf23,  0xf2c,  0xf35,  0xf3e,  0xf47,  0xf50,  0xf58,
    0xf61,  0xf6a,  0xf73,  0xf7c,  0xf84,  0xf8d,  0xf96,  0xf9f,  0xfa7,  0xfb0,  0xfb9,  0xfc2,  0xfca,  0xfd3,
    0xfdc,  0xfe5,  0xfed,  0xff6,  0xfff,  0x1007, 0x1010, 0x1019, 0x1021, 0x102a, 0x1033, 0x103b, 0x1044, 0x104d,
    0x1055, 0x105e, 0x1067, 0x106f, 0x1078, 0x1080, 0x1089, 0x1092, 0x109a, 0x10a3, 0x10ab, 0x10b4, 0x10bc, 0x10c5,
    0x10ce, 0x10d6, 0x10df, 0x10e7, 0x10f0, 0x10f8, 0x1101, 0x1109, 0x1112, 0x111a, 0x1123, 0x112b, 0x1134, 0x113c,
    0x1145, 0x114d, 0x1156, 0x115e, 0x1166, 0x116f, 0x1177, 0x1180, 0x1188, 0x1191, 0x1199, 0x11a1, 0x11aa, 0x11b2,
    0x11bb, 0x11c3, 0x11cb, 0x11d4, 0x11dc, 0x11e4, 0x11ed, 0x11f5, 0x11fd, 0x1206, 0x120e, 0x1216, 0x121f, 0x1227,
    0x122f, 0x1237, 0x1240, 0x1248, 0x1250, 0x1259, 0x1261, 0x1269, 0x1271, 0x127a, 0x1282, 0x128a, 0x1292, 0x129a,
    0x12a3, 0x12ab, 0x12b3, 0x12bb, 0x12c3, 0x12cc, 0x12d4, 0x12dc, 0x12e4, 0x12ec, 0x12f4, 0x12fc, 0x1305, 0x130d,
    0x1315, 0x131d, 0x1325, 0x132d, 0x1335, 0x133d, 0x1345, 0x134d, 0x1355, 0x135e, 0x1366, 0x136e, 0x1376, 0x137e,
    0x1386, 0x138e, 0x1396, 0x139e, 0x13a6, 0x13ae, 0x13b6, 0x13be, 0x13c6, 0x13ce, 0x13d6, 0x13de, 0x13e6, 0x13ed,
    0x13f5, 0x13fd, 0x1405, 0x140d, 0x1415, 0x141d, 0x1425, 0x142d, 0x1435, 0x143d, 0x1444, 0x144c, 0x1454, 0x145c,
    0x1464, 0x146c, 0x1473, 0x147b, 0x1483, 0x148b, 0x1493, 0x149b, 0x14a2, 0x14aa, 0x14b2, 0x14ba, 0x14c1, 0x14c9,
    0x14d1, 0x14d9, 0x14e0, 0x14e8, 0x14f0, 0x14f8, 0x14ff, 0x1507, 0x150f, 0x1516, 0x151e, 0x1526, 0x152d, 0x1535,
    0x153d, 0x1544, 0x154c, 0x1554, 0x155b, 0x1563, 0x156b, 0x1572, 0x157a, 0x1581, 0x1589, 0x1591, 0x1598, 0x15a0,
    0x15a7, 0x15af, 0x15b7, 0x15be, 0x15c6, 0x15cd, 0x15d5, 0x15dc, 0x15e4, 0x15eb, 0x15f3, 0x15fa, 0x1602, 0x1609,
    0x1611, 0x1618, 0x1620, 0x1627, 0x162f, 0x1636, 0x163e, 0x1645, 0x164c, 0x1654, 0x165b, 0x1663, 0x166a, 0x1671,
    0x1679, 0x1680, 0x1688, 0x168f, 0x1696, 0x169e, 0x16a5, 0x16ac, 0x16b4, 0x16bb, 0x16c2, 0x16ca, 0x16d1, 0x16d8,
    0x16e0, 0x16e7, 0x16ee, 0x16f6, 0x16fd, 0x1704, 0x170b, 0x1713, 0x171a, 0x1721, 0x1728, 0x1730, 0x1737, 0x173e,
    0x1745, 0x174c, 0x1754, 0x175b, 0x1762, 0x1769, 0x1770, 0x1778, 0x177f, 0x1786, 0x178d, 0x1794, 0x179b, 0x17a2,
    0x17aa, 0x17b1, 0x17b8, 0x17bf, 0x17c6, 0x17cd, 0x17d4, 0x17db, 0x17e2, 0x17e9, 0x17f0, 0x17f7, 0x17fe, 0x1806,
    0x180d, 0x1814, 0x181b, 0x1822, 0x1829, 0x1830, 0x1837, 0x183e, 0x1845, 0x184c, 0x1853, 0x185a, 0x1860, 0x1867,
    0x186e, 0x1875, 0x187c, 0x1883, 0x188a, 0x1891, 0x1898, 0x189f, 0x18a6, 0x18ad, 0x18b3, 0x18ba, 0x18c1, 0x18c8,
    0x18cf, 0x18d6, 0x18dd, 0x18e3, 0x18ea, 0x18f1, 0x18f8, 0x18ff, 0x1906, 0x190c, 0x1913, 0x191a, 0x1921, 0x1928,
    0x192e, 0x1935, 0x193c, 0x1943, 0x1949, 0x1950, 0x1957, 0x195d, 0x1964, 0x196b, 0x1972, 0x1978, 0x197f, 0x1986,
    0x198c, 0x1993, 0x199a, 0x19a0, 0x19a7, 0x19ae, 0x19b4, 0x19bb, 0x19c2, 0x19c8, 0x19cf, 0x19d5, 0x19dc, 0x19e3,
    0x19e9, 0x19f0, 0x19f6, 0x19fd, 0x1a04, 0x1a0a, 0x1a11, 0x1a17, 0x1a1e, 0x1a24, 0x1a2b, 0x1a31, 0x1a38, 0x1a3e,
    0x1a45, 0x1a4b, 0x1a52, 0x1a58, 0x1a5f, 0x1a65, 0x1a6c, 0x1a72, 0x1a79, 0x1a7f, 0x1a86, 0x1a8c, 0x1a93, 0x1a99,
    0x1a9f, 0x1aa6, 0x1aac, 0x1ab3, 0x1ab9, 0x1ac0, 0x1ac6, 0x1acc, 0x1ad3, 0x1ad9, 0x1adf, 0x1ae6, 0x1aec, 0x1af2,
    0x1af9, 0x1aff, 0x1b05, 0x1b0c, 0x1b12, 0x1b18, 0x1b1f, 0x1b25, 0x1b2b, 0x1b32, 0x1b38, 0x1b3e, 0x1b44, 0x1b4b,
    0x1b51, 0x1b57, 0x1b5d, 0x1b64, 0x1b6a, 0x1b70, 0x1b76, 0x1b7d, 0x1b83, 0x1b89, 0x1b8f, 0x1b95, 0x1b9c, 0x1ba2,
    0x1ba8, 0x1bae, 0x1bb4, 0x1bba, 0x1bc1, 0x1bc7, 0x1bcd, 0x1bd3, 0x1bd9, 0x1bdf, 0x1be5, 0x1beb, 0x1bf2, 0x1bf8,
    0x1bfe, 0x1c04, 0x1c0a, 0x1c10, 0x1c16, 0x1c1c, 0x1c22, 0x1c28, 0x1c2e, 0x1c34, 0x1c3a, 0x1c40, 0x1c46, 0x1c4c,
    0x1c52, 0x1c58, 0x1c5e, 0x1c64, 0x1c6a, 0x1c70, 0x1c76, 0x1c7c, 0x1c82, 0x1c88, 0x1c8e, 0x1c94, 0x1c9a, 0x1ca0,
    0x1ca6, 0x1cac, 0x1cb2, 0x1cb8, 0x1cbe, 0x1cc3, 0x1cc9, 0x1ccf, 0x1cd5, 0x1cdb, 0x1ce1, 0x1ce7, 0x1ced, 0x1cf3,
    0x1cf8, 0x1cfe, 0x1d04, 0x1d0a, 0x1d10, 0x1d16, 0x1d1b, 0x1d21, 0x1d27, 0x1d2d, 0x1d33, 0x1d38, 0x1d3e, 0x1d44,
    0x1d4a, 0x1d4f, 0x1d55, 0x1d5b, 0x1d61, 0x1d66, 0x1d6c, 0x1d72, 0x1d78, 0x1d7d, 0x1d83, 0x1d89, 0x1d8e, 0x1d94,
    0x1d9a, 0x1da0, 0x1da5, 0x1dab, 0x1db1, 0x1db6, 0x1dbc, 0x1dc2, 0x1dc7, 0x1dcd, 0x1dd3, 0x1dd8, 0x1dde, 0x1de3,
    0x1de9, 0x1def, 0x1df4, 0x1dfa, 0x1dff, 0x1e05, 0x1e0b, 0x1e10, 0x1e16, 0x1e1b, 0x1e21, 0x1e26, 0x1e2c, 0x1e32,
    0x1e37, 0x1e3d, 0x1e42, 0x1e48, 0x1e4d, 0x1e53, 0x1e58, 0x1e5e, 0x1e63, 0x1e69, 0x1e6e, 0x1e74, 0x1e79, 0x1e7f,
    0x1e84, 0x1e8a, 0x1e8f, 0x1e94, 0x1e9a, 0x1e9f, 0x1ea5, 0x1eaa, 0x1eb0, 0x1eb5, 0x1eba, 0x1ec0, 0x1ec5, 0x1ecb,
    0x1ed0, 0x1ed5, 0x1edb, 0x1ee0, 0x1ee6, 0x1eeb, 0x1ef0, 0x1ef6, 0x1efb, 0x1f00, 0x1f06, 0x1f0b, 0x1f10, 0x1f16,
    0x1f1b, 0x1f20, 0x1f26, 0x1f2b, 0x1f30, 0x1f36, 0x1f3b, 0x1f40, 0x1f45, 0x1f4b, 0x1f50, 0x1f55, 0x1f5a, 0x1f60,
    0x1f65, 0x1f6a, 0x1f6f, 0x1f75, 0x1f7a, 0x1f7f, 0x1f84, 0x1f8a, 0x1f8f, 0x1f94, 0x1f99, 0x1f9e, 0x1fa4, 0x1fa9,
    0x1fae, 0x1fb3, 0x1fb8, 0x1fbd, 0x1fc3, 0x1fc8, 0x1fcd, 0x1fd2, 0x1fd7, 0x1fdc, 0x1fe1, 0x1fe6, 0x1fec, 0x1ff1,
    0x1ff6, 0x1ffb, 0x2000, 0x0};
s32 gUnreadClearedWithElapsedFrames;
S16PointXY gUnusedPointOneOne(1, 1);
