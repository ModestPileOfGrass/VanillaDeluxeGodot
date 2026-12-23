#pragma once

#include "types.h"
#include "file_archive_access.h"

typedef struct ParentParameter ParentParameter;

extern ParentParameter gParentParameter;

struct Unk0208c3c0;

typedef struct ChildRecord {
    u8 mUnk_00[22];
    u8 mUnk_16[6];
    u16 mUnk_1c;
} ChildRecord;
extern ChildRecord gChildRecords[3];
extern u8 gParentDescriptionBuffer[];
extern ParticipantRecord gParticipantRecords[4];
extern u8 gSendBuffer[];
extern u8 gDataSharingDataSet[];
extern u8 gReceiveBuffer[];
extern Unk0208c3c0 gBlockReadThreadWork;

typedef struct WMDataSharingInfo WMDataSharingInfo;

extern WMDataSharingInfo gDataSharingInfo;
extern u8 gWirelessInitWork[];
