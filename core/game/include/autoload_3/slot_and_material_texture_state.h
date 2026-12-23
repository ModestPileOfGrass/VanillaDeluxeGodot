#pragma once

#include "types.h"

class SlotPlayer;

extern u8 gUnwrittenExecuteGateFlag;
extern s32 gSlotCount;
extern s32 gSlotMask;
extern u8 gHasDeathStarted[4];
extern s32 gIsAimRequested;
extern s16 gGaugeValues[2];
extern s32 gIsSurpriseRequested;
extern s16 gUnreadSlotValues[2];
extern u8 gSlotStoredPowers[4];
extern s16 gInvincibleTimers[2];
extern u8 gSlotCharacters[4];
extern s16 gColorTimers[2];
extern s8 gSlotPowers[4];
extern s32 gLifeRemovalCounts[2];
extern s32 gSlotSignals[2];
extern SlotPlayer *gObjectBySlot[2];
extern s32 gCollectedCoinCounts[2];
extern s32 gStarCoinCounts[2];
extern u32 gCoinCounts[2];
extern u32 gScores[2];
extern s32 gClaimedCountPositions[2];
extern s32 gReachedCountPositions[2];
extern s32 gLivesRemaining[2];
extern s32 gMoveTargetPos[3];
extern s32 gAimPos[3];
extern u16 gMatTexPlttBaseTable[12];
extern s32 gJumpPressedHistory[2][4];
extern s32 gJumpDownHistory[2][4];
extern s32 gMatTexImageParamTable[32];
