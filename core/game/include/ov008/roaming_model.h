#pragma once

#include "types.h"
#include "main/second_startup_screen.h"

class Process;

class NodeTileWriter;
class NodeCursor;
class PlayerNodeMarker;
class NodeMarker;
class BlinkTimers;

typedef struct NodeTileEntry {
    /* 00 */ u32 mPathMask;
    /* 04 */ const u16 (*mTilePairs)[2];
    /* 08 */ u8 mPairCount;
    /* 09 */ u8 pad_09[3];
} NodeTileEntry;

typedef struct NodeEntrySet {
    /* 00 */ const NodeTileEntry **mEntries;
    /* 04 */ u8 mEntryCount;
    /* 05 */ u8 pad_05[3];
} NodeEntrySet;

typedef struct NodePosition {
    /* 00 */ s16 mX;
    /* 02 */ s16 mY;
} NodePosition;

typedef struct NodePositionTable {
    /* 00 */ const NodePosition *mPositions;
    /* 04 */ u8 mPositionCount;
    /* 05 */ u8 pad_05[3];
} NodePositionTable;

typedef BOOL (NodeMarker::*NodeMarkerEnterFn)(s32, s32);
typedef void (NodeMarker::*NodeMarkerBlinkHandlerFn)(u16 *);
typedef BOOL (NodeCursor::*NodeCursorStateFn)(PlayerNodeMarker *, BlinkTimers *);
typedef BOOL (PlayerNodeMarker::*PlayerNodeMarkerStateFn)(BlinkTimers *);

typedef struct BlinkStateEntry {
    /* 00 */ NodeMarkerEnterFn mEnterFunc;
    /* 08 */ NodeMarkerBlinkHandlerFn mBlinkHandlerFunc;
} BlinkStateEntry;

typedef struct CursorStateEntry {
    /* 00 */ NodeCursorStateFn mEnterFunc;
    /* 08 */ NodeCursorStateFn mStateHandlerFunc;
} CursorStateEntry;

typedef struct PlayerStateEntry {
    /* 00 */ PlayerNodeMarkerStateFn mEnterFunc;
    /* 08 */ PlayerNodeMarkerStateFn mStateHandlerFunc;
} PlayerStateEntry;

