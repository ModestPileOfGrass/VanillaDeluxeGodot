#include "main/text_panel.h"
#include "main/text_reader_and_canvas.h"
#include "types.h"
#include "texture_vram_key_and_range_save.h"
#include "main/file_slot.h"
#include "main/sub_oam_entries.h"
#include "main/sound_requests.h"
#include "registers.h"
#include "main/file_loading.h"
#include "main/main_oam_entries.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "timing.h"

TextPanel *gMessageScreenPanel;

static inline u8 *GetMainObjVram() {
    return OBJ_VRAM_U8;
}

static inline u8 *GetSubObjVram() {
    return SUB_OBJ_VRAM_U8;
}

static inline void *GetMainObjVramAtOffset(u32 byteOffset) {
    return GetMainObjVram() + byteOffset;
}

static inline void *GetSubObjVramAtOffset(u32 byteOffset) {
    return GetSubObjVram() + byteOffset;
}

CharacterText::CharacterText() {}

CharacterText::~CharacterText() {}

void CharacterText::WriteCharacter(u32 characterCode) {
    u32 textBufferSize = GetTextBufferSize();
    MI_CpuFill8(GetTextBuffer(), 0, textBufferSize);
    mText[0] = characterCode;
    mText[1] = 0;
}

u32 CharacterText::GetTextBufferSize() {
    return 4;
}

u8 *CharacterText::GetTextBuffer() {
    return (u8 *) mText;
}

TextPanel::TextPanel() {
    mMessages = NULL;
    mDrawFunc = NULL;
    mFirstPositionX = 0;
    mFirstPositionY = 0;
    mSecondPositionX = 0;
    mSecondPositionY = 0;
    mCycleFrames = -1;
    mCycleFrameIndex = -1;
}

TextPanel::~TextPanel() {}

void TextPanel::LoadMessages(s32 messageFileIndex) {
    mMessages = LoadFileToHeapAndStoreCache(GetMessageFileId(messageFileIndex));
    Reset();
}

void TextPanel::ReleaseMessages() {
    FreeBlockIfNotNull(mMessages);
    mMessages = NULL;
}

void TextPanel::Draw() {
    if (mDrawFunc) {
        (this->*mDrawFunc)();
    }
}

void TextPanel::Reset() {
    mDrawFunc = NULL;
    ResetOamEntries();
}

void TextPanel::SetupMainCanvasWithArgument(s32 *entryIndexPtr) {
    CopyToArgumentText(GetTextRenderer(), 0, &gArgumentSourceText);
    SetupMainCanvas(entryIndexPtr, 0xe34, 1);
}

const TileRecord gTwoSubCanvasTileRecords[4] = {{0x0, 0x0, 0x0, 0x0, 0xc0004000},
                                                {0x8, 0x0, 0x20, 0x0, 0xc0004000},
                                                {0x10, 0x0, 0x40, 0x0, 0xc0004000},
                                                {0x18, 0x0, 0x60, 0x0, 0x80000000}};

