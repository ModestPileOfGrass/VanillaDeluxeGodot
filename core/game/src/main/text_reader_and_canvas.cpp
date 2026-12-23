#include "main/text_reader_and_canvas.h"
#include "main/wireless_connection_stages.h"
#include "main/text_panel.h"
#include "main/system_init_and_sleep.h"
#include "main/connection_callback_queue.h"
#include "main/sound_requests.h"
#include "main/display_and_geometry_init.h"
#include "types.h"
#include "texture_vram_key_and_range_save.h"
#include "main/file_slot.h"
#include "main/sub_oam_entries.h"
#include "main/save_blocks.h"
#include "ov011/file_table_slot_oam_entries.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_loading.h"
#include "main/main_oam_entries.h"
#include "registers.h"
#include "fixed_point_graphics_setup.h"
#include "cpu_copy_clear_16.h"
#include "cache_range_operations.h"
#include "reset_interrupts_halt_5.h"
#include "wireless_system_commands.h"
#include "linked_list_ops.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "main/file_ids.h"
#include "main/input_repeat.h"
#include "main/sound_ids.h"

enum {
    HANDLER_INSERT_FOURTH_ARGUMENT_TEXT,
    HANDLER_SET_COLOR_INDEX,
    HANDLER_INSERT_THIRD_ARGUMENT_TEXT,
};

enum {
    HANDLER_INSERT_NICKNAME_TEXT,
    HANDLER_INSERT_FIRST_ARGUMENT_TEXT,
    HANDLER_INSERT_NUMBER_TEXT,
    HANDLER_INSERT_SECOND_ARGUMENT_TEXT,
};

enum {
    HANDLER_MEASURER_INSERT_FOURTH_ARGUMENT_TEXT,
    HANDLER_MEASURER_INSERT_NICKNAME_TEXT,
    HANDLER_MEASURER_INSERT_FIRST_ARGUMENT_TEXT,
};

u8 ComputeFirstLineRow(s32 areaHeight, s32 lineCount, s32 lineSpacing) {
    u8 row;
    s32 freeHalf = (areaHeight - (lineCount << 4) - lineSpacing * (lineCount - 1)) / 2;
    row = 0;
    if (freeHalf > 0) {
        row = freeHalf;
    }
    return row;
}

void TextPanel::WriteSubOamSourceEntries(const TileRecord *tileRecords, s32 recordCount, OamSourceEntry *entries,
                                         u16 tileBase, u16 lhValue, u16 phValue) {
    s32 i;
    OamSourceEntry *entry = entries;
    u32 entryIndexByte;
    i = 0;
    i = (u8) i;
    i = (u32) i;
    entryIndexByte = (u8) i;
    i = entryIndexByte;
    while (i < recordCount) {
        i++;
        entry->mYh = tileRecords->mRow << 3;
        entry->mUnk_08h = 0;
        entry->mFlagBits6To7h = 0;
        entry->mUnk_0ch = 0;
        entry->mUnk_0dh = 0;
        entry->mShapeIndexh = (u16) ((s32) tileRecords->mShapeSizeBits >> 14 & 3);
        entry->mXh = (u16) (tileRecords->mColumn << 3);
        entry->mMatrixIndexh = 0;
        entry->mSizeIndexh = (u16) ((s32) tileRecords->mShapeSizeBits >> 30 & 3);
        entry->mTh = (u16) (tileBase + tileRecords->mTileIndex);
        entry->mFlagBits4To5h = phValue;
        entry->mAddendFieldh = lhValue;
        entry->mUnk_06 = entryIndexByte;
        tileRecords++;
        entry++;
    }

    entries[recordCount - 1].mUnk_06 = 0xffff;
}

void RunMessageScreenWithLcdAndSound(void) {
    TextPanel panel;

    gMessageScreenPanel = &panel;
    SetupMessageScreen();
    EnableLcdPowerAndRestoreBacklight();
    StartSoundId(SE_SYS_WARNING, NULL);
    RunFirstTwoMessageFrames();
    gAfterIrqWaitHook = UpdateMessageScreen;
    ClearSleepStateDelayedUpdateLoop();
}

void RunMessageScreen(void) {
    TextPanel panel;

    gMessageScreenPanel = &panel;
    SetupMessageScreen();
    RunFirstTwoMessageFrames();
    gAfterIrqWaitHook = UpdateMessageScreen;
    ClearSleepStateDelayedUpdateLoop();
}

static inline BOOL IsBootTypeMultiBootChild(void) {
    return SYSTEM_WORK_PTR->mWmBootBuf.mBootType == BOOT_INFO_BOOT_TYPE_MULTIBOOT_CHILD;
}

void SetupMessageScreen(void) {
    s32 entryIndex;

    reg_GX_DISPCNT &= ~0x1f00;
    reg_GXS_DB_DISPCNT &= ~0x1f00;
    DisableEachBank();
    GX_SetBankForOBJ(1);
    GX_SetGraphicsMode(1, 0, 0);
    GXS_SetGraphicsMode(0);
    reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffcfffef) | 0x200010;
    reg_GX_POWCNT |= 0x8000;
    reg_G2_BLDCNT = 0;
    reg_G2S_DB_BLDCNT = 0;
    reg_GX_DISPCNT &= ~0xe000;
    reg_GXS_DB_DISPCNT &= ~0xe000;
    MIi_CpuClear16(0x3def, OBJ_PLTT_U8 + 0x1c, 2);
    MIi_CpuClear16(0x7fff, OBJ_PLTT_U8 + 0x1e, 2);
    MIi_CpuClear16(0, BG_PLTT_PTR, 2);
    MIi_CpuClear16(0, SUB_BG_PLTT_PTR, 2);
    gMessageScreenPanel->LoadMessages(2);
    entryIndex = IsBootTypeMultiBootChild() ? 0x13 : 0x12;
    gMessageScreenPanel->SetupMainCanvasAtTileZero(&entryIndex);
    RenderTextCanvases();
    StopSeqAndClearRequest(0);
}

void RunFirstTwoMessageFrames(void) {
    UpdateInputAndRepeatBits();
    ResetOamBuffersWrapper();
    gMessageScreenPanel->Draw();
    gElapsedFrames++;
    SuspendUntilIrqCountReached();
    AdvanceConnection();
    UpdateSoundRequest();
    FlushTextCanvases();
    WriteBgScrollThenBuildAndUploadOam();
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x1f00) | 0x1000;
    UpdateInputAndRepeatBits();
    ResetOamBuffersWrapper();
    gMessageScreenPanel->Draw();
    gElapsedFrames++;
}

s32 UpdateMessageScreen(void) {
    AdvanceConnection();
    UpdateSoundRequest();
    FlushTextCanvases();
    WriteBgScrollThenBuildAndUploadOam();
    UpdateInputAndRepeatBits();
    ResetOamBuffersWrapper();
    gMessageScreenPanel->Draw();
    if (!IsBootTypeMultiBootChild()) {
        if (gParticipantInputBits[gOwnParticipantInputIndex].mDownBits & 1) {
            UpdateSleepWhileStateThenForward(0x10100);
        }
    }
    gElapsedFrames++;
    return 1;
}

TextSystem::~TextSystem() {}

void ReadPtrStack::PopAll() {
    while (!IsEmpty()) {
        Pop();
    }
}

void ReadPtrStack::Pop() {
    if (mCount != 0) {
        mCount--;
        mReadPtrs[mCount] = NULL;
    }
}

u8 **ReadPtrStack::GetTop() {
    return &mReadPtrs[mCount - 1];
}

void ReadPtrStack::Push(u8 **readPtrAddress) {
    u32 count = mCount;
    if (count < 3) {
        mCount = count + 1;
        mReadPtrs[count] = *readPtrAddress;
    }
}

BOOL ReadPtrStack::IsEmpty() {
    return mCount == 0;
}

void ReadPtrStack::NopAfterClearReadPtrs() {}

