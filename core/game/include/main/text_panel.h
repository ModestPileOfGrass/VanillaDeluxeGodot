#pragma once
#include "types.h"
#include "main/text_reader_and_canvas.h"

class NicknameText;

class CharacterText : public TextBuffer {
public:
    CharacterText();
    virtual ~CharacterText();
    virtual u32 GetTextBufferSize();
    virtual u8 *GetTextBuffer();
    void WriteCharacter(u32 characterCode);

    /* 24 */ u16 mText[2];
};

extern NicknameText gArgumentSourceText;

class TextPanel;

struct TileRecord;

extern const TileRecord gCycleTileRecords[1];
extern const TileRecord gSubCanvasTileRecords[4];
extern const TileRecord gTwoMainCanvasTileRecords[5];
extern const TileRecord gTwoSubCanvasTileRecords[4];

struct OamSourceEntry;

class TextPanel {
public:
    TextPanel();
    virtual ~TextPanel();
    void WriteSubOamSourceEntries(const TileRecord *tileRecords, s32 recordCount, OamSourceEntry *entries, u16 tileBase,
                                  u16 lhValue, u16 phValue);
    void ResetOamEntries();
    void AddCycleMainOamEntry();
    void AddCanvasSubOamEntrySet();
    void AddTwoCanvasMainOamEntrySets();
    void AddTwoCanvasSubOamEntrySets();
    void AddCycleAndCanvasMainOamEntries();
    void SetupMainCanvas(s32 *entryIndexPtr, u32 baseTile, u32 lhValue);
    void StopCycle();
    void AdvanceCycle();
    void StartCycle();
    void SetupMainCanvasAtTileZero(s32 *entryIndexPtr);
    void SetupSubCanvas(s32 *entryIndexPtr, s32 firstPositionX, s32 firstPositionY);
    void SetupTwoMainCanvases(s32 firstPositionX, s32 firstPositionY, s32 secondPositionX, s32 secondPositionY);
    void SetupMainCanvasWrapper(s32 *entryIndexPtr);
    void SetupTwoSubCanvases(u32 isSelectedOpponentKindZero, u32 useAlternatePalette);
    void SetupMainCanvasWithArgument(s32 *entryIndexPtr);
    void Reset();
    void Draw();
    void ReleaseMessages();
    void LoadMessages(s32 messageFileIndex);

    /* 04 */ void *mMessages;
// Called by Draw; every Setup method sets it and Reset clears it.
    /* 08 */ TextPanelFn mDrawFunc;
    /* 10 */ OamSourceEntry mOamEntries[16];
    /* 90 */ OamSourceEntry mCycleOamEntry;
    // The position of the first entry set in AddCanvasSubOamEntrySet, AddTwoCanvasSubOamEntrySets (plus a constant) and
    // AddTwoCanvasMainOamEntrySets.
    /* 98 */ s32 mFirstPositionX;
    /* 9c */ s32 mFirstPositionY;
    // The same use as the first pair, for the second entry set.
    /* a0 */ s32 mSecondPositionX;
    /* a4 */ s32 mSecondPositionY;
    /* a8 */ s32 mCycleFrames;
    /* ac */ s32 mCycleFrameIndex;
};

extern TextPanel *gMessageScreenPanel;
extern const OamSourceEntry gEmptyOamSourceEntry;
extern const TileRecord gMainCanvasTileRecords[12];

