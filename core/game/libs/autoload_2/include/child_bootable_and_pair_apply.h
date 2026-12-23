#pragma once

#include "types.h"
#include "wireless_link_control.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk0204a1ccB {
    /* 00 */ u8 mUnk_00;
    /* 01 */ u8 mUnk_01;
    /* 02 */ u16 mUnk_02[10];
    /* 16 */ u16 mUnk_16[7];
} Unk0204a1ccB;

typedef struct Unk0204a1ccC {
    /* 00 */ u8 mUnk_00;
    /* 01 */ u8 mUnk_01;
    /* 02 */ u8 mUnk_02[2];
    /* 04 */ u16 mUnk_04[10];
    /* 18 */ u16 mUnk_18;
    /* 1a */ u8 mUnk_1a[0x3a];
} Unk0204a1ccC;

typedef struct Unk0204a1ccE {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u16 mUnk_02;
    /* 04 */ u16 mUnk_04;
    /* 06 */ u16 mUnk_06;
    /* 08 */ u16 mUnk_08;
    /* 0a */ u16 mUnk_0a;
} Unk0204a1ccE;

BOOL AreMultiBootChildrenBootable(void);
void ApplyPairTwoAndMoveChildBit(s32 a);
void ApplyPairZeroAndForgetChild(s32 a);
void ApplyPairOneOrDropChild(s32 a);
BOOL TryRegisterMultiBootFile(const u8 **a);
void StartMultiBootParentAndRegisterFile(const u8 **a, u16 b);
void SetupMultiBootParent(s32 a, s32 b);
BOOL TryEndWireless(void);
BOOL TryStepDataSharing(u8 *a);
s32 GetSharedDataAddress(s32 a);
void SetConnectMessageCallback(s32 a);
BOOL TryConnectToParent(s32 kind, void *parentDescription);
BOOL TrySetupParentParameter(s32 kind, u16 groupId, u16 channel);
void ProcessInitializeMessage(WirelessMessage *a);
BOOL TryInitializeWireless(void);
void HaltOnIndicationCode(Unk0204a1ccE *a);
BOOL ClearWirelessSizesAndInitialize(void);
s16 PickRandomChannelFromMask(u16 a);
u16 PickChannelFromLowestMeasured(void);
s32 StartChannelMeasurement(void (*messageHandler)(void *), s32 channel);
void ProcessMeasureChannelMessage(Unk0204a1ccE *a);

#ifdef __cplusplus
}
#endif