void ReadPtrStack::Init() {
    u32 i;

    mCount = 0;
    for (i = 0; i < 3; i++) {
        mReadPtrs[i] = NULL;
    }
}

u32 GetMessageFileId(u32 messageFileIndex) {
    return gMessageFileIds[messageFileIndex];
}

void LoadFontWrapper(NNSG2dFont *font, u32 fileId) {
    LoadFont(font, fileId);
}

void LoadFont(NNSG2dFont *font, u32 fileId) {
    NNS_G2dFontInitUTF16(font, LoadFileToHeapAndStoreCache(fileId));
}

u32 ReadWordReversed(void *source) {
    u8 reversed[8];
    u8 *readPos = (u8 *) source + sizeof(u32);
    u8 *writePos = reversed;

    while (readPos != source) {
        *writePos++ = *--readPos;
    }
    return *(u32 *) reversed;
}

u32 ReadWord(void *source) {
    return *(u32 *) source;
}

u16 ReadHalfword(void *source) {
    return *(u16 *) source;
}

u8 ReadByte(void *source) {
    return *(u8 *) source;
}

EntryParser::EntryParser() {
    mEntryIndex = -1;
    mEntryOffset = 0;
    mEntrySize = 0;
    mFileData = NULL;
    MI_CpuFill8(&mUnk_08, 0, 4);
    MI_CpuFill8(&mHeaderTag, 0, 0x20);
    MI_CpuFill8(&mEntryTableTag, 0, 0x14);
    MI_CpuFill8(&mEntryDataTag, 0, 0xc);
}

EntryParser::~EntryParser() {}

bool EntryParser::ParseEntry(TextBuffer *textBuffer, void *fileData, s32 *entryIndexPtr) {
    bool succeeded;

    SetupFileData(fileData, entryIndexPtr);
    succeeded = TryReadHeader() & 1;
    if (succeeded) {
        succeeded = succeeded & TryReadEntryTable();
    }
    if (succeeded) {
        succeeded = succeeded & TryReadEntryData();
    }
    if (succeeded) {
        succeeded = succeeded & ReadEntryOffsetAndSize();
    }
    if (succeeded) {
        succeeded = succeeded & CopyEntryToBuffer(textBuffer);
    }
    return succeeded;
}

void EntryParser::SetupFileData(void *fileData, s32 *entryIndexPtr) {
    mEntryIndex = *entryIndexPtr;
    MI_CpuFill8(&mUnk_08, 0, 4);
    mEntryOffset = 0;
    mEntrySize = 0;
    MI_CpuFill8(&mHeaderTag, 0, 0x20);
    MI_CpuFill8(&mEntryTableTag, 0, 0x14);
    MI_CpuFill8(&mEntryDataTag, 0, 0xc);
    mFileData = (u8 *) fileData;
}

bool EntryParser::TryReadHeader() {
    BOOL isSecondTagMatch, isHeaderFirstWordNonzero, isPartCountExpected;

    MI_CpuCopy8(mFileData, &mHeaderTag, 0x20);
    mHeaderTag = ReadWordReversed(&mHeaderTag);
    mHeaderSecondTag = ReadWordReversed(&mHeaderSecondTag);
    mUnk_1c = ReadWord(&mUnk_1c);
    mPartCount = ReadWord(&mPartCount);
    mUnk_24 = ReadByte(&mUnk_24);
    mUnk_30 = ReadWord(&mUnk_30);
    isSecondTagMatch = mHeaderSecondTag == 0x626d6731;
    isHeaderFirstWordNonzero = mUnk_1c != 0;
    isPartCountExpected = mPartCount == 2;
    if (mHeaderTag == 0x4d455347 && isSecondTagMatch && isHeaderFirstWordNonzero && isPartCountExpected) {
        return true;
    }
    return false;
}

BOOL EntryParser::TryReadEntryTable() {
    u32 isEntryIndexInRange;
    u32 isEntryTableRowSizeSupported;
    u32 isEntryTableSecondFieldValid;
    MI_CpuCopy8(mFileData + 32, &mEntryTableTag, 20);
    mEntryTableTag = ReadWordReversed(&mEntryTableTag);
    mEntryTableSize = ReadWord(&mEntryTableSize);
    mEntryCount = ReadHalfword(&mEntryCount);
    mEntryTableRowSize = ReadHalfword(&mEntryTableRowSize);
    mUnk_40 = ReadHalfword(&mUnk_40);
    mUnk_42 = ReadByte(&mUnk_42);
    isEntryIndexInRange = mEntryIndex < mEntryCount;
    isEntryTableRowSizeSupported = mEntryTableRowSize == 4;
    isEntryTableSecondFieldValid = mUnk_40 == 0;
    if (mEntryTableTag == 0x494e4631 && isEntryIndexInRange && isEntryTableRowSizeSupported &&
        isEntryTableSecondFieldValid) {
        return TRUE;
    }
    return FALSE;
}

BOOL EntryParser::TryReadEntryData() {
    MI_CpuCopy8(mFileData + 32 + mEntryTableSize, &mEntryDataTag, 12);
    mEntryDataTag = ReadWordReversed(&mEntryDataTag);
    mEntryDataSize = ReadWord(&mEntryDataSize);
    return mEntryDataTag == 0x44415431;
}

s32 EntryParser::ReadEntryOffsetAndSize() {
    u32 offsets[2];
    s32 i = mEntryIndex;
    u32 offsetTablePos = i * 4 + 16;
    u32 isLastEntry = mEntryCount - 1 == i;
    MI_CpuCopy8(mFileData + 32 + offsetTablePos, offsets, isLastEntry ? 4 : 8);
    mEntryOffset = ReadWord(&offsets[0]);
    if (isLastEntry) {
        mEntrySize = mEntryDataSize - (mEntryOffset + 8);
    } else {
        mEntrySize = ReadWord(&offsets[1]) - mEntryOffset;
    }
    mUnk_08 = mEntryOffset;
    return 1;
}

u8 EntryParser::CopyEntryToBuffer(TextBuffer *textBuffer) {
    return textBuffer->CopyText(mFileData + 32 + mEntryTableSize + (mEntryOffset + 8));
}

DecodedCharacter *InitCharacterAt(DecodedCharacter *decodedCharacter, u16 *text) {
    decodedCharacter->mText = text;
    decodedCharacter->mCode = 0;
    decodedCharacter->mByteSize = 0;
    decodedCharacter->mInvalid = 0;
    ReadCharacter(decodedCharacter);
    return decodedCharacter;
}

void ReadCharacter(DecodedCharacter *decodedCharacter) {
    u32 code = *decodedCharacter->mText;
    u32 byteSize = 2;
    if (code <= 0xd7ff) {
    } else if (code >= 0xe000 && code <= 0xfffd) {
    } else if (code == 0xfffe) {
        decodedCharacter->mInvalid = 1;
    } else if (code == 0xffff) {
        decodedCharacter->mInvalid = 1;
    } else if (code >= 0xd800 && code <= 0xdfff) {
        decodedCharacter->mInvalid = 1;
    } else {
        code = *(u32 *) decodedCharacter->mText;
        byteSize = 4;
        if (code >= 0x10000 && code <= 0x10ffff) {
            u32 codeOffset = code - 0x10000;
            code = (((codeOffset >> 10) & 0x3ff) | 0xd800) | (((codeOffset & 0x3ff) | 0xdc00) << 16);
        } else {
            decodedCharacter->mInvalid = 1;
        }
    }
    decodedCharacter->mCode = code;
    decodedCharacter->mByteSize = byteSize;
}

u8 ReadByteAt(u8 *bytes, s32 index) {
    return bytes[index];
}

u16 ReadHalfwordAt(u8 *bytes, s32 index) {
    u8 *source = bytes + index;
    u16 value = source[0] | (source[1] << 8);
    return ReadHalfword(&value);
}

TextCommand *InitCommand(TextCommand *command, u8 *commandBytes) {
    command->mCommandType = -1;
    command->mCommandId = -1;
    command->mPayloadSize = 0;
    command->mPayload = NULL;
    command->mCommandBytes = NULL;
    if (commandBytes != NULL) {
        ReadCommand(command, commandBytes);
    }
    return command;
}

