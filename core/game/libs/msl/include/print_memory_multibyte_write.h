#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*FileReadFunc)(s32 fileHandle, u8 *buffer, u32 *countPtr);

typedef int (*FileWriteFunc)(s32 fileHandle, const u8 *buffer, const u32 *countPtr, u32 lastArg);

typedef int (*FileCloseFunc)(void);

// A C stdio stream: mode bits, the buffer and its position, and mWriteFunc which writes it out.
typedef struct FILE {
    /* 00 */ u32 mWriteFuncFirstArg;
    /* 04 */ u32 mUnk_04_0 : 2;
    /* 04 */ u32 mWriteMode : 3;
    /* 04 */ u32 mBufferMode : 2;
    /* 04 */ u32 mKind : 3;
    /* 04 */ u32 mWideMode : 2;
    /* 04 */ u32 mNoNewlineConversion : 1;
    /* 04 */ u32 mUnk_04_13 : 19;
    /* 08 */ u32 mWriteState : 3;
    /* 08 */ u32 mUnk_08_3 : 29;
    /* 0c */ u8 mUnk_0c;
    /* 0d */ u8 mFailed;
    /* 0e */ u8 mUnk_0e[10];
    /* 18 */ u32 mPosition;
    /* 1c */ u8 *mBuffer;
    /* 20 */ u32 mBufferSize;
    /* 24 */ u8 *mBufferNext;
    /* 28 */ u32 mBufferRemaining;
    /* 2c */ u32 mPositionMask;
    /* 30 */ u32 mUnk_30;
    /* 34 */ u32 mBufferStartPosition;
    /* 38 */ u32 mUnk_38;
    /* 3c */ FileReadFunc mUnk_3c;
    /* 40 */ FileWriteFunc mWriteFunc;
    /* 44 */ FileCloseFunc mUnk_44;
    /* 48 */ u32 mWriteFuncLastArg;
} FILE;

void FileResetBuffer(FILE *stream);

#ifdef __cplusplus
}
#endif
