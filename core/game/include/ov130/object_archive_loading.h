#pragma once

#include "types.h"

void SetupSoundGroup5Callback(s32 unusedArgument);

s32 QueueNextObjectArchiveLoad(void);

void LoadNextObjectArchivesAndSoundGroup(s32 unusedArgument);
void SetupSoundGroupByCode(s32 musicId);

BOOL TryEndWirelessResetAndRequestTitle(void);

void ResetMenuArchivesAndSound(void);

extern u8 gPickedLevelImageGroupPlusOne;
extern u16 gObjectIdToRequest;
extern u8 gIsValueTableWriteRequested;
extern u16 gPickedObjectId;
extern s32 gSelectedEntryGroup;
extern s32 gUnreadClearedAtMenuArchivesReset;