// A command record: size at byte 2, type at byte 3, id at halfword 4, payload from byte 6.
void ReadCommand(TextCommand *command, u8 *commandBytes) {
    s32 commandSize;
    s32 commandType;
    u16 commandId;
    ReadByteAt(commandBytes, 0);
    commandSize = ReadByteAt(commandBytes, 2);
    commandType = ReadByteAt(commandBytes, 3);
    commandId = ReadHalfwordAt(commandBytes, 4);
    command->mCommandType = commandType;
    command->mCommandId = commandId;
    command->mPayloadSize = commandSize - 6;
    command->mPayload = commandBytes + 6;
    command->mCommandBytes = commandBytes;
}

void ReadPayloadHalfword(TextCommand *command, u16 *output) {
    *output = ReadHalfwordAt(command->mPayload, 0);
}

u16 ReadPayloadHalfwordWrapper(TextCommand *command) {
    u16 value;
    ReadPayloadHalfword(command, &value);
    return value;
}

void TextReader::ClearReadPtrs() {
    mReadPtr = NULL;
    mReadPtrStack.PopAll();
}

TextReader::TextReader() {
    mReadPtr = NULL;
    mReadPtrStack.Init();
}

TextReader::~TextReader() {
    ClearReadPtrs();
    mReadPtrStack.NopAfterClearReadPtrs();
}

void TextReader::ResetForNewText() {}

void TextReader::FinishText() {}

void TextReader::ProcessCharacter(DecodedCharacter *decodedCharacter) {}

void TextReader::ProcessCommand(TextCommand *command) {}

// One code at the read address: 0 ends or pops a saved address, 10 ends when stopAtLineBreak is nonzero, 26 reads a
// command.
BOOL TextReader::ProcessNextCode(BOOL stopAtLineBreak) {
    BOOL shouldContinue = TRUE;
    DecodedCharacter character;
    TextCommand command;
    InitCharacterAt(&character, (u16 *) mReadPtr);
    if (character.mInvalid == 0) {
        if (character.mCode == 0) {
            if (mReadPtrStack.IsEmpty() != 0) {
                FinishText();
                shouldContinue = FALSE;
            } else {
                PopReadPtr();
            }
        } else if (stopAtLineBreak != 0 && character.mCode == TEXT_CODE_LINE_BREAK) {
            mReadPtrStack.PopAll();
            FinishText();
            shouldContinue = FALSE;
        } else if (character.mCode == TEXT_CODE_COMMAND) {
            InitCommand(&command, mReadPtr);
            mReadPtr += command.mPayloadSize + 6;
            ProcessCommand(&command);
        } else {
            mReadPtr += character.mByteSize;
            ProcessCharacter(&character);
        }
    }
    return shouldContinue;
}

void TextReader::ResetToText(u8 *text) {
    mReadPtr = text;
    ResetForNewText();
}

void TextReader::ResetToReaderState(TextReader *reader) {
    mReadPtr = reader->mReadPtr;
    mReadPtrStack = reader->mReadPtrStack;
    ResetForNewText();
}

void TextReader::PushAndReplaceReadPtr(u8 *newReadPtr) {
    if (newReadPtr == NULL) {
        return;
    }
    mReadPtrStack.Push(&mReadPtr);
    mReadPtr = newReadPtr;
}

void TextReader::PopReadPtr() {
    mReadPtr = *mReadPtrStack.GetTop();
    mReadPtrStack.Pop();
}

TextBuffer::TextBuffer() {
    mCopyFlag = 0;
    mIsCopyComplete = 0;
}

TextBuffer::~TextBuffer() {}

u8 TextBuffer::CopyText(u8 *text) {
    CopyTextWithFlag(1, text);
    return mIsCopyComplete;
}

u8 TextBuffer::CopyTextFromBuffer(TextBuffer *sourceBuffer) {
    CopyTextWithFlag(1, sourceBuffer->GetTextBuffer());
    return mIsCopyComplete;
}

void TextBuffer::CopyTextWithFlag(u32 copyFlag, u8 *text) {
    ClearReadPtrs();
    ResetToText(text);
    mIsCopyComplete = 1;
    mCopyStart = text;
    mCopyFlag = copyFlag;
    while (ProcessNextCode(0) != 0) {
    }
    mCopyFlag = 0;
    mCopyStart = NULL;
}

void TextBuffer::FinishText() {
    if (mCopyFlag != 1) {
        return;
    }
    u8 *destination = GetTextBuffer();
    u32 bufferSize = GetTextBufferSize();
    s32 readLength = mReadPtr - mCopyStart;
    u32 fitsInBuffer = readLength + 2 <= bufferSize;
    s32 copyLength = fitsInBuffer ? readLength : bufferSize - 1;
    u32 clearSize = GetTextBufferSize();
    MI_CpuFill8(GetTextBuffer(), 0, clearSize);
    MI_CpuCopy8(mCopyStart, destination, copyLength);
    if (fitsInBuffer == 0) {
        mIsCopyComplete = 0;
    }
}

CanvasText::CanvasText() {}

CanvasText::~CanvasText() {}

u32 CanvasText::GetTextBufferSize() {
    return 0x100;
}

u8 *CanvasText::GetTextBuffer() {
    return mTextBuffer;
}

NicknameText::NicknameText() {}

NicknameText::~NicknameText() {}

void WriteOwnerNickname(NicknameText *textTarget) {
    OwnerInfo info;
    u16 *nickname;
    u32 nicknameLength, bufferSize, i;
    OS_GetOwnerInfo(&info);
    nicknameLength = info.mNickNameLength;
    nickname = (u16 *) info.mNickName;
    bufferSize = textTarget->GetTextBufferSize();
    MI_CpuFill8(textTarget->GetTextBuffer(), 0, bufferSize);
    for (i = 0; i < nicknameLength; i++) {
        textTarget->mTextBuffer[i] = nickname[i];
    }
}

void WriteText(NicknameText *textTarget, NickName *source, u32 length) {
    u32 count, bufferSize, i;
    bufferSize = textTarget->GetTextBufferSize();
    MI_CpuFill8(textTarget->GetTextBuffer(), 0, bufferSize);
    count = length;
    if (count > 10) {
        count = 10;
    }
    for (i = 0; i < count; i++) {
        textTarget->mTextBuffer[i] = source->mGlyphCodes[i];
    }
}

u32 NicknameText::GetTextBufferSize() {
    return 22;
}

u8 *NicknameText::GetTextBuffer() {
    return (u8 *) mTextBuffer;
}

ArgumentText::ArgumentText() {}

ArgumentText::~ArgumentText() {}

u32 ArgumentText::GetTextBufferSize() {
    return 0x40;
}

u8 *ArgumentText::GetTextBuffer() {
    return mTextBuffer;
}

HalfwordTextBuffer::HalfwordTextBuffer() {}

HalfwordTextBuffer::~HalfwordTextBuffer() {}

void HalfwordTextBuffer::WriteDecimal(u32 number) {
    u16 digits[10];
    u32 bufferSize = GetTextBufferSize();
    MI_CpuFill8(GetTextBuffer(), 0, bufferSize);
    if (number == 0) {
        mTextBuffer[0] = gAsciiDigits[0];
        return;
    }
    u32 i = 0;
    s32 j;
    do {
        u32 quotient = number / 10;
        digits[i] = gAsciiDigits[number - quotient * 10];
        number = quotient;
        if (number == 0) {
            break;
        }
        i++;
    } while (i < 10);
    j = i;
    u16 *bufferEnd = &mTextBuffer[10];
    u16 *writePtr = &mTextBuffer[0];
    for (; writePtr < bufferEnd && j >= 0; j--) {
        *writePtr++ = digits[j];
    }
}

u32 HalfwordTextBuffer::GetTextBufferSize() {
    return 22;
}