void TextPanel::SetupTwoSubCanvases(u32 isSelectedOpponentKindZero, u32 useAlternatePalette) {
    s32 firstEntryIndex;
    s32 secondEntryIndex;
    TextRenderCanvas *canvas;

    mDrawFunc = &TextPanel::AddTwoCanvasSubOamEntrySets;
    ResetOamEntries();
    firstEntryIndex = 0;
    canvas =
        CreateCanvasFromEntry(GetTextRenderer(), GetSubObjVramAtOffset(0x2000), 0x1c, 4, mMessages, &firstEntryIndex);
    if (canvas != NULL) {
        SetCanvasTileRecords(canvas, gTwoSubCanvasTileRecords, 4);
        canvas->mFirstLineRow = ComputeFirstLineRow(0x20, CountCanvasLines(canvas), 0);
        canvas->mAlignment = 1;
        if (isSelectedOpponentKindZero != 0 && useAlternatePalette != 0) {
            canvas->mColorPaletteIndices[0] = 0xd;
        } else {
            canvas->mColorPaletteIndices[0] = 0xb;
        }
        WriteSubOamSourceEntries(gTwoSubCanvasTileRecords, 4, mOamEntries, 0x100, isSelectedOpponentKindZero, 0);
    }
    secondEntryIndex = 1;
    canvas =
        CreateCanvasFromEntry(GetTextRenderer(), GetSubObjVramAtOffset(0x2e00), 0x1c, 4, mMessages, &secondEntryIndex);
    if (canvas != NULL) {
        SetCanvasTileRecords(canvas, gTwoSubCanvasTileRecords, 4);
        canvas->mFirstLineRow = ComputeFirstLineRow(0x20, CountCanvasLines(canvas), 0);
        canvas->mAlignment = 1;
        if (isSelectedOpponentKindZero == 0 && useAlternatePalette != 0) {
            canvas->mColorPaletteIndices[0] = 0xd;
        } else {
            canvas->mColorPaletteIndices[0] = 0xb;
        }
        WriteSubOamSourceEntries(gTwoSubCanvasTileRecords, 4, &mOamEntries[4], 0x170,
                                 isSelectedOpponentKindZero ? 0 : 1, 0);
    }
    mFirstPositionX = 0;
    mFirstPositionY = 0;
    mSecondPositionX = 0;
    mSecondPositionY = 0;
}

void TextPanel::SetupMainCanvasWrapper(s32 *entryIndexPtr) {
    SetupMainCanvas(entryIndexPtr, 0xeb8, 0);
}

NicknameText gArgumentSourceText;

const TileRecord gSubCanvasTileRecords[4] = {{0x0, 0x0, 0x0, 0x0, 0xc0004000},
                                             {0x8, 0x0, 0x20, 0x0, 0xc0004000},
                                             {0x10, 0x0, 0x40, 0x0, 0xc0004000},
                                             {0x18, 0x0, 0x60, 0x0, 0xc0004000}};
const TileRecord gTwoMainCanvasTileRecords[5] = {{0x0, 0x0, 0x0, 0x0, 0x80004000},
                                                 {0x4, 0x0, 0x8, 0x0, 0x80004000},
                                                 {0x8, 0x0, 0x10, 0x0, 0x80004000},
                                                 {0xc, 0x0, 0x18, 0x0, 0x80004000},
                                                 {0x10, 0x0, 0x20, 0x0, 0x40000000}};

void TextPanel::SetupTwoMainCanvases(s32 firstPositionX, s32 firstPositionY, s32 secondPositionX, s32 secondPositionY) {
    TextRenderer *renderer;
    s32 firstEntryIndex;
    s32 secondEntryIndex;
    TextRenderCanvas *canvas;

    mDrawFunc = &TextPanel::AddTwoCanvasMainOamEntrySets;
    ResetOamEntries();
    renderer = GetTextRenderer();
    firstEntryIndex = 0x13;
    canvas = CreateCanvasFromEntry(renderer, GetMainObjVramAtOffset(0x1d700), 0x12, 2, mMessages, &firstEntryIndex);
    if (canvas != NULL) {
        SetCanvasTileRecords(canvas, gTwoMainCanvasTileRecords, 5);
        canvas->mFirstLineRow = ComputeFirstLineRow(0x10, CountCanvasLines(canvas), 0);
        canvas->mAlignment = 0;
        WriteMainOamSourceEntries(gTwoMainCanvasTileRecords, 5, mOamEntries, 0xeb8, 0, 0);
    }
    secondEntryIndex = 0x14;
    CopyToArgumentText(renderer, 0, &gArgumentSourceText);
    canvas = CreateCanvasFromEntry(renderer, GetMainObjVramAtOffset(0x1db80), 0x12, 2, mMessages, &secondEntryIndex);
    if (canvas != NULL) {
        SetCanvasTileRecords(canvas, gTwoMainCanvasTileRecords, 5);
        canvas->mFirstLineRow = ComputeFirstLineRow(0x10, CountCanvasLines(canvas), 0);
        canvas->mAlignment = 0;
        WriteMainOamSourceEntries(gTwoMainCanvasTileRecords, 5, &mOamEntries[5], 0xedc, 0, 0);
    }
    mFirstPositionX = firstPositionX;
    mFirstPositionY = firstPositionY;
    mSecondPositionX = secondPositionX;
    mSecondPositionY = secondPositionY;
}

