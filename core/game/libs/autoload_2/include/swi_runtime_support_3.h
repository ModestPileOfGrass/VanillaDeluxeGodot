#pragma once

#include "types.h"

typedef struct Unk0207e614 Unk0207e614;
typedef struct Unk0207e614F Unk0207e614F;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk0207e74cP {
    /* 00 */ u32 mUnk_00;
    /* 04 */ u32 mUnk_04;
    /* 08 */ u32 mUnk_08;
    /* 0c */ u32 mUnk_0c;
    /* 10 */ u32 mUnk_10;
    /* 14 */ u32 mUnk_14;
} Unk0207e74cP;

typedef struct Unk0207e74cR {
    /* 00 */ void *mUnk_00;
    /* 04 */ u32 mUnk_04;
    /* 08 */ void (*mUnk_08)(void *a, s32 b);
} Unk0207e74cR;

u32 ScanCodesUntilThirteenAndFillRecord(Unk0207e614 *a, Unk0207e614F *b);
s32 MatchAnyEncodedTypeInList(u32 a, u32 *b);
void RunCodeStreamStoreRecordAndJump(Unk0207e614 *a, Unk0207e614F *b, u32 *c, u32 d);
u8 *FindCodeMatchingTypeString(Unk0207e614 *a, Unk0207e614F *b, u32 *c);
void StoreObjectRecordAtFrameOffset(Unk0207e614 *a, s32 b, s32 c);
void ContinueRethrowFromSavedFrame(Unk0207e614 *a);
void __end__catch(Unk0207e74cR *a);
u8 *ReadSignedVariableLengthValue(u8 *a, u32 *b);
u8 *ReadUnsignedVariableLengthValue(u8 *a, u32 *b);
s32 SwiReadBytes(s32 fileHandle, u8 *buffer, u32 *countPtr);
s32 SwiWriteBytes(s32 fileHandle, const u8 *buffer, const u32 *countPtr, u32);
s32 SwiCloseFile(void);

#ifdef __cplusplus
}
#endif