u8 *HalfwordTextBuffer::GetTextBuffer() {
    return (u8 *) mTextBuffer;
}

u32 ReadEntryIntoBuffer(EntryParser *entryParser, TextBuffer *textBuffer, void *fileData, s32 *entryIndexPtr) {
    u32 result = 0;
    u32 bufferSize = textBuffer->GetTextBufferSize();
    MI_CpuFill8(textBuffer->GetTextBuffer(), result, bufferSize);
    if (entryParser->ParseEntry(textBuffer, fileData, entryIndexPtr) != 0) {
        result = 1;
    }
    return result;
}

void SetCanvasTileRecords(TextRenderCanvas *canvas, const TileRecord *tileRecords, s32 recordCount) {
    canvas->mTileRecords = tileRecords;
    canvas->mTileRecordCount = recordCount;
}

u32 CountCanvasLines(TextRenderCanvas *canvas) {
    return canvas->mMeasurer->CountLines(canvas->mText.GetTextBuffer());
}

s32 MeasureCanvasLineWidth(TextRenderCanvas *canvas, s32 lineIndex) {
    return canvas->mMeasurer->MeasureLineWidth(canvas->mText.GetTextBuffer(), canvas->mFont, canvas->mLetterSpacing,
                                               lineIndex);
}

TextRenderCanvas::TextRenderCanvas()
    : mMeasurer(NULL), mPixelBuffer(NULL), mTileBuffer(NULL), mBufferSize(0), mDestination(NULL), mWidthInTiles(0),
      mHeightInTiles(0), mFont(NULL), mAlignment(0), mLetterSpacing(0), mLineSpacing(0), mFirstLineRow(0),
      mHasShadow(1), mTileRecords(NULL), mTileRecordCount(0) {}

TextRenderCanvas::~TextRenderCanvas() {
    CloseCanvas();
}

void ResetCanvas(TextRenderCanvas *canvas, void *destination, s32 widthInTiles, s32 heightInTiles, NNSG2dFont *font) {
    u32 i;

    canvas->mPixelBuffer = NULL;
    canvas->mTileBuffer = NULL;
    canvas->mBufferSize = 0;
    canvas->mDestination = destination;
    canvas->mWidthInTiles = widthInTiles;
    canvas->mHeightInTiles = heightInTiles;
    u32 bufferSize = canvas->mText.GetTextBufferSize();
    MI_CpuFill8(canvas->mText.GetTextBuffer(), 0, bufferSize);
    canvas->mFont = font;
    canvas->mAlignment = 0;
    for (i = 0; i < 3; i++) {
        canvas->mColorPaletteIndices[i] = 13;
    }
    canvas->mColorPaletteIndices[3] = 0;
    canvas->mLetterSpacing = 1;
    canvas->mLineSpacing = 0;
    canvas->mFirstLineRow = 0;
    canvas->mHasShadow = 1;
    canvas->mTileRecords = NULL;
    canvas->mTileRecordCount = 0;
}

void TextRenderCanvas::CloseCanvas() {
    FreeCanvasBuffers(this);
    mDestination = NULL;
}

u32 TryInitCanvasBuffers(TextRenderCanvas *canvas) {
    u32 bufferSize = (canvas->mWidthInTiles * canvas->mHeightInTiles) << 5;
    u8 *pixelBuffer = (u8 *) AllocFromCurrentHeapEx(bufferSize, -4);
    u8 *tileBuffer = (u8 *) AllocFromCurrentHeapEx(bufferSize, -4);
    canvas->mPixelBuffer = pixelBuffer;
    canvas->mTileBuffer = tileBuffer;
    canvas->mBufferSize = bufferSize;
    if (pixelBuffer != NULL && tileBuffer != NULL) {
        return 1;
    }
    return 0;
}

void FreeCanvasBuffers(TextRenderCanvas *canvas) {
    if (canvas->mPixelBuffer != NULL) {
        FreeToCurrentHeap(canvas->mPixelBuffer);
        canvas->mPixelBuffer = NULL;
    }
    if (canvas->mTileBuffer != NULL) {
        FreeToCurrentHeap(canvas->mTileBuffer);
        canvas->mTileBuffer = NULL;
    }
    canvas->mBufferSize = 0;
}

void TextRenderCanvas::FillBackground() {
    u8 background = mColorPaletteIndices[3];
    u8 fillByte = background | (background << 4);
    MI_CpuFill8(mPixelBuffer, fillByte, mBufferSize);
    MI_CpuFill8(mTileBuffer, fillByte, mBufferSize);
}

TextMeasurer::TextMeasurer(TextRenderer *renderer)
    : mRenderer(renderer), mResult(0), mFont(NULL), mLetterSpacing(0), mMeasureKind(3) {}

TextMeasurer::~TextMeasurer() {}

u32 TextMeasurer::MeasureCurrentLineWidth(TextRenderer *renderer, NNSG2dFont *font, u32 letterSpacing) {
    mMeasureKind = 0;
    mResult = 0;
    mFont = font;
    mLetterSpacing = letterSpacing;
    ClearReadPtrs();
    ResetToReaderState(renderer);
    while (ProcessNextCode(1) != 0) {
    }
    mMeasureKind = 3;
    return mResult;
}

s32 TextMeasurer::MeasureLineWidth(u8 *text, NNSG2dFont *font, u32 letterSpacing, u32 lineIndex) {
    mMeasureKind = 1;
    mResult = 0;
    mFont = font;
    mLetterSpacing = letterSpacing;
    mLineIndex = lineIndex;
    mLinesSeen = 0;
    ClearReadPtrs();
    ResetToText(text);
    while (ProcessNextCode(0) != 0) {
    }
    mMeasureKind = 3;
    if (mLinesSeen >= mLineIndex) {
        return mResult;
    }
    return -1;
}

u32 TextMeasurer::CountLines(u8 *text) {
    mMeasureKind = 2;
    mResult = 1;
    ClearReadPtrs();
    ResetToText(text);
    while (ProcessNextCode(0) != 0) {
    }
    mMeasureKind = 3;
    return mResult;
}

u32 TextMeasurer::GetCharacterAdvance(u32 characterCode) {
    NNSG2dFont *font = mFont;
    u32 glyphIndex = NNS_G2dFontFindGlyphIndex(font, (u16) characterCode);
    if (glyphIndex == 0xffff) {
        glyphIndex = font->mUnk_00->mUnk_02;
    }
    GlyphWidth *glyphWidths = (GlyphWidth *) NNS_G2dFontGetCharWidthsFromIndex(font, glyphIndex);
    return glyphWidths->mAdvance + mLetterSpacing;
}

void TextMeasurer::ProcessCharacter(DecodedCharacter *decodedCharacter) {
    s32 measureKind = mMeasureKind;
    u32 character = decodedCharacter->mCode;
    if (measureKind == 0) {
        mResult += GetCharacterAdvance(character);
    } else if (measureKind == 1) {
        if (character == TEXT_CODE_LINE_BREAK) {
            mLinesSeen++;
        } else if (mLineIndex == mLinesSeen) {
            mResult += GetCharacterAdvance(character);
        }
    } else if (measureKind == 2) {
        if (character == TEXT_CODE_LINE_BREAK) {
            mResult++;
        }
    }
}

void TextMeasurer::ProcessCommand(TextCommand *command) {
    static MeasurerCommandEntry handlerTable[6] = {
        {1, 0, HandlerFor(HANDLER_MEASURER_INSERT_NICKNAME_TEXT)},
        {1, 1, &TextMeasurer::InsertNumberText},
        {1, 2, HandlerFor(HANDLER_MEASURER_INSERT_FIRST_ARGUMENT_TEXT)},
        {1, 3, &TextMeasurer::InsertSecondArgumentText},
        {1, 4, &TextMeasurer::InsertThirdArgumentText},
        {1, 5, HandlerFor(HANDLER_MEASURER_INSERT_FOURTH_ARGUMENT_TEXT)},
    };
    u32 commandType = command->mCommandType;
    u32 commandId = command->mCommandId;
    MeasurerCommandEntry *tableEnd = handlerTable + 6;
    MeasurerCommandEntry *entry;
    for (entry = handlerTable; entry < tableEnd; entry++) {
        if (entry->mCommandType == commandType && entry->mCommandId == commandId) {
            TextMeasurerFn *handlerSlot = &entry->mHandlerFunc;
            (this->**handlerSlot)(command);
            return;
        }
    }
}

