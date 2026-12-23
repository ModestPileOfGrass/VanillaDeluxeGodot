#pragma once

#include "types.h"

BOOL LoadStaffrollAndEndFiles(void);

void DrawChoicePanelByState(void);
void AdvanceFadeAndSelectionState(void);
void FreeMessageFile(void);
void InitStateAndLoadObjFiles(void);

s32 ComputeFirstFlaggedTextureEntry(void);
s32 ComputeNextFlaggedTextureEntry(s16 previousIndex);

u8 ComputeFlaggedEntryParity(s16 rowIndex);

struct NNSG3dResMdl;

void UploadModelTextureAndPalette(NNSG3dResMdl *model, const char *materialName, u8 *textureData, u32 textureSize,
                                  u8 *plttData, s32 plttSize);

void DrawQuadWithModelTexture(s32 zTranslation, NNSG3dResMdl *model, u32 textureOffset, u32 paletteOffset);
void StartChoicePanelAndSetProgressFlag(void);

class Process;

struct NNSG3dResDict;

class ChoicePanel;

class StaffrollAndEnd;

typedef struct QueuedUpload {
    /* 00 */ s32 mVramOffset;
    /* 04 */ u8 *mData;
    /* 08 */ s32 mSize;
    /* 0c */ u8 mKind;
    /* 0d */ u8 pad_0d[3];
} QueuedUpload;

extern s32 gFadeTimer;
extern ChoicePanel gOptionChoicePanel;

s32 GetMaterialIndexByName(NNSG3dResMdl *model, const char *name);
s32 GetDictionaryIndexByName(NNSG3dResDict *dict, const u8 *name);

void UploadTexturePalette(const void *src, u32 offset, u32 size);
void UploadTexture(const void *src, u32 offset, u32 size);

BOOL IsTextureEntryFlagged(s32 rowIndex);

void SetTextureEntryFlag(s32 rowIndex, s32 isSet);
void SetTextureEntryFlagOn(s32 rowIndex);
void SetTextureCountAndFrameCount(s32 count);
void RefreshTextureCountsFromFlags(void);
void CreateLinesCanvasWithLayout(s32 layoutId, s32 useOptionsLayout);
void StartLinesWithTimer(void);
void StartLinesWithTimerAndFlag(void);
void StartOptionsWithSecondSelected(void);
void StartOptionsWithFirstSelected(void);

BOOL LoadEndKpjrFiles(void);

BOOL LoadEndKpFiles(void);

BOOL LoadStaffrollFiles(void);

Process *CreateStaffrollAndEnd(void);

extern u8 gSelectedOptionIndex;

#define CHOICE_PANEL_STATE_FADE_IN_UNTIL_TIMER 4

#define CHOICE_PANEL_STATE_FIRST_SELECTED 5

#define CHOICE_PANEL_STATE_SECOND_SELECTED 6

#define CHOICE_PANEL_STATE_TIMER_THEN_WRITE_SLOT 7

#define CHOICE_PANEL_STATE_TIMER_THEN_PRESS 8

#define CHOICE_PANEL_STATE_FADE_OUT_REQUESTED 9

extern u8 gChoicePanelState;
extern s32 gChoicePanelTimer;
extern void *gMessageFileBlock;
