#pragma once

#include "types.h"

s32 ComputeSoundPanFromCenterX2(s32 fixedX);

void StartSoundSeqWithPanFromX(s32 offsetTableIndex, s32 seqIndex, s32 fixedX);

void SetupSubObjAndBgBanks(void);

void UploadSubOamEntries(void);

void InitSubOamEntries(void);

void SetupSubObjBanksAndCapture(void);

void SetupSubBgBanksAndCapture(void);
