#pragma once
#include "types.h"

class ScriptedCursor;

extern u8 gIsMapPaused;
extern u8 gIsCharacterModelDrawn;
extern u8 gIsWorldMapTimerExpired;
extern u8 gIsScrolling;
extern u8 gWindowDrawMode;
extern u8 gIsRequirementMet;
extern u8 gDisplayedValueDrawMode;
extern u8 gSelectedChoiceIndex;
extern u8 gUnreadRoamingKind;
extern u8 gIsTargetFromCameraHorizontal;
extern u8 gBuildingIndex;
extern u8 (*gCurrentRoamingEntries)[2];
extern u16 gTexPlttBase;
extern u8 gFlyOffStage;
extern u8 gIsSubBlendFadeRequested;

#define WORLD_MAP_PATH_BIT_ZERO_ALPHA 1

#define WORLD_MAP_PATH_BIT_COUNT_GATED 2

#define WORLD_MAP_PATH_BIT_FREEZES_ANIMATION 4

typedef struct WorldMapPath {
    /* 00 */ u8 mAnimationIndex;
    /* 01 */ u8 mRequiredCount;
    /* 02 */ u8 mBits;
    /* 03 */ u8 pad_03;
} WorldMapPath;

extern WorldMapPath *gCurrentPaths;

struct LoadedFile;

#define WORLD_MAP_NODE_EXIT_LIST_END 0xff

#define WORLD_MAP_EXIT_BIT_NOT_RANDOM_CHOICE 0x10

#define WORLD_MAP_EXIT_BIT_CURSOR_REVERSED 0x40

typedef struct WorldMapNodeExit {
    BOOL IsExitAndPathBitsMatching();
    BOOL IsDestinationNodeBitsMatching();
    /* 00 */ u8 mDestinationNodeIndex;
    /* 01 */ u8 mPathIndex;
    /* 02 */ u16 mExitBits;
} WorldMapNodeExit;

#define WORLD_MAP_NODE_BIT_HAS_COURSE_BITS 1

#define WORLD_MAP_NODE_BIT_FIRST_SCRIPT 2

#define WORLD_MAP_NODE_BIT_SECOND_SCRIPT 4

#define WORLD_MAP_NODE_BIT_DRAWS_MAP_POINT 8

#define WORLD_MAP_NODE_BIT_NEXT_WORLD_TRAVEL 0x10

#define WORLD_MAP_NODE_BIT_THIRD_SCRIPT 0x20

#define WORLD_MAP_NODE_BIT_FOURTH_SCRIPT 0x40

#define WORLD_MAP_NODE_BITS_ANY_SCRIPT 0x66

#define WORLD_MAP_NODE_BIT_SETS_BRIDGE_STATE 0x80

#define WORLD_MAP_NODE_BIT_COUNTS_OPEN_EXITS 0x100

// Values of WorldMapNode.mKind for which the world map files select a tower or a castle building by building index.
#define WORLD_MAP_NODE_KIND_TOWER_FIRST 13

#define WORLD_MAP_NODE_KIND_CASTLE_FIRST 14

#define WORLD_MAP_NODE_KIND_TOWER_SECOND 21

#define WORLD_MAP_NODE_KIND_CASTLE_SECOND 22

// Value of WorldMapNode.mKind whose entries have the 0x80 flag bit counted by CountFirstHighBitsAndCombineFlags to
// decide PROGRESS_FLAG_FIRST_KIND_HIGH_SET.
#define WORLD_MAP_NODE_KIND_FIRST_KIND_HIGH_SET 0x10

// Value of WorldMapNode.mKind of a kinoko position node whose kinoko flags are set only once
// PROGRESS_FLAG_CHOICE_STARTED is set.
#define WORLD_MAP_NODE_KIND_CHOICE_GATED_KINOKO 23

typedef struct WorldMapNode {
    /* 00 */ WorldMapNodeExit *mRecords;
    /* 04 */ u16 mFlatItemIndex;
    /* 06 */ u8 mCameraNodeIndex;
    /* 07 */ u8 mKind;
    /* 08 */ u16 mBits;
    /* 0a */ u8 pad_0a[2];
} WorldMapNode;

extern WorldMapNode *gCurrentNodes;
