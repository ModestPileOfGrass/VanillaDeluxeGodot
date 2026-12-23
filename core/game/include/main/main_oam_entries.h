#pragma once
#include "autoload_2/sine_table.h"
#include "types.h"

class PlaneVector;

struct OamMatrixRecord;


struct OamSourceEntry;

struct RotationCenter;

extern s32 gCurrentSlot;
extern s32 gViewTop[];
extern s32 gInverseZoomX;
extern s32 gInverseZoomY;
extern s32 gMainMatrixRecordCount;
extern PlaneVector gMatrixInverseScales[4];
extern u16 gMainRemainingEntryCount;
extern u16 gMainSecondNextIndex;
extern u16 gMainFirstNextIndex;
extern u16 gSubSecondNextIndex;
extern u16 gSubRemainingEntryCount;
extern u16 gSubFirstNextIndex;

BOOL AddMainOamEntriesRotatedScaled(OamSourceEntry *sourceEntry, s32 offsetX, s32 offsetY, s32 flags, u8 addend,
                                    u8 listRecordIndex, s32 *scale, s32 matrixIndex, s32 angle,
                                    RotationCenter *rotationCenter, u8 singleEntryBits);

BOOL AddMainOamEntriesWithMatrix(OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow, s32 flags, u8 addend,
                                 u8 listRecordIndex, s32 *matrixValues, s32 matrixIndex, u8 optionBits);

BOOL AddMainOamEntriesUnscaled(OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow, s32 flags, u8 addend,
                               u8 listRecordIndex, u8 optionBits);

void AddMainOamEntriesScrolled(OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow, u8 flags, u8 addend,
                               u8 listRecordIndex, PlaneVector *scale, u16 angle, RotationCenter *rotationCenter,
                               u8 optionBits);

BOOL AddMainOamEntriesWithScale(OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow, s32 flags, u8 addend,
                                u8 listRecordIndex, PlaneVector *scale, u16 angle, RotationCenter *rotationCenter,
                                u8 optionBits);

struct OamSourceEntry;

extern u8 gMatrixFlipBits[];
extern const u32 gOamFillWords[2];
extern u32 gMainPrevMatrixRecordCount;

extern "C" {
void BuildAndUploadOam(void);
void ResetOamBuffers(void);
void NopBeforeSetWrapPositionFunc(void);
}

void RefreshZoomAndFourMatrices(void);

extern OamSourceEntry gMainEntryPool[128];
extern OamSourceEntry gSubEntryLists[8];
extern OamMatrixRecord gMainOamRecords[128];
extern OamMatrixRecord gSubOamRecords[128];
extern OamSourceEntry gSubEntryPool[128];
extern u32 gSavedObjVramLoadOffset;
