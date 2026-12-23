#pragma once

#include "types.h"
#include "ov010/horizontal_quad_mover.h"
#include "ov090/mushroom_drawers.h"

struct ProcessKindRecord;

class Process;

BOOL LoadSeesawMushroomFiles(void);

Process *CreateSeesawMushroom(void);

extern ProcessKindRecord gSeesawMushroomRecord;

// SeesawMushroom: kinoko is Japanese for mushroom, as in the I_kinoko_ashib_s.nsbtx texture file.
class SeesawMushroom : public ZIndexReactiveObject {
public:
    SeesawMushroom() {}
    virtual ~SeesawMushroom() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    s32 ComputeRiderAccelerationOrHold();
    s32 ComputeRestoringAcceleration();
    void RefreshLinesAtAngle(u16 angle);

    /* 3f4 */ AngleLine mLines[3];
    /* 544 */ SeesawMushroomDrawer mDrawer;
    /* 6c4 */ Vector mDrawPos;
    /* 6d4 */ PlaneVector mLineCenter;
    /* 6e0 */ s32 mHalfWidth;
    /* 6e4 */ s16 mAngleSpeed;
    /* 6e6 */ s16 mAngle;
    /* 6e8 */ u8 mTimer;
    /* 6e9 */ u8 pad_6e9[3];
};
