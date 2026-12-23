#pragma once

#include "types.h"

class Process;

Process *CreatePaddleBallScene(void);

struct KindTableRecord;
extern const u16 gFirstTileCycleChars[];
extern const u16 gSecondTileCycleChars[];
extern const u16 gFirstTileCycleFrameCounts[];
extern const u16 gSecondTileCycleFrameCounts[];
extern const u16 gThirdTileCycleChars[];
extern const u16 gThirdTileCycleFrameCounts[];
extern const u16 gFourthTileCycleFrameCounts[];
extern const u16 gFourthTileCycleChars[];
extern const s32 gFirstPalette[];
extern const s32 gSecondPalette[];
extern const s32 gThirdPalette[];
extern const s32 gFourthPalette[];
extern s32 gPaddleBallSceneArchiveSlots[];
extern KindTableRecord gPaddleBallSceneRecord;
extern u8 gFirstSetMovingImageIndices[];
extern u8 gSecondSetMovingImageIndices[];
extern u8 gBallMovingImageFrameCounts[];
extern u8 gBallImageFrameCountsOfGroup1[];
extern u8 gSecondSetImageIndicesOfGroup1[];
extern u8 gFirstSetImageIndicesOfGroup2[];
extern u8 gSecondSetImageIndicesOfGroup2[];
extern u8 gFirstSetImageIndicesOfGroup1[];
extern u8 gBallImageFrameCountsOfGroup2[];
extern u8 gBallRemovalImageFrameCounts[];
extern u8 gFirstSetRemovalImageIndices[];
extern u8 gSecondSetRemovalImageIndices[];
extern u8 gFirstSetMissedImageIndices[];
extern u8 gSecondSetMissedImageIndices[];
extern u8 gBallMissedImageFrameCounts[];