TileRecord gLineTileRecords[8] = {
    {0, 0, 0, 0, 0xc0000000},        {8, 0, 0x40, 0, 0xc0000000},     {0x10, 0, 0x80, 0, 0xc0000000},
    {0x18, 0, 0xc0, 0, 0xc0008000},  {0, 8, 0xe0, 0, 0xc0004000},     {8, 8, 0x100, 0, 0xc0004000},
    {0x10, 8, 0x120, 0, 0xc0004000}, {0x18, 8, 0x140, 0, 0x80000000},
};
inline TextRendererFn TextRenderer::HandlerForThirdFourthArgumentOrColor(s32 use) {
    return use == HANDLER_INSERT_THIRD_ARGUMENT_TEXT ? &TextRenderer::InsertThirdArgumentText
           : use == HANDLER_INSERT_FOURTH_ARGUMENT_TEXT ? &TextRenderer::InsertFourthArgumentText
           : &TextRenderer::SetColorIndex;
}
void TextMeasurer::InsertNicknameText(TextCommand *) {
    PushAndReplaceReadPtr(mRenderer->mNicknameText.GetTextBuffer());
}

void TextMeasurer::InsertNumberText(TextCommand *) {
    PushAndReplaceReadPtr(mRenderer->mNumberText.GetTextBuffer());
}

void TextMeasurer::InsertFirstArgumentText(TextCommand *) {
    PushAndReplaceReadPtr(mRenderer->mArgumentTexts[0].GetTextBuffer());
}

void TextMeasurer::InsertSecondArgumentText(TextCommand *) {
    PushAndReplaceReadPtr(mRenderer->mArgumentTexts[1].GetTextBuffer());
}

void TextMeasurer::InsertThirdArgumentText(TextCommand *) {
    PushAndReplaceReadPtr(mRenderer->mArgumentTexts[2].GetTextBuffer());
}

void TextMeasurer::InsertFourthArgumentText(TextCommand *) {
    PushAndReplaceReadPtr(mRenderer->mArgumentTexts[3].GetTextBuffer());
}

TextRenderCanvas *CreateCanvasFromEntry(TextRenderer *renderer, void *destination, s32 widthInTiles, s32 heightInTiles,
                                        void *fileData, s32 *entryIndexPtr) {
    TextRenderCanvas *canvas = renderer->FindFreeCanvas();
    if (canvas != NULL) {
        u32 failed = 0;
        ResetCanvas(canvas, destination, widthInTiles, heightInTiles, GetFirstFont());
        if (TryInitCanvasBuffers(canvas) != 0) {
            if (ReadEntryIntoBuffer(GetEntryParser(), &canvas->mText, fileData, entryIndexPtr) == 0) {
                failed = 1;
            }
        } else {
            failed = 1;
        }
        if (failed != 0) {
            canvas->CloseCanvas();
            canvas = NULL;
        }
    }
    return canvas;
}

TextRenderCanvas *CreateCanvasFromText(TextRenderer *renderer, void *destination, s32 widthInTiles, s32 heightInTiles,
                                       TextBuffer *sourceBuffer, NNSG2dFont *font) {
    TextRenderCanvas *canvas = renderer->FindFreeCanvas();
    if (canvas != NULL) {
        u32 failed = 0;
        ResetCanvas(canvas, destination, widthInTiles, heightInTiles, font);
        if (TryInitCanvasBuffers(canvas) != 0) {
            if (canvas->mText.CopyTextFromBuffer(sourceBuffer) == 0) {
                failed = 1;
            }
        } else {
            failed = 1;
        }
        if (failed != 0) {
            canvas->CloseCanvas();
            canvas = NULL;
        }
    }
    return canvas;
}

u32 ReadEntryToArgumentText(TextRenderer *renderer, s32 argumentIndex, void *fileData, s32 *entryIndexPtr) {
    return ReadEntryIntoBuffer(GetEntryParser(), renderer->mArgumentTexts + argumentIndex, fileData, entryIndexPtr);
}

u32 CopyToArgumentText(TextRenderer *renderer, s32 argumentIndex, TextBuffer *sourceBuffer) {
    return (renderer->mArgumentTexts + argumentIndex)->CopyTextFromBuffer(sourceBuffer);
}

void TextRenderer::ClearArgumentTexts(s32 argumentIndex) {
    if (argumentIndex < 4) {
        ArgumentText *singleText = mArgumentTexts + argumentIndex;
        u32 singleSize = singleText->GetTextBufferSize();
        MI_CpuFill8(singleText->GetTextBuffer(), 0, singleSize);
    } else {
        ArgumentText *textEnd = &mArgumentTexts[4];
        ArgumentText *eachText = mArgumentTexts;
        for (; eachText < textEnd; eachText++) {
            u32 eachSize = eachText->GetTextBufferSize();
            MI_CpuFill8(eachText->GetTextBuffer(), 0, eachSize);
        }
    }
}

TextRenderer::TextRenderer()
    : mCurrentCanvas(NULL), mCursorColumn(0), mCursorRow(0), mPassColumnOffset(0), mPassRowOffset(0),
      mPassPixelValue(0), mColorIndex(0), mMeasurer(this) {
    TextRenderCanvas *canvasEnd = mCanvases + 16;
    TextRenderCanvas *canvas = mCanvases;
    for (; canvas < canvasEnd; canvas++) {
        canvas->mMeasurer = &mMeasurer;
    }
}

TextRenderer::~TextRenderer() {}

void TextRenderer::ResetTextSources() {
    WriteOwnerNickname(&mNicknameText);
    u32 bufferSize = mNumberText.GetTextBufferSize();
    MI_CpuFill8(mNumberText.GetTextBuffer(), 0, bufferSize);
    ClearArgumentTexts(4);
}

void TextRenderer::RenderBusyCanvases() {
    TextRenderCanvas *canvasEnd = &mCanvases[16];
    TextRenderCanvas *canvas = mCanvases;
    for (; canvas < canvasEnd; canvas++) {
        if (canvas->mDestination != NULL) {
            RenderCanvas(canvas);
        }
    }
}

void TextRenderer::FlushCanvasesToDestination() {
    TextRenderCanvas *canvasEnd = &mCanvases[16];
    TextRenderCanvas *canvas = mCanvases;
    for (; canvas < canvasEnd; canvas++) {
        if (canvas->mDestination != NULL) {
            DC_FlushRange(canvas->mTileBuffer, canvas->mBufferSize);
            MIi_CpuCopyFast(canvas->mTileBuffer, canvas->mDestination, canvas->mBufferSize);
            canvas->CloseCanvas();
        }
    }
}

void TextRenderer::ResetForNewText() {
    mCursorColumn = mPassColumnOffset;
    mCursorRow = mCurrentCanvas->mFirstLineRow + mPassRowOffset;
    mColorIndex = 0;
    RefreshCursorColumn();
}

void TextRenderer::FinishText() {
    const TileRecord *record = mCurrentCanvas->mTileRecords;
    if (record == NULL) {
        return;
    }
    const TileRecord *recordsEnd = record + mCurrentCanvas->mTileRecordCount;
    for (; record < recordsEnd; record++) {
        ConvertRecordToTiles(record);
    }
}

void TextRenderer::ProcessCharacter(DecodedCharacter *decodedCharacter) {
    DrawCharacter(decodedCharacter);
}

