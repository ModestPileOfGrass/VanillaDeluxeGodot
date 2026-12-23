#pragma once

#include "types.h"
#include "texture_vram_key_and_range_save.h"
#include "main/sub_oam_entries.h"

struct OamSourceEntry;

struct MtxFx43;

class TextRenderCanvas;

class PlaneVector;

class Vector;

class WorldObject;

class SlotPlayer;

struct NickName;

typedef void (SlotPlayer::*SlotPlayerVoidNoArgFn)();

typedef BOOL (SlotPlayer::*SlotPlayerFn)(s32);

struct HeavyKnockBackParams {
    /* 00 */ PlaneVector *mKnockBackVector;
    /* 04 */ s32 mLosesUpToThreeCoins;
    /* 08 */ s32 mUnk_08;
};

struct PowerRecord {
    /* 00 */ s32 mScale;
    /* 04 */ s32 mNoRunSpeed;
    /* 08 */ s32 mTargetSpeedNoRunKey;
    /* 0c */ s32 mRunSpeed;
    /* 10 */ s32 mInvincibleRunSpeed;
    /* 14 */ s32 mNoRunSpeedTableOne;
    /* 18 */ s32 mRunSpeedTableOne;
    /* 1c */ s32 mSpeedLimit;
    /* 20 */ s32 mJumpSpeed;
    /* 24 */ s32 mUnk_24;
    /* 28 */ s32 mJumpSpeedFlagClear;
    /* 2c */ s32 mJumpSpeedFlagSet;
    /* 30 */ s32 mWallJumpMoveSpeed;
    /* 34 */ s32 mHeight;
    /* 38 */ s32 mDrawScaleXZFactor;
    /* 3c */ s32 mDrawScaleYFactor;
};

// CHOICE_PANEL_DRAW_*: HIDDEN: DrawLinesAndOptions and DrawSelectedEdges draw nothing; SKIP_ONCE: DrawLinesAndOptions
// skips its next call; NORMAL: both draw.
#define CHOICE_PANEL_DRAW_NORMAL 0

#define CHOICE_PANEL_DRAW_SKIP_ONCE 1

#define CHOICE_PANEL_DRAW_HIDDEN 2

class ChoicePanel {
public:
    ChoicePanel();
    ~ChoicePanel();
    u32 GetLineCount();
    void RefreshLineOffsetY(u32 lineCount);
    u8 GetLineRightX(s32 lineIndex);
    u8 GetLineLeftX(s32 lineIndex);
    s32 GetLineEdgeY(s32 lineIndex);
    u8 GetOptionRightX(s32 optionIndex);
    u8 GetOptionLeftX(s32 optionIndex);
    void SetupOptionsLayout();
    void SetupLinesLayout();
    void CreateRightOptionText(void *fileData, s32 *entryIndexPtr, u32 destinationOffset);
    void CreateLeftOptionText(void *fileData, s32 *entryIndexPtr, u32 destinationOffset);
    void CreateAlternateOptionTexts();
    void CreateOptionTexts();
    void HidePanel();
    void DrawSelectedEdges(s32 itemIndex, s32 columnShift, s32 rowShift);
    void DrawLinesAndOptions(s32 columnShift, s32 rowShift);
    TextRenderCanvas *CreateLinesCanvas(void *fileData, s32 *entryIndexPtr);
    TextRenderCanvas *CreateLinesCanvasAt(void *fileData, s32 *entryIndexPtr, u32 destinationOffset);

// Source entries of the lines canvas: eight.
    /* 00 */ OamSourceEntry mLineEntries[8];
// Source entries of the left option canvas: two.
    /* 40 */ OamSourceEntry mLeftOptionEntries[2];
// Source entries of the right option canvas: two.
    /* 50 */ OamSourceEntry mRightOptionEntries[2];
    /* 60 */ u32 mLineCount;
    /* 64 */ u8 mLineLeftX[6];
    /* 6a */ u8 mLineRightX[6];
    /* 70 */ u8 mOptionLeftX[2];
    /* 72 */ u8 mOptionRightX[2];
// Added to the y of the lines and of the edges around them; recomputed from the line count.
    /* 74 */ u8 mLineOffsetY;
// 1: the two option texts are drawn and the edges go around options; 0: the edges go around lines.
    /* 75 */ u8 mOptionsVisible;
    /* 76 */ u8 mDrawState;
};