extern const NodeEntrySet gNodeEntrySetWorld2;
extern const NodeEntrySet gNodeEntrySetWorld6;
extern const NodeEntrySet gNodeEntrySetWorld7;
extern const NodeEntrySet gNodeEntrySetWorld5;
extern const NodeEntrySet gNodeEntrySetWorld3;
extern const u32 gCursorEntryIndices[2];
extern const NodeEntrySet gNodeEntrySetWorld8;
extern const NodeEntrySet gNodeEntrySetWorld4;
extern const NodeEntrySet gNodeEntrySetWorld1;
extern const NodeEntrySet gNodeEntrySetWorld0;
extern const NodeTileEntry gNodeTileEntryWorld1Index7;
extern const NodeTileEntry gNodeTileEntryWorld7Index1;
extern const NodeTileEntry gNodeTileEntryWorld1Index6;
extern const NodeTileEntry gNodeTileEntryWorld1Index8;
extern const NodeTileEntry gNodeTileEntryWorld2Index0;
extern const NodeTileEntry gNodeTileEntryWorld3Index1;
extern const NodeTileEntry gNodeTileEntryWorld2Index6;
extern const NodeTileEntry gNodeTileEntryWorld1Index5;
extern const NodeTileEntry gNodeTileEntryWorld7Index2;
extern const NodeTileEntry gNodeTileEntryWorld1Index3;
extern const NodeTileEntry gNodeTileEntryWorld2Index5;
extern const NodeTileEntry gNodeTileEntryWorld5Index4;
extern const NodeTileEntry gNodeTileEntryWorld5Index0;
extern const NodeTileEntry gNodeTileEntryWorld6Index9;
extern const u16 gNodeTilePairsWorld4Index6[3][2];
extern const NodeTileEntry gNodeTileEntryWorld1Index1;
extern const NodeTileEntry gNodeTileEntryWorld6Index0;
extern const NodeTileEntry gNodeTileEntryWorld3Index3;
extern const NodeTileEntry gNodeTileEntryWorld4Index6;
extern const NodeTileEntry gNodeTileEntryWorld6Index8;
extern const NodeTileEntry gNodeTileEntryWorld5Index3;
extern const NodeTileEntry gNodeTileEntryWorld2Index4;
extern const NodeTileEntry gNodeTileEntryWorld5Index2;
extern const NodeTileEntry gNodeTileEntryWorld4Index7;
extern const NodeTileEntry gNodeTileEntryWorld5Index1;
extern const NodeTileEntry gNodeTileEntryWorld6Index6;
extern const NodeTileEntry gNodeTileEntryWorld8Index1;
extern const NodeTileEntry gNodeTileEntryWorld3Index5;
extern const NodeTileEntry gNodeTileEntryWorld6Index12;
extern const NodeTileEntry gNodeTileEntryWorld4Index5;
extern const NodeTileEntry gNodeTileEntryWorld4Index9;
extern const NodeTileEntry gNodeTileEntryWorld6Index5;
extern const NodeTileEntry gNodeTileEntryWorld4Index8;
extern const NodeTileEntry gNodeTileEntryWorld0Index6;
extern const NodeTileEntry gNodeTileEntryWorld3Index4;
extern const NodeTileEntry gNodeTileEntryWorld1Index0;
extern const NodeTileEntry gNodeTileEntryWorld1Index2;
extern const NodeTileEntry gNodeTileEntryWorld6Index7;
extern const NodeTileEntry gNodeTileEntryWorld6Index3;
extern const NodeTileEntry gNodeTileEntryWorld2Index1;
extern const NodeTileEntry gNodeTileEntryWorld6Index10;
extern const NodeTileEntry gNodeTileEntryWorld1Index10;
extern const NodeTileEntry gNodeTileEntryWorld4Index3;
extern const NodeTileEntry gNodeTileEntryWorld0Index4;
extern const NodeTileEntry gNodeTileEntryWorld0Index0;
extern const NodeTileEntry gNodeTileEntryWorld8Index0;
extern const NodeTileEntry gNodeTileEntryWorld0Index5;
extern const NodeTileEntry gNodeTileEntryWorld4Index0;
extern const NodeTileEntry gNodeTileEntryWorld6Index4;
extern const u16 gBlinkFrameCounts[3][2];
extern const NodeTileEntry gNodeTileEntryWorld6Index2;
extern const NodeTileEntry gNodeTileEntryWorld3Index6;
extern const NodeTileEntry gNodeTileEntryWorld8Index2;
extern const NodeTileEntry gNodeTileEntryWorld6Index1;
extern const NodeTileEntry gNodeTileEntryWorld0Index2;
extern const NodeTileEntry gNodeTileEntryWorld0Index3;
extern const NodeTileEntry gNodeTileEntryWorld7Index0;
extern const u16 gNodeTilePairsWorld6Index11[3][2];
extern const NodeTileEntry gNodeTileEntryWorld1Index9;
extern const NodeTileEntry gNodeTileEntryWorld3Index2;
extern const NodeTileEntry gNodeTileEntryWorld6Index11;
extern const NodeTileEntry gNodeTileEntryWorld4Index1;
extern const NodeTileEntry gNodeTileEntryWorld4Index2;
extern const NodeTileEntry gNodeTileEntryWorld3Index0;
extern const NodeTileEntry gNodeTileEntryWorld4Index4;
extern const NodeTileEntry gNodeTileEntryWorld0Index1;
extern const NodeTileEntry gNodeTileEntryWorld1Index4;
extern const NodeTileEntry gNodeTileEntryWorld2Index2;
extern const NodeTileEntry gNodeTileEntryWorld2Index3;
extern const NodeTileEntry gNodeTileEntryWorld2Index7;
extern const u16 gNodeTilePairsWorld4Index9[4][2];
extern const u16 gNodeTilePairsWorld5Index1[4][2];
extern const u16 gNodeTilePairsWorld5Index2[4][2];
extern const u16 gNodeTilePairsWorld2Index7[4][2];
extern const u16 gNodeTilePairsWorld3Index0[4][2];
extern const u16 gNodeTilePairsWorld3Index3[4][2];
extern const u16 gNodeTilePairsWorld4Index1[4][2];
extern const u16 gNodeTilePairsWorld0Index3[4][2];
extern const u16 gNodeTilePairsWorld6Index4[4][2];
extern const u16 gNodeTilePairsWorld1Index0[4][2];
extern const u16 gNodeTilePairsWorld1Index4[4][2];
extern const u16 gNodeTilePairsWorld8Index1[4][2];
extern const u16 gNodeTilePairsWorld4Index4[5][2];
extern const u16 gNodeTilePairsWorld2Index2[6][2];
extern const u16 gNodeTilePairsWorld8Index2[6][2];
extern const u16 gNodeTilePairsWorld4Index5[6][2];
extern const u16 gNodeTilePairsWorld1Index3[6][2];
extern const u16 gNodeTilePairsWorld4Index7[6][2];
extern const u16 gNodeTilePairsWorld1Index7[8][2];
extern const u16 gNodeTilePairsWorld1Index9[8][2];
extern const u16 gNodeTilePairsWorld6Index12[8][2];
extern const u16 gNodeTilePairsWorld5Index0[8][2];
extern const u16 gNodeTilePairsWorld7Index2[8][2];
extern const u16 gNodeTilePairsWorld2Index1[8][2];
extern const u16 gNodeTilePairsWorld5Index3[8][2];
extern const u16 gNodeTilePairsWorld5Index4[8][2];
extern const u16 gNodeTilePairsWorld6Index0[8][2];
extern const u16 gNodeTilePairsWorld3Index2[8][2];
extern const u16 gNodeTilePairsWorld3Index4[8][2];
extern const u16 gNodeTilePairsWorld8Index0[8][2];
extern const u16 gNodeTilePairsWorld3Index5[8][2];
extern const u16 gNodeTilePairsWorld6Index2[8][2];
extern const u16 gNodeTilePairsWorld4Index0[8][2];
extern const u16 gNodeTilePairsWorld6Index3[8][2];
extern const u16 gNodeTilePairsWorld0Index0[8][2];
extern const u16 gNodeTilePairsWorld4Index3[8][2];
extern const u16 gNodeTilePairsWorld7Index0[8][2];
extern const u16 gNodeTilePairsWorld0Index4[8][2];
extern const u16 gNodeTilePairsWorld0Index6[8][2];
extern const u16 gNodeTilePairsWorld1Index1[8][2];
extern const u16 gNodeTilePairsWorld1Index2[8][2];
extern const u16 gNodeTilePairsWorld1Index6[8][2];
extern const u16 gNodeTilePairsWorld4Index8[8][2];
extern const u16 gNodeTilePairsWorld6Index5[8][2];
extern const u16 gNodeTilePairsWorld7Index1[8][2];
extern const u32 gSubBg1MapFileIds[9];
extern const u32 gSubBg0MapMaskFileIds[9];
extern const u16 gNodeTilePairsWorld4Index2[9][2];
extern const u16 gNodeTilePairsWorld0Index5[9][2];
extern const u16 gNodeTilePairsWorld6Index9[10][2];
extern const u16 gNodeTilePairsWorld0Index2[10][2];
extern const u16 gNodeTilePairsWorld2Index0[12][2];
extern const u16 gNodeTilePairsWorld2Index4[12][2];
extern const u16 gNodeTilePairsWorld3Index6[12][2];
extern const u16 gNodeTilePairsWorld1Index5[14][2];
extern const u16 gNodeTilePairsWorld2Index3[16][2];
extern const u16 gNodeTilePairsWorld2Index6[16][2];
extern const u16 gNodeTilePairsWorld2Index5[18][2];
extern const NodePosition gNodePositionsWorld2[18];
extern const NodePosition gNodePositionsWorld6[18];
extern const NodePosition gNodePositionsWorld8[18];
extern const NodePositionTable gNodePositionTables[9];
extern const NodePosition gNodePositionsWorld0[19];
extern const NodePosition gNodePositionsWorld3[19];
extern const NodePosition gNodePositionsWorld7[19];
extern const NodePosition gNodePositionsWorld1[20];
extern const u16 gNodeTilePairsWorld6Index10[20][2];
extern const NodePosition gNodePositionsWorld5[21];
extern const u16 gNodeTilePairsWorld6Index7[22][2];
extern const NodePosition gNodePositionsWorld4[24];
extern const u16 gNodeTilePairsWorld0Index1[24][2];
extern const u16 gNodeTilePairsWorld3Index1[25][2];
extern const u16 gNodeTilePairsWorld6Index1[25][2];
extern const u16 gNodeTilePairsWorld6Index8[27][2];
extern const u16 gNodeTilePairsWorld6Index6[29][2];
extern const u16 gNodeTilePairsWorld1Index10[34][2];
extern const u16 gNodeTilePairsWorld1Index8[40][2];
extern u32 gRoamingFileIdsByKind[2][2];
extern const NodeTileEntry *gNodeEntriesWorld7[3];
extern const NodeTileEntry *gNodeEntriesWorld8[3];
extern const NodeTileEntry *gNodeEntriesWorld5[5];
extern const NodeTileEntry *gNodeEntriesWorld3[7];
extern const NodeTileEntry *gNodeEntriesWorld0[7];
extern const NodeTileEntry *gNodeEntriesWorld2[8];
extern const NodeEntrySet *gNodeEntrySets[9];
extern const NodeTileEntry *gNodeEntriesWorld4[10];
extern const NodeTileEntry *gNodeEntriesWorld1[11];
extern const NodeTileEntry *gNodeEntriesWorld6[13];
extern CursorStateEntry gCursorStateEntries[];
extern PlayerStateEntry gPlayerStateEntries[];
extern BlinkStateEntry gBlinkStateEntries[];