void TextRenderer::ProcessCommand(TextCommand *command) {
    static RendererCommandEntry handlerTable[7] = {
        {1, 0, HandlerForNicknameNumberFirstSecondArgument(HANDLER_INSERT_NICKNAME_TEXT)},
        {1, 1, HandlerForNicknameNumberFirstSecondArgument(HANDLER_INSERT_NUMBER_TEXT)},
        {1, 2, HandlerForNicknameNumberFirstSecondArgument(HANDLER_INSERT_FIRST_ARGUMENT_TEXT)},
        {1, 3, HandlerForNicknameNumberFirstSecondArgument(HANDLER_INSERT_SECOND_ARGUMENT_TEXT)},
        {1, 4, HandlerForThirdFourthArgumentOrColor(HANDLER_INSERT_THIRD_ARGUMENT_TEXT)},
        {1, 5, HandlerForThirdFourthArgumentOrColor(HANDLER_INSERT_FOURTH_ARGUMENT_TEXT)},
        {0xff, 0, HandlerForThirdFourthArgumentOrColor(HANDLER_SET_COLOR_INDEX)},
    };
    u32 commandType = command->mCommandType;
    u32 commandId = command->mCommandId;
    RendererCommandEntry *tableEnd = handlerTable + 7;
    RendererCommandEntry *entry;
    for (entry = handlerTable; entry < tableEnd; entry++) {
        if (entry->mCommandType == commandType && entry->mCommandId == commandId) {
            TextRendererFn *handlerSlot = &entry->mHandlerFunc;
            (this->**handlerSlot)(command);
            return;
        }
    }
}

inline TextRendererFn TextRenderer::HandlerForNicknameNumberFirstSecondArgument(s32 use) {
    return use == HANDLER_INSERT_SECOND_ARGUMENT_TEXT ? &TextRenderer::InsertSecondArgumentText
           : use == HANDLER_INSERT_NUMBER_TEXT ? &TextRenderer::InsertNumberText
           : use == HANDLER_INSERT_NICKNAME_TEXT ? &TextRenderer::InsertNicknameText
           : &TextRenderer::InsertFirstArgumentText;
}
TileRecord gOptionTileRecords[2] = {
    {0, 0, 0, 0, 0x80004000},
    {4, 0, 8, 0, 0x80004000},
};
const u16 gAsciiDigits[10] = {0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39};
inline TextMeasurerFn TextMeasurer::HandlerFor(s32 use) {
    return use == HANDLER_MEASURER_INSERT_FIRST_ARGUMENT_TEXT ? &TextMeasurer::InsertFirstArgumentText
           : use == HANDLER_MEASURER_INSERT_FOURTH_ARGUMENT_TEXT ? &TextMeasurer::InsertFourthArgumentText
           : &TextMeasurer::InsertNicknameText;
}
TextSystem gTextSystem;
const u32 gMessageFileIds[5] = {FILE_SCRIPT_COURSE_BMG, FILE_SCRIPT_DATA_BMG, FILE_MESSAGE_COMMON_USA_ERROR_BMG,
                                FILE_SCRIPT_GAME_BMG, FILE_MENU_TITLE_USA_VS_BMG};
TextRenderCanvas *TextRenderer::FindFreeCanvas() {
    TextRenderCanvas *canvasEnd = &mCanvases[16];
    TextRenderCanvas *canvas = mCanvases;
    TextRenderCanvas *freeCanvas = NULL;
    for (; canvas < canvasEnd; canvas++) {
        if (canvas->mDestination == NULL) {
            freeCanvas = canvas;
            break;
        }
    }
    return freeCanvas;
}

static inline NNSG2dFont *GetCanvasFont(TextRenderCanvas *canvas) {
    return canvas->mFont;
}

void TextRenderer::DrawCharacter(DecodedCharacter *decodedCharacter) {
    TextRenderCanvas *canvas = mCurrentCanvas;
    NNSG2dFont *font = GetCanvasFont(canvas);
    u32 character = decodedCharacter->mCode;
    if (character == TEXT_CODE_LINE_BREAK) {
        mCursorRow += canvas->mLineSpacing + 16;
        RefreshCursorColumn();
        return;
    }
    u32 glyphIndex = NNS_G2dFontFindGlyphIndex(font, (u16) character);
    if (glyphIndex == 0xffff) {
        glyphIndex = font->mUnk_00->mUnk_02;
    }
    GlyphSource glyph;
    glyph.mWidths = (GlyphWidth *) NNS_G2dFontGetCharWidthsFromIndex(font, glyphIndex);
    GlyphBitmapInfo *glyphTable = font->mUnk_00->mUnk_08;
    glyph.mBitmap = glyphTable->mGlyphBitmaps + glyphIndex * glyphTable->mGlyphByteSize;
    BlitGlyph(&glyph);
    mCursorColumn += glyph.mWidths->mAdvance + mCurrentCanvas->mLetterSpacing;
}

void TextRenderer::BlitGlyph(GlyphSource *glyph) {
    TextRenderCanvas *info;
    u32 bits;
    u32 colInside;
    u32 yCount;
    u32 index = mColorIndex;
    u32 xCount;
    u32 value;
    u8 *bytes;
    u32 xLimit;
    u32 shift;
    u32 colPos;
    u32 belowLimit;
    u32 rowPos;
    u32 x;
    u32 xOffset;
    u32 height;
    u32 width;
    u32 pixelIndex;
    u8 *bytePtr;
    u32 base;
    u32 flag;
    u32 y;
    u32 byteVal;
    u8 *pixels;
    u32 rowInside;
    GlyphBitmapInfo *entry;
    info = mCurrentCanvas;
    entry = info->mFont->mUnk_00->mUnk_08;
    shift = 6;
    xCount = entry->mCellWidth;
    width = info->mWidthInTiles << 3;
    xLimit = (s8) glyph->mWidths->mAdvance;
    yCount = entry->mCellHeight;
    xOffset = (s8) glyph->mWidths->mLeftOffset;
    bytes = glyph->mBitmap;
    height = info->mHeightInTiles << 3;
    base = info->mColorPaletteIndices[index];
    flag = info->mHasShadow;
    for (y = 0; y < yCount; y++) {
        rowPos = mCursorRow + y;
        rowInside = rowPos < height;
        for (x = 0; x < xCount; x++) {
            bits = *bytes;
            bits >>= shift;
            colPos = (mCursorColumn + x) + xOffset;
            colInside = colPos < width;
            bits &= 3;
            belowLimit = x < xLimit;
            if (bits && belowLimit && colInside && rowInside) {
                pixels = mCurrentCanvas->mPixelBuffer;
                pixelIndex = colPos + rowPos * width;
                bytePtr = &pixels[pixelIndex >> 1];
                byteVal = *bytePtr;
                bits = flag != 0 ? mPassPixelValue : bits;
                value = base + bits - 1;
                if (pixelIndex & 1) {
                    byteVal &= 0xf;
                    byteVal |= value << 4;
                } else {
                    byteVal &= 0xf0;
                    byteVal |= value;
                }
                *bytePtr = byteVal;
            }
            shift = (shift - 2) & 7;
            if (shift == 6) {
                bytes++;
            }
        }
    }
}

void TextRenderer::ConvertRecordToTiles(const TileRecord *record) {
    u32 blockWidth;
    u32 blockHeight;
    u32 widthInTiles = mCurrentCanvas->mWidthInTiles;
    GetBlockDimensions(&blockWidth, &blockHeight, record->mShapeSizeBits);
    u8 *tileOut = mCurrentCanvas->mTileBuffer + record->mTileIndex * 32;
    u32 endRow = record->mRow + blockHeight;
    for (u32 y = record->mRow; y < endRow; y++) {
        u32 pixelRow = y * 8;
        u32 endColumn = record->mColumn + blockWidth;
        for (u32 x = record->mColumn; x < endColumn; x++, tileOut += 32) {
            s32 byteColumn = x * 4;
            u8 *outPtr = tileOut;
            for (u32 j = 0; j < 8; j++) {
                s32 rowOffset = (pixelRow + j) * (widthInTiles * 4);
                for (u32 byteIndex = 0; byteIndex < 4; byteIndex++) {
                    *outPtr++ = mCurrentCanvas->mPixelBuffer[rowOffset + (byteColumn + byteIndex)];
                }
            }
        }
    }
}