extern MtxFx43 gCameraRotationMatrix;

extern s32 gViewWidth[];

extern "C" {
Vector *GetEndKpjrPos(void);
}

TextRenderCanvas *CreateOptionCanvas(void *choicePanel, void *fileData, s32 *entryIndexPtr, u32 destinationOffset,
                                     OamSourceEntry *entries);

s32 GetOptionEdgeY(void);

void AddShiftedOamEntry(s32 columnShift, s32 rowShift);

void AddShiftedOamTableWithScale(s32 columnShift, s32 rowShift, PlaneVector *scale);

struct TileRecord {
    /* 00 */ u16 mColumn;
    /* 02 */ u16 mRow;
    /* 04 */ u16 mTileIndex;
    /* 06 */ u16 mUnk_06;
    /* 08 */ u32 mShapeSizeBits;
};

struct GlyphWidth {
    /* 00 */ u8 mLeftOffset;
    /* 01 */ u8 mUnk_01;
    /* 02 */ s8 mAdvance;
};

struct GlyphSource {
    /* 00 */ GlyphWidth *mWidths;
    /* 04 */ u8 *mBitmap;
};

class TextMeasurer;

class TextRenderer;

struct GlyphBitmapInfo {
    /* 00 */ u8 mCellWidth;
    /* 01 */ u8 mCellHeight;
    /* 02 */ u16 mGlyphByteSize;
    /* 04 */ u8 pad_04[4];
    /* 08 */ u8 mGlyphBitmaps[1];
};

extern TileRecord gOptionTileRecords[2];

extern TileRecord gLineTileRecords[8];

struct TileRecord;

void WriteMainOamSourceEntries(const TileRecord *tileRecords, s32 recordCount, OamSourceEntry *entries, u32 tileBase,
                               u16 lhValue, u16 phValue);

void FlushTextCanvases(void);

void RenderTextCanvases(void);

void LoadFontsAndResetTextSources(void);

TextRenderer *GetTextRenderer(void);

void GetBlockDimensions(u32 *widthOut, u32 *heightOut, u32 shapeSizeBits);

struct TileRecord;

class TextRenderCanvas;

class TextRenderer;

class TextBuffer;

class EntryParser;

EntryParser *GetEntryParser(void);

struct NNSG2dFont;

NNSG2dFont *GetSecondFont(void);

NNSG2dFont *GetFirstFont(void);

u32 ReadEntryIntoBuffer(EntryParser *entryParser, TextBuffer *textBuffer, void *fileData, s32 *entryIndexPtr);

void SetCanvasTileRecords(TextRenderCanvas *canvas, const TileRecord *tileRecords, s32 recordCount);

s32 MeasureCanvasLineWidth(TextRenderCanvas *canvas, s32 lineIndex);

u32 CountCanvasLines(TextRenderCanvas *canvas);

void ResetCanvas(TextRenderCanvas *canvas, void *destination, s32 widthInTiles, s32 heightInTiles, NNSG2dFont *font);

u32 TryInitCanvasBuffers(TextRenderCanvas *canvas);

void FreeCanvasBuffers(TextRenderCanvas *canvas);

TextRenderCanvas *CreateCanvasFromEntry(TextRenderer *renderer, void *destination, s32 widthInTiles, s32 heightInTiles,
                                        void *fileData, s32 *entryIndexPtr);

TextRenderCanvas *CreateCanvasFromText(TextRenderer *renderer, void *destination, s32 widthInTiles, s32 heightInTiles,
                                       TextBuffer *sourceBuffer, NNSG2dFont *font);

u32 ReadEntryToArgumentText(TextRenderer *renderer, s32 argumentIndex, void *fileData, s32 *entryIndexPtr);

u32 CopyToArgumentText(TextRenderer *renderer, s32 argumentIndex, TextBuffer *sourceBuffer);