class NodeTileWriter {
public:
    NodeTileWriter();
    ~NodeTileWriter();
    void UpdateTiles();
    void InitTiles();
    BOOL WriteSubBg0ScrTileIndicesForNewBits(u32 wantedMask);
    void WriteSubBg0ScrTileIndices(const u16 (*pair)[2], s32 pairCount);

    /* 0 */ u32 mAppliedPathMask;
};

class NodeMarker {
public:
    NodeMarker();
    ~NodeMarker();
    void DrawIfVisible();
    void AdvanceBlinkHandler(BlinkTimers *timers);
    void AdvanceShownBlink(u16 *timers);
    BOOL EnterShownBlinkState(u32 nodeIndex, s32 timerIndex);
    void AdvanceHiddenBlink(u16 *timers);
    BOOL EnterHiddenBlinkState(u32 nodeIndex, s32 timerIndex);
    BOOL EnterShownState(u32 nodeIndex, s32 timerIndex);
    BOOL EnterHiddenState(u32 nodeIndex, s32 timerIndex);
    void EnterBlinkStateByIndex(s32 state, s32 nodeIndex, s32 timerIndex);
    void RefreshNodePos(NodePosition *outPos, u32 nodeIndex);
    void InitMarker(s32 state, s32 nodeIndex, s32 entryIndex, s32 timerIndex);

