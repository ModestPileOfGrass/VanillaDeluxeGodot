#pragma once

#include "types.h"
#include "ov010/horizontal_quad_mover.h"
#include "ov010/nine_part_quad_object.h"

class BoundedNinePartQuadObject;

class BoundedNinePartQuadObject : public NinePartQuadObject {
public:
    virtual ~BoundedNinePartQuadObject();
    virtual s32 Release();
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL AdvanceNormalState();
    void FlushAndDraw();
    void NopDraw();

    /* 4bc */ Bounds mBounds;
    /* 528 */ BoundedNinePartQuadObjectFn mDrawFunc;
    /* 530 */ s32 mHalfLength;
};