const TileRecord gMainCanvasTileRecords[12] = {
    {0x0, 0x0, 0x0, 0x0, 0xc0000000},    {0x8, 0x0, 0x40, 0x0, 0xc0000000},   {0x10, 0x0, 0x80, 0x0, 0xc0000000},
    {0x18, 0x0, 0xc0, 0x0, 0x80008000},  {0x18, 0x4, 0xc8, 0x0, 0x80008000},  {0x0, 0x8, 0xd0, 0x0, 0xc0004000},
    {0x8, 0x8, 0xf0, 0x0, 0xc0004000},   {0x10, 0x8, 0x110, 0x0, 0xc0004000}, {0x18, 0x8, 0x130, 0x0, 0x80008000},
    {0x1a, 0x0, 0x138, 0x0, 0x40008000}, {0x1a, 0x4, 0x13c, 0x0, 0x40008000}, {0x1a, 0x8, 0x140, 0x0, 0x40008000}};

void TextPanel::SetupSubCanvas(s32 *entryIndexPtr, s32 firstPositionX, s32 firstPositionY) {
    TextRenderCanvas *canvas;

    mDrawFunc = &TextPanel::AddCanvasSubOamEntrySet;
    ResetOamEntries();
    canvas = CreateCanvasFromEntry(GetTextRenderer(), GetSubObjVramAtOffset(0x3000), 0x20, 4, mMessages, entryIndexPtr);
    if (canvas != NULL) {
        SetCanvasTileRecords(canvas, gSubCanvasTileRecords, 4);
        canvas->mFirstLineRow = ComputeFirstLineRow(0x20, CountCanvasLines(canvas), 0);
        canvas->mAlignment = 1;
        WriteSubOamSourceEntries(gSubCanvasTileRecords, 4, mOamEntries, 0x180, 0, 0);
    }
    mFirstPositionX = firstPositionX;
    mFirstPositionY = firstPositionY;
}

void TextPanel::SetupMainCanvasAtTileZero(s32 *entryIndexPtr) {
    SetupMainCanvas(entryIndexPtr, 0, 0);
}

void TextPanel::StartCycle() {
    mCycleFrames = 4;
    mCycleFrameIndex = 8;
    AdvanceCycle();
}

const TileRecord gCycleTileRecords[1] = {{0x0, 0x0, 0x0, 0x0, 0x40000000}};

void TextPanel::AdvanceCycle() {
    if (mCycleFrames < 0) {
        return;
    }
    mCycleFrames++;
    if (mCycleFrames < 4) {
        return;
    }
    mCycleFrames = 0;
    mCycleFrameIndex++;
    if (mCycleFrameIndex >= 8) {
        mCycleFrameIndex = 0;
    }
    u32 characterCode = mCycleFrameIndex + 0xe020;
    CharacterText cycleText;
    cycleText.WriteCharacter(characterCode);
    TextRenderer *renderer = GetTextRenderer();
    TextRenderCanvas *canvas =
        CreateCanvasFromText(renderer, GetMainObjVramAtOffset(0x1c600), 2, 2, &cycleText, GetSecondFont());
    if (canvas != NULL) {
        SetCanvasTileRecords(canvas, gCycleTileRecords, 1);
        canvas->mColorPaletteIndices[0] = 0xd;
        canvas->mHasShadow = FALSE;
        WriteMainOamSourceEntries(gCycleTileRecords, 1, &mCycleOamEntry, 0xe30, 2, 0);
    }
}

