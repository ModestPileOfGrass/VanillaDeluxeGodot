#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void CARD_TerminateForPulledOut(void);

#ifdef __cplusplus
}
#endif

typedef struct WirelessMessage WirelessMessage;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct WMStatus {
    /* 00 */ u16 mState;
    /* 02 */ u8 mUnk_02[10];
    /* 0c */ u32 mMpFlag;
    /* 10 */ u8 mUnk_10[0x2c];
    /* 3c */ u16 mUnk_3c;
    /* 3e */ u16 mMpRecvBufSize;
    /* 40 */ u8 mUnk_40[0x32];
    /* 72 */ u16 mUnk_72;
    /* 74 */ u8 mUnk_74[8];
    /* 7c */ void *mUnk_7c;
    /* 80 */ u8 mUnk_80[6];
    /* 86 */ u16 mMpReadyBitmap;
    /* 88 */ u8 mUnk_88[0x14];
    /* 9c */ u16 mUnk_9c;
    /* 9e */ u8 mUnk_9e[0x1e];
    /* bc */ u16 mLinkLevel;
    /* be */ u8 mUnk_be[8];
    /* c6 */ u16 mUnk_c6;
    /* c8 */ u8 mUnk_c8[0x30];
    /* f8 */ u16 mMaxEntry;
    /* fa */ u8 mUnk_fa[0x88];
    // Bit n is set while child n is connected.
    /* 182 */ u16 mConnectedChildren;
    /* 184 */ u8 mUnk_184[4];
    // This station's number: 0 for the parent.
    /* 188 */ u16 mOwnMemberIndex;
    /* 18a */ u8 mUnk_18a[0x636];
} WMStatus;

typedef struct Unk0206f558P {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u16 mUnk_02;
    /* 04 */ u16 mUnk_04;
    /* 06 */ u16 mUnk_06;
    /* 08 */ void *mUnk_08;
    /* 0c */ u32 mUnk_0c;
    /* 10 */ u16 mUnk_10;
    /* 12 */ u16 mUnk_12;
    /* 14 */ u8 mUnk_14[6];
    /* 1a */ u16 mUnk_1a;
    /* 1c */ void *mUnk_1c;
    /* 20 */ u16 mUnk_20;
    /* 22 */ u16 mUnk_22;
    /* 24 */ u8 mUnk_24[0x18];
    /* 3c */ u16 mUnk_3c;
    /* 3e */ u8 mUnk_3e[2];
    /* 40 */ u16 mUnk_40;
    /* 42 */ u16 mUnk_42;
} Unk0206f558P;

// Called with the message of the port; each user reads it through its own view of it (for example data sharing, ROM
// archive, MP link, multiboot).
typedef void (*WirelessPortCallback)(void *portMessage);

typedef struct WMArm9Buf {
    /* 000 */ void *mWM7;
    /* 004 */ WMStatus *mStatusArea;
    /* 008 */ u32 mIndBuf;
    // Set once at initialization, after mStatusArea; only used to place mMessageArea.
    /* 00c */ void *mRequestArea;
    /* 010 */ WirelessMessage *mMessageArea;
    /* 014 */ u16 mDmaNo;
    /* 016 */ u16 mScanOnlyFlag;
    /* 018 */ void (*mCommandCallbacks[0x2c])(void *a);
    /* 0c8 */ void (*mIndicationCallback)(void *a);
    /* 0cc */ WirelessPortCallback mPortCallbacks[16];
    /* 10c */ void *mPortCallbackArgs[16];
    /* 14c */ u32 mUnk_14c;
    /* 150 */ u16 mUnk_150;
} WMArm9Buf;

extern WMArm9Buf *wm9buf;

s32 CARD_IsPulledOut(void);
void CARD_SetPulledOutCallback(s32 (*a)(s32 a));
void CARDi_PulledOutCallback(u32 a, u32 b, s32 c);
void CARD_InitPulledOutCallback(void);
u16 GetMpAidBitmap(void);
u16 WM_GetConnectedAIDs(void);
u16 WM_GetAID(void);

#ifdef __cplusplus
}
#endif