class ReadPtrStack {
public:
    void Init();
    void NopAfterClearReadPtrs();
    BOOL IsEmpty();
    void Push(u8 **readPtrAddress);
    u8 **GetTop();
    void Pop();
    void PopAll();

    /* 00 */ u8 *mReadPtrs[3];
    /* 0c */ u32 mCount;
};

#define TEXT_CODE_LINE_BREAK 10

#define TEXT_CODE_COMMAND 26

struct DecodedCharacter {
    /* 00 */ u16 *mText;
    /* 04 */ u32 mCode;
    /* 08 */ u32 mByteSize;
    /* 0c */ u8 mInvalid;
};

struct TextCommand {
    /* 00 */ s32 mCommandType;
    /* 04 */ s32 mCommandId;
    /* 08 */ s32 mPayloadSize;
    /* 0c */ u8 *mPayload;
    /* 10 */ u8 *mCommandBytes;
};

typedef void (TextRenderer::*TextRendererFn)(TextCommand *command);

struct RendererCommandEntry {
    /* 00 */ u32 mCommandType;
    /* 04 */ u32 mCommandId;
    /* 08 */ TextRendererFn mHandlerFunc;
};

typedef void (TextMeasurer::*TextMeasurerFn)(TextCommand *command);

struct MeasurerCommandEntry {
    /* 00 */ u32 mCommandType;
    /* 04 */ u32 mCommandId;
    /* 08 */ TextMeasurerFn mHandlerFunc;
};

class TextBuffer;

// EntryParser: reads one entry of a file made of a header, an entry table part and an entry data part.
class EntryParser {
public:
    EntryParser();
    virtual ~EntryParser();
    u8 CopyEntryToBuffer(TextBuffer *textBuffer);
    s32 ReadEntryOffsetAndSize();
    BOOL TryReadEntryData();
    BOOL TryReadEntryTable();
    bool TryReadHeader();
    void SetupFileData(void *fileData, s32 *entryIndexPtr);
    bool ParseEntry(TextBuffer *textBuffer, void *fileData, s32 *entryIndexPtr);

    /* 04 */ s32 mEntryIndex;
    /* 08 */ u32 mUnk_08;
    /* 0c */ u32 mEntryOffset;
    /* 10 */ u32 mEntrySize;
    /* 14 */ u32 mHeaderTag;
    /* 18 */ u32 mHeaderSecondTag;
    /* 1c */ u32 mUnk_1c;
    /* 20 */ u32 mPartCount;
    /* 24 */ u8 mUnk_24;
    /* 25 */ u8 pad_25[0xb];
    /* 30 */ u32 mUnk_30;
    /* 34 */ u32 mEntryTableTag;
    /* 38 */ u32 mEntryTableSize;
    /* 3c */ u16 mEntryCount;
    /* 3e */ u16 mEntryTableRowSize;
    /* 40 */ u16 mUnk_40;
    /* 42 */ u8 mUnk_42;
    /* 43 */ u8 mUnk_43[5];
    /* 48 */ u32 mEntryDataTag;
    /* 4c */ u32 mEntryDataSize;
    /* 50 */ u32 mUnk_50;
    /* 54 */ u8 *mFileData;
};

class TextReader {
public:
    TextReader();
    virtual ~TextReader();
    virtual void ResetForNewText();
    virtual void FinishText();
    virtual void ProcessCharacter(DecodedCharacter *decodedCharacter);
    virtual void ProcessCommand(TextCommand *command);
    void PopReadPtr();
    void PushAndReplaceReadPtr(u8 *newReadPtr);
    void ResetToReaderState(TextReader *reader);
    void ResetToText(u8 *text);
    BOOL ProcessNextCode(BOOL stopAtLineBreak);
    void ClearReadPtrs();

    /* 04 */ u8 *mReadPtr;
    /* 08 */ ReadPtrStack mReadPtrStack;
};

