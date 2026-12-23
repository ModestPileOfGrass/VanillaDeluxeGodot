#pragma once
#include "types.h"

struct OamSourceEntry;
extern u8 gUnreadIsPopupScreenSaved;
extern s32 gCurrentEntryIndex;
extern s32 gPickedPlainRecordIndex;

void StartSound(s32 soundId);
void StopMusic(s32 frameCount);

s32 GetStartPressedBit(s32 entryIndex);

void ClearUnreadSoundEngineByte(void);
void StartMusicOrStopIfNegative(s32 musicId);
void AddOamEntriesToSecondListEx(OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow, s32 upperField,
                                 s32 lowerField);
