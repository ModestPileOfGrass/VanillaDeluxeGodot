#pragma once

#include "autoload_2/sine_table.h"
#include "types.h"
#include "main/plane_vector.h"

class PlaneVector;

class PointLine;


extern PointLine *gListHead;

extern PointLine *gListTail;

extern "C" {}

class Vector;

class PointLine;

class ThreePartLine;

class CircleLine;

class LineAttachment;

class TileContact;

class ReactiveObject;
class ColliderObject;

class WorldObject;

typedef s32 (LineAttachment::*LineAttachmentSnapFn)(PointLine *, s32, s32, s32);

typedef s32 (LineAttachment::*LineAttachmentSnapHandlerFn)(PointLine *, s32, u32, s32, s32);

#define LINE_ATTACHMENT_FLAG_NOT_CARRIED 4

#define LINE_ATTACHMENT_FLAG_NO_THREE_PART_LINE 2

#define LINE_ATTACHMENT_FLAG_X_NOT_CARRIED 8

#define LINE_ATTACHMENT_LAYER_ANY 0xff

class LineAttachment {
public:
    LineAttachment();
    virtual ~LineAttachment();
    void InitOwner(ColliderObject *owner, u8 layer);
    void SetupPosition(Vector *position, u8 layer);
    void SetLine(PointLine *line);
    PointLine *GetLineOrFoundLine();
    BOOL TryFindLine(BOOL topResult, BOOL lineFlags, BOOL extendEnds);
    BOOL TryKeepFoundLine(BOOL topResult, BOOL lineFlags, BOOL extendEnds);
    void ClearFoundLine();
    BOOL TryAttachToFoundLine();
    void RefreshAngle(s16 angle, u32 lineBits);
    u16 GetLineBits(u16 mask);
    BOOL IsWithinDistanceOfLineEnd(s32 maxDistance, s32 fromStart);
    BOOL TrySnapToFlatLineWithBounds(PointLine *line, s32 topResult, s32 lineFlags, s32 wrapOffset);
    BOOL TrySnapToCircleLowerHalf(CircleLine *line, s32 topResult, s32 lineFlags, s32 wrapOffset);
    BOOL TrySnapToCircleUpperHalf(CircleLine *line, s32 topResult, s32 lineFlags, s32 wrapOffset);
    BOOL TrySnapToThreePartLine(ThreePartLine *line, s32 topResult, s32 lineFlags, s32 wrapOffset);
    BOOL TrySnapToLineByKind(PointLine *line, BOOL topResult, BOOL lineFlags, BOOL extendEnds);
    BOOL TrySnapToLineByKindWithWrap(PointLine *line, BOOL topResult, BOOL lineFlags, BOOL extendEnds);
    BOOL TrySnapToSlopedLine(PointLine *line, BOOL topResult, u32 lineFlags, BOOL wrapOffset, BOOL extendEnds);
    BOOL TrySnapToRotatedLine(PointLine *line, BOOL topResult, u32 lineFlags, BOOL wrapOffset, BOOL extendEnds);

    /* 04 */ ColliderObject *mOwner;
    /* 08 */ Vector *mPosition;
    /* 0c */ LineAttachment *mNextObject;
    /* 10 */ PointLine *mLine;
    /* 14 */ PointLine *mFoundLine;
    /* 18 */ TileContact *mTileContact;
    /* 1c */ PlaneVector mCenterOffset;
    /* 28 */ s32 mLineDistance;
    /* 2c */ s16 mAngle;
    /* 2e */ u8 pad_2e[2];
    /* 30 */ u8 mLayer;
    /* 31 */ u8 mLineKind;
    /* 32 */ u8 mAttachFlags;
    /* 33 */ u8 mPositionOnly;
};

typedef BOOL (LineAttachment::*ThreePartSnapFn)(ThreePartLine *, s32, s32, s32);

typedef BOOL (LineAttachment::*CircleSnapFn)(CircleLine *, s32, s32, s32);

typedef BOOL (LineAttachment::*FlatSnapFn)(PointLine *, s32, s32, s32);

struct LineSnapHandlers {
    LineAttachmentSnapHandlerFn mSnapHandlers[4][2];
    ThreePartSnapFn mThreePartHandlers[2];
    CircleSnapFn mCircleHandlers[4];
    FlatSnapFn mFlatHandler;
    u8 pad_78[8];
};

extern LineSnapHandlers gLineSnapHandlers;

void SetHandler(s32 handlerIndex);


extern PointLine *gLineAttachmentPointLine;

extern s32 gMaxLineAttachY;

extern LineAttachmentSnapFn gHandler;

extern LineAttachmentSnapFn gHandlers[];

extern "C" {}