class TextBuffer : public TextReader {
public:
    TextBuffer();
    virtual ~TextBuffer();
    virtual void FinishText();
    virtual u32 GetTextBufferSize() = 0;
    virtual u8 *GetTextBuffer() = 0;
    void CopyTextWithFlag(u32 copyFlag, u8 *text);
    u8 CopyTextFromBuffer(TextBuffer *sourceBuffer);
    u8 CopyText(u8 *text);

    /* 18 */ u32 mCopyFlag;
    /* 1c */ u8 *mCopyStart;
    /* 20 */ u8 mIsCopyComplete;
    /* 21 */ u8 pad_21[3];
};

class CanvasText : public TextBuffer {
public:
    CanvasText();
    virtual ~CanvasText();
    virtual u32 GetTextBufferSize();
    virtual u8 *GetTextBuffer();

    /* 24 */ u8 mTextBuffer[0x100];
};

class NicknameText : public TextBuffer {
public:
    NicknameText();
    virtual ~NicknameText();
    virtual u32 GetTextBufferSize();
    virtual u8 *GetTextBuffer();

    /* 24 */ u16 mTextBuffer[11];
};

class ArgumentText : public TextBuffer {
public:
    ArgumentText();
    virtual ~ArgumentText();
    virtual u32 GetTextBufferSize();
    virtual u8 *GetTextBuffer();

    /* 24 */ u8 mTextBuffer[0x40];
};

class HalfwordTextBuffer : public TextBuffer {
public:
    HalfwordTextBuffer();
    virtual ~HalfwordTextBuffer();
    virtual u32 GetTextBufferSize();
    virtual u8 *GetTextBuffer();
    void WriteDecimal(u32 number);

    /* 24 */ u16 mTextBuffer[11];
};

class TextMeasurer : public TextReader {
public:
    TextMeasurer(TextRenderer *b);
    virtual ~TextMeasurer();
    virtual void ProcessCharacter(DecodedCharacter *decodedCharacter);
    virtual void ProcessCommand(TextCommand *command);

    /* 18 */ TextRenderer *mRenderer;
    /* 1c */ u32 mResult;
    /* 20 */ NNSG2dFont *mFont;
    /* 24 */ u8 mLetterSpacing;
    /* 28 */ u32 mLineIndex;
    /* 2c */ u32 mLinesSeen;
    /* 30 */ s32 mMeasureKind;

    void InsertFourthArgumentText(TextCommand *);
    void InsertThirdArgumentText(TextCommand *);
    void InsertSecondArgumentText(TextCommand *);
    void InsertFirstArgumentText(TextCommand *);
    void InsertNumberText(TextCommand *);
    void InsertNicknameText(TextCommand *);
    u32 GetCharacterAdvance(u32 characterCode);
    u32 CountLines(u8 *text);
    s32 MeasureLineWidth(u8 *text, NNSG2dFont *font, u32 letterSpacing, u32 lineIndex);
    u32 MeasureCurrentLineWidth(TextRenderer *renderer, NNSG2dFont *font, u32 letterSpacing);
    static TextMeasurerFn HandlerFor(s32 use);
};

class TextRenderCanvas {
public:
    TextRenderCanvas();
    virtual ~TextRenderCanvas();
    void FillBackground();
    void CloseCanvas();
    /* 004 */ TextMeasurer *mMeasurer;
    /* 008 */ u8 *mPixelBuffer;
    /* 00c */ u8 *mTileBuffer;
    /* 010 */ s32 mBufferSize;
    /* 014 */ void *mDestination;
    /* 018 */ u32 mWidthInTiles;
    /* 01c */ u32 mHeightInTiles;
    /* 020 */ CanvasText mText;
    /* 144 */ NNSG2dFont *mFont;
    /* 148 */ u32 mAlignment;
    /* 14c */ u8 mColorPaletteIndices[4];
    /* 150 */ u8 mLetterSpacing;
    /* 151 */ u8 mLineSpacing;
    /* 152 */ u8 mFirstLineRow;
    /* 153 */ u8 mHasShadow;
    /* 154 */ const TileRecord *mTileRecords;
    /* 158 */ u32 mTileRecordCount;
};