void TextPanel::StopCycle() {
    mCycleFrames = -1;
    mCycleFrameIndex = -1;
}

void TextPanel::SetupMainCanvas(s32 *entryIndexPtr, u32 baseTile, u32 lhValue) {
    TextRenderCanvas *canvas;
    u32 lineCount;

    mDrawFunc = &TextPanel::AddCycleAndCanvasMainOamEntries;
    ResetOamEntries();
    canvas =
        CreateCanvasFromEntry(GetTextRenderer(), OBJ_VRAM_U8 + (baseTile << 5), 0x1b, 0xc, mMessages, entryIndexPtr);
    if (canvas == NULL) {
        return;
    }
    SetCanvasTileRecords(canvas, gMainCanvasTileRecords, 0xc);
    lineCount = CountCanvasLines(canvas);
    canvas->mFirstLineRow = ComputeFirstLineRow(0x60, lineCount, 3);
    canvas->mLineSpacing = 3;
    canvas->mAlignment = 1;
    canvas->mColorPaletteIndices[1] = 0xb;
    canvas->mColorPaletteIndices[2] = 0xb;
    WriteMainOamSourceEntries(gMainCanvasTileRecords, 0xc, mOamEntries, (u16) baseTile, (u16) lhValue, 0);
}

void TextPanel::AddCycleAndCanvasMainOamEntries() {
    AddCycleMainOamEntry();
    AddMainOamEntriesWithScale(&mOamEntries[0], 0x14, 0x30, 0, 0, 0, NULL, 0, NULL, 0);
}

void TextPanel::AddTwoCanvasSubOamEntrySets() {
    OamSourceEntry *secondEntries = &mOamEntries[4];
    if (!AddSubOamEntriesWithScale(&mOamEntries[0], mFirstPositionX + 0x10, mFirstPositionY + 0x34, 0x10, 0, 0, NULL, 0,
                                   NULL, 0)) {
        return;
    }
    AddSubOamEntriesWithScale(secondEntries, mSecondPositionX + 0x10, mSecondPositionY + 0x6c, 0x10, 0, 0, NULL, 0,
                              NULL, 0);
}

void TextPanel::AddTwoCanvasMainOamEntrySets() {
    OamSourceEntry *secondEntries = &mOamEntries[5];
    if (!AddMainOamEntriesWithScale(&mOamEntries[0], mFirstPositionX, mFirstPositionY, 0, 0, 0, NULL, 0, NULL, 0)) {
        return;
    }
    AddMainOamEntriesWithScale(secondEntries, mSecondPositionX, mSecondPositionY, 0, 0, 0, NULL, 0, NULL, 0);
}

void TextPanel::AddCanvasSubOamEntrySet() {
    AddSubOamEntriesWithScale(&mOamEntries[0], mFirstPositionX, mFirstPositionY, 0x10, 0, 0, NULL, 0, NULL, 0);
}

void TextPanel::AddCycleMainOamEntry() {
    if (mCycleFrames < 0) {
        return;
    }
    AddMainOamEntriesWithScale(&mCycleOamEntry, 0xd8, 0x83, 0, 0, 0, NULL, 0, NULL, 0);
}

const OamSourceEntry gEmptyOamSourceEntry = {{0x0}, {0xffff0000}};

void TextPanel::ResetOamEntries() {
    OamSourceEntry *endEntry = &mCycleOamEntry;
    OamSourceEntry *entry = mOamEntries;

    if (entry >= endEntry) {
        return;
    }
    u16 first = gEmptyOamSourceEntry.mFirstListHead;
    u16 second = gEmptyOamSourceEntry.mUnk_02;
    u16 third = gEmptyOamSourceEntry.mTileBits;
    u16 fourth = gEmptyOamSourceEntry.mUnk_06;
    do {
        entry->mFirstListHead = first;
        entry->mUnk_02 = second;
        entry->mTileBits = third;
        entry->mUnk_06 = fourth;
        entry++;
    } while (entry < endEntry);
}
