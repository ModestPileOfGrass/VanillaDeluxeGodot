#pragma once

#include "types.h"
#include "block_transfer_replies.h"

class Process;

class PlaneVector;

class Vector;

struct ObjectTreeLink;

struct ObjectLink;

struct LinkList;

struct ObjectTree;

struct TreeLink {
    ObjectTreeLink *ComputeNextLinkAfterSubtree();
    ObjectTreeLink *ComputeNextLinkDepthFirst();
    /* 00 */ ObjectTreeLink *mParent;
    /* 04 */ ObjectTreeLink *mFirstChild;
    /* 08 */ ObjectTreeLink *mPrevSibling;
    /* 0c */ ObjectTreeLink *mNextSibling;
};

extern "C" {
extern u16 gAngleByRatioTable[];
extern s32 gElapsedFrames;
extern s32 gUnreadClearedWithElapsedFrames;

s32 _fflt(s32 a);
s32 _fls(s32 a, s32 b);
}

u32 DecrementWordUnlessZero(u32 *counter);

u16 DecrementHalfwordUnlessZero(u16 *counter);

s16 DecrementSignedHalfwordUnlessZero(s16 *counter);

u8 DecrementByteUnlessZero(u8 *counter);

s8 DecrementSignedByteUnlessZero(s8 *counter);

BOOL ApproachTargetAngle(s16 *value, s16 target, s16 amount);

BOOL ApproachTargetValue(s32 *value, s32 target, s32 amount);

BOOL ApproachTargetValue2(s32 *value, s32 target, s32 amount);

BOOL ApproachTargetValueHalfword(s16 *value, s32 target, s32 amount);

BOOL ApproachTargetValueByte(u8 *value, s32 target, s32 amount);

void ApproachTargetAngleByDivisorNoMin(s16 *angle, s32 target, s32 divisor, s32 maxStep);

s32 ApproachTargetAngleByDivisor(s16 *angle, s32 target, s32 divisor, s32 maxStep, s32 minStep);

BOOL IsValueBetweenInclusive(s32 value, s32 firstEnd, s32 secondEnd);

s32 ComputeAbsoluteAngleDifference(s32 angle, s32 otherAngle);

void ApproachTargetValueByFractionNoMin(s32 *value, s32 target, s32 fraction, s32 maxStep);

s32 ApproachTargetValueByFraction(s32 *value, s32 target, s32 fraction, s32 maxStep, s32 minStep);

void ClearTreeLinks(TreeLink *link);

TreeLink *ClearTreeLinksAndReturnLink(TreeLink *link);

s16 ComputeAngleFromComponents(s32 firstComponent, s32 secondComponent);

void ClearElapsedFramesAndWord(void);

s16 ComputeAngleToPointXZ(Vector *startPoint, Vector *endPoint);

BOOL ApproachTargetPairByDistance(PlaneVector *position, PlaneVector *target, s32 distance);

BOOL ApproachTargetVectorByDistance(Vector *position, Vector *target, s32 distance);

void ApproachTargetPairByFractionNoMin(PlaneVector *position, PlaneVector *target, s32 fraction, s32 maxLength);

// LinkList: first and last link of a doubly linked list; the front insert and the back insert set them.
struct LinkList {
    ObjectLink *FindLinkByObjectId(s32 objectId);
    BOOL AddToFront(ObjectLink *link);
    BOOL AddToBack(ObjectLink *link);
    BOOL Remove(ObjectLink *link);
    BOOL AddAfterOrToFront(ObjectLink *link, ObjectLink *anchorLink);
    /* 00 */ ObjectLink *mUnk_00;
    /* 04 */ ObjectLink *mLastLink;
};

struct ObjectTreeLink : public TreeLink {
    ObjectTreeLink(Process *o) {
        ClearTreeLinksAndReturnLink(this);
        mOwner = o;
    }
    /* 10 */ Process *mOwner;
};