class TextRenderer : public TextReader {
public:
    TextRenderer();
    virtual ~TextRenderer();
    virtual void ResetForNewText();
    virtual void FinishText();
    virtual void ProcessCharacter(DecodedCharacter *decodedCharacter);
    virtual void ProcessCommand(TextCommand *command);
    /* 0018 */ TextRenderCanvas mCanvases[16];
    /* 15d8 */ TextRenderCanvas *mCurrentCanvas;
    /* 15dc */ u32 mCursorColumn;
    /* 15e0 */ u32 mCursorRow;
    /* 15e4 */ u8 mPassColumnOffset;
    /* 15e5 */ u8 mPassRowOffset;
    /* 15e6 */ u8 mPassPixelValue;
    /* 15e7 */ u8 mUnk_15e7;
    /* 15e8 */ u32 mColorIndex;
    /* 15ec */ NicknameText mNicknameText;
    /* 1628 */ HalfwordTextBuffer mNumberText;
    /* 1664 */ ArgumentText mArgumentTexts[4];
    /* 17f4 */ TextMeasurer mMeasurer;

    void SetColorIndex(TextCommand *command);
    void InsertFourthArgumentText(TextCommand *);
    void InsertThirdArgumentText(TextCommand *);
    void InsertSecondArgumentText(TextCommand *);
    void InsertFirstArgumentText(TextCommand *);
    void InsertNumberText(TextCommand *);
    void InsertNicknameText(TextCommand *);
    void RenderCanvas(TextRenderCanvas *canvas);
    void RefreshCursorColumn();
    void ConvertRecordToTiles(const TileRecord *record);
    void BlitGlyph(GlyphSource *glyph);
    void DrawCharacter(DecodedCharacter *decodedCharacter);
    TextRenderCanvas *FindFreeCanvas();
    void FlushCanvasesToDestination();
    void RenderBusyCanvases();
    void ResetTextSources();
    void ClearArgumentTexts(s32 argumentIndex);
    static TextRendererFn HandlerForThirdFourthArgumentOrColor(s32 use);
    static TextRendererFn HandlerForNicknameNumberFirstSecondArgument(s32 use);
};

class TextSystem {
public:
    TextSystem() {}
    ~TextSystem();

    /* 00 */ NNSG2dFont mFonts[2];
    /* 18 */ EntryParser mEntryParser;
    /* 70 */ TextRenderer mTextRenderer;
};

extern TextSystem gTextSystem;

extern const u16 gAsciiDigits[10];

extern "C" {}

u8 ReadByte(void *source);

u16 ReadHalfword(void *source);

u32 ReadWord(void *source);

u32 ReadWordReversed(void *source);

void WriteText(NicknameText *destination, NickName *source, u32 length);

void WriteOwnerNickname(NicknameText *destination);

u16 ReadPayloadHalfwordWrapper(TextCommand *command);

void ReadPayloadHalfword(TextCommand *command, u16 *output);

void ReadCommand(TextCommand *command, u8 *commandBytes);

TextCommand *InitCommand(TextCommand *command, u8 *commandBytes);

u16 ReadHalfwordAt(u8 *bytes, s32 index);

u8 ReadByteAt(u8 *bytes, s32 index);

void ReadCharacter(DecodedCharacter *decodedCharacter);

DecodedCharacter *InitCharacterAt(DecodedCharacter *decodedCharacter, u16 *text);

struct NNSG2dFont;

class TextRenderer;

class Vector;

class TextPanel;

typedef void (TextPanel::*TextPanelFn)();

extern const u32 gMessageFileIds[5];

extern s32 (*gAfterIrqWaitHook)(void);

extern "C" {}

void LoadFont(NNSG2dFont *font, u32 fileId);

void LoadFontWrapper(NNSG2dFont *font, u32 fileId);

u32 GetMessageFileId(u32 messageFileIndex);

u8 ComputeFirstLineRow(s32 areaHeight, s32 lineCount, s32 lineSpacing);

s32 UpdateMessageScreen(void);

void RunFirstTwoMessageFrames(void);

void SetupMessageScreen(void);

void RunMessageScreen(void);

void RunMessageScreenWithLcdAndSound(void);
