#pragma once

#include "types.h"
#include "autoload_2/process_create_delete.h"

class TiledPartQuadBar;

struct TiledPartQuadBarCreationBits {
    u32 mLengthInTiles : 8;
    u32 mSplitTileCount : 8;
    u32 mKind : 6;
    u32 mSetIndex : 2;
    u32 pad_18 : 4;
    u32 mDirection : 2;
    u32 pad_1e : 1;
    u32 mSlotIndex : 1;
};

union TiledPartQuadBarCreationView {
    u32 mWord;
    TiledPartQuadBarCreationBits mFields;
};

extern u16 gPartQuadBarFirstPartKinds[];
extern u16 gPartQuadBarLastPartKinds[];
extern ProcessKindRecord gKindRecord211;