    /* 00 */ NodeMarkerBlinkHandlerFn mBlinkHandlerFunc;
    /* 08 */ NodePosition mPos;
    /* 0c */ s32 mEntryIndex;
    /* 10 */ u8 mIsVisible;
    /* 11 */ u8 pad_11[3];
    /* 14 */ s32 mTimerIndex;
};

class NodeCursor : public NodeMarker {
public:
    NodeCursor();
    ~NodeCursor();
    void AdvanceState(PlayerNodeMarker *markers, BlinkTimers *timers);
    void AdvanceOccupiedState(PlayerNodeMarker *markers, BlinkTimers *timers);
    BOOL EnterOccupiedState(PlayerNodeMarker *markers, BlinkTimers *timers);
    void AdvanceTravelState(PlayerNodeMarker *markers, BlinkTimers *timers);
    BOOL EnterTravelState(PlayerNodeMarker *markers, BlinkTimers *timers);
    void AdvanceNodeState(PlayerNodeMarker *markers, BlinkTimers *timers);
    BOOL EnterNodeState();
    void EnterCursorStateByIndex(s32 state, PlayerNodeMarker *markers, BlinkTimers *timers);
    PlayerNodeMarker *FindMarkerOnNode(PlayerNodeMarker *markers);
    void InitCursor(BlinkTimers *timers);

    /* 18 */ NodeCursorStateFn mStateHandlerFunc;
    /* 20 */ PlayerNodeMarker *mMarkerOnNode;
    /* 24 */ u8 mNodeIndex;
    /* 25 */ u8 pad_25[3];
};

class PlayerNodeMarker : public NodeMarker {
public:
    PlayerNodeMarker();
    ~PlayerNodeMarker();
    void AdvanceState(BlinkTimers *timers);
    void AdvanceFastState(BlinkTimers *timers);
    BOOL EnterFastState(BlinkTimers *timers);
    void AdvanceSlowState(BlinkTimers *timers);
    BOOL EnterSlowState(BlinkTimers *timers);
    void EnterPlayerStateByIndex(s32 state, BlinkTimers *timers);
    void RefreshBlink(BlinkTimers *timers);
    void ShowSteady();
    void InitPlayerMarker(s32 playerIndex, BlinkTimers *timers);

    /* 18 */ PlayerNodeMarkerStateFn mStateHandlerFunc;
    /* 20 */ s32 mPlayerIndex;
    /* 24 */ s32 mStateNumber;
    /* 28 */ u8 mNodeIndex;
    /* 29 */ u8 pad_29[3];
};

class BlinkTimers {
public:
    BlinkTimers();
    ~BlinkTimers();
    void AdvanceTimers();
    void InitTimers();

    /* 0 */ u16 mTimers[3];
    /* 6 */ u8 mFrameCountIndices[3];
    /* 9 */ u8 pad_09[3];
};

class NodeMarkerProcess : public EndOnFailedCreateProcess {
public:
    NodeMarkerProcess();
    virtual ~NodeMarkerProcess();
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();

    /* 5c */ PlayerNodeMarker mPlayerMarkers[2];
    /* b4 */ NodeCursor mCursor;
    /* dc */ NodeTileWriter mTileWriter;
    /* e0 */ BlinkTimers mBlinkTimers;
};

u32 GetSubBg0MapMaskFileId(s32 worldIndex);
u32 GetSubBg1MapFileId(s32 worldIndex);
u32 ComputeFlaggedPathMask(void);
const NodeEntrySet *GetNodeEntrySet(s32 worldIndex);
s32 RemapWorldIndex(s32 worldIndex);
Process *CreateNodeMarkerProcess(void);