void GetBlockDimensions(u32 *widthOut, u32 *heightOut, u32 shapeSizeBits) {
    u32 x = 0;
    u32 y = 0;
    if (shapeSizeBits == 0) {
        x = 1;
        y = 1;
    } else if (shapeSizeBits == 0x40000000) {
        x = 2;
        y = 2;
    } else if (shapeSizeBits == 0x80000000) {
        x = 4;
        y = 4;
    } else if (shapeSizeBits == 0xc0000000) {
        x = 8;
        y = 8;
    } else if (shapeSizeBits == 0x4000) {
        x = 2;
        y = 1;
    } else if (shapeSizeBits == 0x40004000) {
        x = 4;
        y = 1;
    } else if (shapeSizeBits == 0x80004000) {
        x = 4;
        y = 2;
    } else if (shapeSizeBits == 0xc0004000) {
        x = 8;
        y = 4;
    } else if (shapeSizeBits == 0x8000) {
        x = 1;
        y = 2;
    } else if (shapeSizeBits == 0x40008000) {
        x = 1;
        y = 4;
    } else if (shapeSizeBits == 0x80008000) {
        x = 2;
        y = 4;
    } else if (shapeSizeBits == 0xc0008000) {
        x = 4;
        y = 8;
    }
    *widthOut = x;
    *heightOut = y;
}

void TextRenderer::RefreshCursorColumn() {
    TextRenderCanvas *canvas = mCurrentCanvas;
    u32 alignment = canvas->mAlignment;
    if (alignment == 0) {
        mCursorColumn = 0;
    } else {
        u32 width = mMeasurer.MeasureCurrentLineWidth(this, canvas->mFont, canvas->mLetterSpacing);
        u32 canvasWidth = mCurrentCanvas->mWidthInTiles << 3;
        if (width >= canvasWidth) {
            mCursorColumn = 0;
        } else {
            width = canvasWidth - width;
            if (alignment == 1) {
                mCursorColumn = (width + 1) >> 1;
            } else {
                mCursorColumn = width;
            }
        }
    }
    mCursorColumn += mPassColumnOffset;
}

void TextRenderer::RenderCanvas(TextRenderCanvas *canvas) {
    mCurrentCanvas = canvas;
    mCurrentCanvas->FillBackground();
    u8 *text = canvas->mText.GetTextBuffer();
    if (canvas->mHasShadow != 0) {
        mPassColumnOffset = 0;
        mPassRowOffset = 1;
        mPassPixelValue = 2;
        ClearReadPtrs();
        ResetToText(text);
        while (ProcessNextCode(0) != 0) {
        }
        mPassColumnOffset = 1;
        mPassRowOffset = 1;
        mPassPixelValue = 2;
        ClearReadPtrs();
        ResetToText(text);
        while (ProcessNextCode(0) != 0) {
        }
    }
    mPassColumnOffset = 0;
    mPassRowOffset = 0;
    mPassPixelValue = 3;
    ClearReadPtrs();
    ResetToText(text);
    while (ProcessNextCode(0) != 0) {
    }
    mCurrentCanvas = NULL;
}

void TextRenderer::InsertNicknameText(TextCommand *) {
    PushAndReplaceReadPtr(mNicknameText.GetTextBuffer());
}

void TextRenderer::InsertNumberText(TextCommand *) {
    PushAndReplaceReadPtr(mNumberText.GetTextBuffer());
}

void TextRenderer::InsertFirstArgumentText(TextCommand *) {
    PushAndReplaceReadPtr(mArgumentTexts[0].GetTextBuffer());
}

void TextRenderer::InsertSecondArgumentText(TextCommand *) {
    PushAndReplaceReadPtr(mArgumentTexts[1].GetTextBuffer());
}

void TextRenderer::InsertThirdArgumentText(TextCommand *) {
    PushAndReplaceReadPtr(mArgumentTexts[2].GetTextBuffer());
}

void TextRenderer::InsertFourthArgumentText(TextCommand *) {
    PushAndReplaceReadPtr(mArgumentTexts[3].GetTextBuffer());
}

void TextRenderer::SetColorIndex(TextCommand *command) {
    mColorIndex = ReadPayloadHalfwordWrapper(command);
}

NNSG2dFont *GetFirstFont(void) {
    return &gTextSystem.mFonts[0];
}

NNSG2dFont *GetSecondFont(void) {
    return &gTextSystem.mFonts[1];
}

EntryParser *GetEntryParser(void) {
    return &gTextSystem.mEntryParser;
}

TextRenderer *GetTextRenderer(void) {
    return &gTextSystem.mTextRenderer;
}

void LoadFontsAndResetTextSources(void) {
    LoadFontWrapper(&gTextSystem.mFonts[0], 0xca03);
    LoadFontWrapper(&gTextSystem.mFonts[1], 0xca04);
    gTextSystem.mTextRenderer.ResetTextSources();
}

void RenderTextCanvases(void) {
    gTextSystem.mTextRenderer.RenderBusyCanvases();
}

void FlushTextCanvases(void) {
    gTextSystem.mTextRenderer.FlushCanvasesToDestination();
}

void WriteMainOamSourceEntries(const TileRecord *tileRecords, s32 recordCount, OamSourceEntry *entries, u32 tileBase,
                               u16 lhValue, u16 phValue) {
    s32 i;
    OamSourceEntry *entry = entries;
    for (i = 0; i < recordCount; i++) {
        entry->mYh = tileRecords->mRow << 3;
        entry->mUnk_08h = 0;
        entry->mFlagBits6To7h = 0;
        entry->mUnk_0ch = 0;
        entry->mUnk_0dh = 0;
        entry->mShapeIndexh = ((s32) tileRecords->mShapeSizeBits >> 14) & 3;
        entry->mXh = tileRecords->mColumn << 3;
        entry->mMatrixIndexh = 0;
        entry->mSizeIndexh = ((s32) tileRecords->mShapeSizeBits >> 30) & 3;
        entry->mTh = (tileBase + tileRecords->mTileIndex) >> 2;
        entry->mFlagBits4To5h = phValue;
        entry->mAddendFieldh = lhValue;
        entry->mUnk_06 = 0;
        tileRecords++;
        entry++;
    }
    entries[recordCount - 1].mUnk_06 = 0xffff;
}

void AddShiftedOamTableWithScale(s32 columnShift, s32 rowShift, PlaneVector *scale) {
    AddMainOamEntriesWithScale(gFileTableSlot0Tables0Entry2, columnShift + 0x80, rowShift + 0x60, 0, 0, 0, scale, 0,
                               NULL, 0);
}

void AddShiftedOamEntry(s32 columnShift, s32 rowShift) {
    AddMainOamEntriesWithScale(&gFileTableSlot0Tables0Entry3, columnShift + 0xdc, rowShift + 0x87, 0, 0, 0, NULL, 0,
                               NULL, 0);
}

ChoicePanel::ChoicePanel() {}

ChoicePanel::~ChoicePanel() {}

TextRenderCanvas *ChoicePanel::CreateLinesCanvasAt(void *fileData, s32 *entryIndexPtr, u32 destinationOffset) {
    u32 i;
    TextRenderCanvas *canvas;
    u32 tile = (destinationOffset << 11) >> 16;

    WriteMainOamSourceEntries(gLineTileRecords, 8, mLineEntries, tile, 0, 0);
    canvas = CreateCanvasFromEntry(GetTextRenderer(), OBJ_VRAM_U8 + (tile << 5), 0x1c, 0xc, fileData, entryIndexPtr);
    for (i = 0; i < 6; i++) {
        mLineLeftX[i] = 0x30;
        mLineRightX[i] = 0xd0;
    }
    if (canvas != NULL) {
        SetCanvasTileRecords(canvas, gLineTileRecords, 8);
        mLineCount = CountCanvasLines(canvas);
        RefreshLineOffsetY(mLineCount);
        canvas->mFirstLineRow = 0;
        canvas->mLineSpacing = 3;
        canvas->mColorPaletteIndices[0] = 13;
        canvas->mAlignment = 1;
        for (i = 0; i < mLineCount; i++) {
            s32 extent = MeasureCanvasLineWidth(canvas, i);
            if (extent >= 0) {
                extent = (extent >> 1) + 4;
                mLineLeftX[i] = 0x80 - extent;
                mLineRightX[i] = 0x80 + extent;
            }
        }
    }
    mDrawState = CHOICE_PANEL_DRAW_SKIP_ONCE;
    return canvas;
}

