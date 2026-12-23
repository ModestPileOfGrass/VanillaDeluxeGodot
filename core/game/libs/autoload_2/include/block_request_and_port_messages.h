#pragma once

#include "types.h"
#include "block_request_state_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk02048890D {
    /* 00 */ Unk02048890B mUnk_00;
    /* 04 */ s32 mUnk_04;
    union {
        /* 08 */ u32 w;
        /* 08 */ u8 b[4];
        struct {
            /* 08 */ u8 mFirst;
            /* 09 */ Unk02048890B2 mMiddle;
            /* 0b */ u8 mLast;
        } parts;
        /* 08 */ u8 *p;
    } mUnk_08;
    /* 0c */ s16 mUnk_0c;
} Unk02048890D;

typedef struct Unk02048890M {
    /* 00 */ s32 mUnk_00;
    /* 04 */ s32 mUnk_04;
    /* 08 */ u16 mUnk_08;
    /* 0a */ u16 mUnk_0a;
    /* 0c */ u8 mUnk_0c[8];
    /* 14 */ Unk02048890D mUnk_14;
} Unk02048890M;

typedef struct Unk02048c50 {
    /* 00 */ u8 mUnk_00[4];
    /* 04 */ u16 mUnk_04;
    /* 06 */ u8 mUnk_06[6];
    /* 0c */ u32 mUnk_0c;
    /* 10 */ u16 mUnk_10;
    /* 12 */ u16 mUnk_12;
} Unk02048c50;

void ProcessBlockRequestMessage(Unk02048890M *p);
void ProcessPortMessage(Unk02048c50 *a);
void SendNextPendingBlockMessageAndMpData(void);
void ReallocBufferAndSendBlockMessage(Unk02048ed4 *a);
void MoveBlockNodeToFreeList(BlockRequestState *h, Unk02048890N *n);
void MoveBlockNodeToStateThreeList(BlockRequestState *h, Unk02048890N *n);
void MoveBlockNodeToStateTwoList(BlockRequestState *h, Unk02048890N *n);
Unk02048890N *TakeFreeBlockNode(BlockRequestState *h);
void MoveBlockNodeBetweenLists(Unk02048890N **a, Unk02048890N **b, Unk02048890N *c);
Unk02048890N *FindStateTwoBlockNodeByWord04(BlockRequestState *h, s32 a);
Unk02048890N *FindOrTakeStateOneBlockNode(BlockRequestState *h, s32 a, s32 b);
Unk02048890N *FindStateTwoBlockNodeByRange(BlockRequestState *h, s32 a, s32 b);
void RegisterBlockForNode(BlockRequestState *h, Unk02048890N *n, u32 k);

extern const u8 gBlockRegisterZeroBytes[0x20];

#ifdef __cplusplus
}
#endif
