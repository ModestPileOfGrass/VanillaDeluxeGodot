#pragma once

#include "types.h"
#include "ov010/horizontal_quad_mover.h"

struct ProcessKindRecord;

class Process;

BOOL LoadKuruma3FilesAndKurumaLiftNsbtx(void);

Process *CreateWheelLift(void);

extern ProcessKindRecord gWheelLiftRecord;

// WheelLift: kuruma is Japanese for a car or cart, from the names of its model and texture files.
class WheelLift : public ZIndexReactiveObject {
public:
    virtual ~WheelLift() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    void JumpRidersBelowLimit();
    void AddLinesToList();
    void UpdateLineOffsets();
    void DrawLineQuads();
    void UpdateLinePointsFromOwner();
    void RemoveLinesFromList();
    void InitLines(s32 sizeIndex);

    /* 3f4 */ ModelRender mModel;
    /* 484 */ ThreePartQuad mThreePartQuad;
    /* 4b8 */ AngleLine mLines[3];
    /* 608 */ Vector mQuadOffset;
    /* 618 */ s32 mQuadLength;
    /* 61c */ s16 mAngle;
    /* 61e */ s16 mAnglePerCall;
    /* 620 */ u8 mRadius;
    /* 621 */ u8 mIsLarge;
    /* 622 */ u8 pad_622[2];
};

extern const u8 gWheelRadii[4];
extern const s16 gAnglesPerCall[2][2];
extern const u32 gModelFileIds[2];
extern const s32 gLineHalfLengths[2];
extern const s32 gQuadOffsetsHorizontal[2];
extern const s32 gQuadLengths[2];
