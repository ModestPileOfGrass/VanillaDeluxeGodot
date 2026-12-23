#pragma once

#include "types.h"

struct OamSourceEntry;
struct KindTableRecord;

// Results of ComputeRepeatKindAndTopValues from the counts of equal dice; the index of
// gSlotCountMultiplierByRepeatKind.
#define DICE_REPEAT_KIND_NONE 0

#define DICE_REPEAT_KIND_ONE_PAIR 1

#define DICE_REPEAT_KIND_TWO_PAIRS 2

#define DICE_REPEAT_KIND_THREE_EQUAL 3

#define DICE_REPEAT_KIND_THREE_AND_PAIR 4

#define DICE_REPEAT_KIND_FOUR_EQUAL 5

#define DICE_REPEAT_KIND_FIVE_EQUAL 6

extern u16 gDieImageIndices[];

extern OamSourceEntry *gDieImages[];

u8 ComputeWeightedPickAndLowerWeight(void);

extern KindTableRecord gDiceSceneRecord;

class Die;

extern OamSourceEntry **gValueImageLists[];

extern s32 gValueWeights[];

extern s32 gSlotCountMultiplierByRepeatKind[];

BOOL SortByRepeatsAndSetTargets(Die *dice);

void SetAllValueWeights(s32 weight);

class Process;

class DiceScene;

Process *CreateDiceScene(void);