TextRenderCanvas *ChoicePanel::CreateLinesCanvas(void *fileData, s32 *entryIndexPtr) {
    return CreateLinesCanvasAt(fileData, entryIndexPtr, 0x1d580);
}

void ChoicePanel::DrawLinesAndOptions(s32 columnShift, s32 rowShift) {
    if (mDrawState == CHOICE_PANEL_DRAW_HIDDEN) {
        return;
    }
    if (mDrawState == CHOICE_PANEL_DRAW_SKIP_ONCE) {
        mDrawState = CHOICE_PANEL_DRAW_NORMAL;
        return;
    }
    AddMainOamEntriesWithScale(mLineEntries, columnShift + 0x10, rowShift + 0x30 + mLineOffsetY, 0, 0, 0, NULL, 0, NULL,
                               0);
    if (mOptionsVisible != TRUE) {
        return;
    }
    AddMainOamEntriesWithScale(mRightOptionEntries, columnShift + 0x90, rowShift + 0x7e, 0, 0, 0, NULL, 0, NULL, 0);
    AddMainOamEntriesWithScale(mLeftOptionEntries, columnShift + 0x30, rowShift + 0x7e, 0, 0, 0, NULL, 0, NULL, 0);
}

void ChoicePanel::DrawSelectedEdges(s32 itemIndex, s32 columnShift, s32 rowShift) {
    if (mDrawState == CHOICE_PANEL_DRAW_HIDDEN) {
        return;
    }
    if (mOptionsVisible == TRUE) {
        s32 optionEdgeY = rowShift + GetOptionEdgeY();
        AddMainOamEntriesWithScale(&gSelectedLeftEdgeEntry, columnShift + GetOptionLeftX(itemIndex), optionEdgeY, 0, 0,
                                   0, NULL, 0, NULL, 0);
        AddMainOamEntriesWithScale(&gSelectedRightEdgeEntry, columnShift + GetOptionRightX(itemIndex), optionEdgeY, 0,
                                   0, 0, NULL, 0, NULL, 0);
    } else {
        s32 lineEdgeY = rowShift + GetLineEdgeY(itemIndex);
        AddMainOamEntriesWithScale(&gSelectedLeftEdgeEntry, columnShift + GetLineLeftX(itemIndex), lineEdgeY, 0, 0, 0,
                                   NULL, 0, NULL, 0);
        AddMainOamEntriesWithScale(&gSelectedRightEdgeEntry, columnShift + GetLineRightX(itemIndex), lineEdgeY, 0, 0, 0,
                                   NULL, 0, NULL, 0);
    }
}

void ChoicePanel::HidePanel() {
    mOptionsVisible = FALSE;
    mDrawState = CHOICE_PANEL_DRAW_HIDDEN;
}

void ChoicePanel::CreateOptionTexts() {
    void *file;
    s32 entryIndices[2];

    file = LoadFileToHeapAndStoreCache(GetMessageFileId(3));
    entryIndices[0] = 0;
    entryIndices[1] = 1;
    CreateLeftOptionText(file, &entryIndices[0], 0x1d380);
    CreateRightOptionText(file, &entryIndices[1], 0x1d180);
    FreeBlockIfNotNull(file);
}

void ChoicePanel::CreateAlternateOptionTexts() {
    void *file;
    s32 entryIndices[2];

    file = LoadFileToHeapAndStoreCache(GetMessageFileId(4));
    entryIndices[0] = 17;
    entryIndices[1] = 18;
    CreateLeftOptionText(file, &entryIndices[0], 0x1d380);
    CreateRightOptionText(file, &entryIndices[1], 0x1d180);
    FreeBlockIfNotNull(file);
}

void ChoicePanel::CreateLeftOptionText(void *fileData, s32 *entryIndexPtr, u32 destinationOffset) {
    TextRenderCanvas *canvas = CreateOptionCanvas(this, fileData, entryIndexPtr, destinationOffset, mLeftOptionEntries);
    s32 extent;

    mOptionLeftX[0] = 0x30;
    mOptionRightX[0] = 0x70;
    if (canvas == NULL) {
        return;
    }
    extent = MeasureCanvasLineWidth(canvas, 0);
    if (extent < 0) {
        return;
    }
    extent = (extent >> 1) + 4;
    mOptionLeftX[0] = 0x50 - extent;
    mOptionRightX[0] = 0x50 + extent;
}

void ChoicePanel::CreateRightOptionText(void *fileData, s32 *entryIndexPtr, u32 destinationOffset) {
    TextRenderCanvas *canvas =
        CreateOptionCanvas(this, fileData, entryIndexPtr, destinationOffset, mRightOptionEntries);
    s32 extent;

    mOptionLeftX[1] = 0x90;
    mOptionRightX[1] = 0xd0;
    if (canvas == NULL) {
        return;
    }
    extent = MeasureCanvasLineWidth(canvas, 0);
    if (extent < 0) {
        return;
    }
    extent = (extent >> 1) + 4;
    mOptionLeftX[1] = 0xb0 - extent;
    mOptionRightX[1] = 0xb0 + extent;
}

TextRenderCanvas *CreateOptionCanvas(void *choicePanel, void *fileData, s32 *entryIndexPtr, u32 destinationOffset,
                                     OamSourceEntry *entries) {
    u32 tile = (destinationOffset << 11) >> 16;
    TextRenderCanvas *canvas;

    WriteMainOamSourceEntries(gOptionTileRecords, 2, entries, tile, 0, 0);
    canvas = CreateCanvasFromEntry(GetTextRenderer(), OBJ_VRAM_U8 + (tile << 5), 8, 2, fileData, entryIndexPtr);
    if (canvas != NULL) {
        SetCanvasTileRecords(canvas, gOptionTileRecords, 2);
        canvas->mAlignment = 1;
    }
    return canvas;
}

void ChoicePanel::SetupLinesLayout() {
    mOptionsVisible = FALSE;
    mDrawState = CHOICE_PANEL_DRAW_HIDDEN;
}

void ChoicePanel::SetupOptionsLayout() {
    mOptionsVisible = TRUE;
    mDrawState = CHOICE_PANEL_DRAW_HIDDEN;
}

s32 GetOptionEdgeY(void) {
    return 0x86;
}

u8 ChoicePanel::GetOptionLeftX(s32 optionIndex) {
    return mOptionLeftX[optionIndex];
}

u8 ChoicePanel::GetOptionRightX(s32 optionIndex) {
    return mOptionRightX[optionIndex];
}

s32 ChoicePanel::GetLineEdgeY(s32 lineIndex) {
    return lineIndex * 19 + mLineOffsetY + 0x37;
}

u8 ChoicePanel::GetLineLeftX(s32 lineIndex) {
    return mLineLeftX[lineIndex];
}

u8 ChoicePanel::GetLineRightX(s32 lineIndex) {
    return mLineRightX[lineIndex];
}

void ChoicePanel::RefreshLineOffsetY(u32 lineCount) {
    if (mOptionsVisible == TRUE) {
        mLineOffsetY = ((0x49 - (lineCount * 19 - 3)) >> 1) + 2;
    } else {
        mLineOffsetY = (0x60 - (lineCount * 19 - 3)) >> 1;
    }
}

u32 ChoicePanel::GetLineCount() {
    return mLineCount;
}

