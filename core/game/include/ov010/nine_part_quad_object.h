#pragma once

#include "types.h"
#include "ov010/carrying_segment_chain.h"

class ReactiveObject;

class NinePartQuadObject : public ReactiveObject {
public:
    virtual ~NinePartQuadObject();
    virtual s32 TryInitOnCreate();
    virtual BOOL TryCreateModelsOrLocateTexture();
    void SetupSizeFromUnits(s32 lengthUnits, s32 heightUnits);

    /* 3f4 */ NinePartQuad mNinePartQuad;
};

BOOL LoadNinePartQuadFilesWrapper(void);
