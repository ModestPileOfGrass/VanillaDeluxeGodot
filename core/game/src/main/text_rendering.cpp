#include "main/text_rendering.h"
#include "main/file_loading.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "cpu_copy_clear_16.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "main/connection_callback_queue.h"
#include "registers.h"
#include "main/wireless_connection_stages.h"
#include "main/common.h"
#include "linked_list_ops.h"

s16 gRenderedTextIndex = -1;
u8 gGlyphWidthTable[388] = {
    0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9,
    0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9,
    0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9,
    0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9,
    0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9,
    0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9,
    0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x6,
    0x6, 0x6, 0x6, 0x6, 0x6, 0x6, 0x6, 0x4, 0x6, 0x6, 0x5, 0x6, 0x6, 0x6, 0x6, 0x7, 0x6, 0x6, 0x6, 0x6, 0x6, 0x6, 0x6,
    0x6, 0x6, 0x5, 0x5, 0x5, 0x5, 0x5, 0x6, 0x6, 0x5, 0x2, 0x5, 0x5, 0x4, 0x6, 0x5, 0x5, 0x5, 0x5, 0x5, 0x5, 0x5, 0x5,
    0x6, 0x6, 0x6, 0x6, 0x5, 0x7, 0x4, 0x7, 0x7, 0x7, 0x7, 0x7, 0x7, 0x7, 0x7, 0x5, 0x5, 0x7, 0x4, 0x3, 0x6, 0x5, 0x3,
    0x9, 0x5, 0x9, 0x3, 0x7, 0x7, 0x4, 0x4, 0x4, 0x4, 0x4, 0x6, 0x6, 0x6, 0x6, 0x6, 0x6, 0x6, 0x6, 0x3, 0x3, 0x8, 0x6,
    0x9, 0x9, 0x9, 0x7, 0x8, 0x8, 0x5, 0x5, 0x9, 0x6, 0x6, 0x7, 0x3, 0x5, 0x5, 0x8, 0x7, 0x9, 0x7, 0x9, 0x8, 0x3, 0x6,
    0x6, 0x9, 0x9, 0x5, 0x7, 0x6, 0x6, 0x6, 0x6, 0x6, 0x6, 0x6, 0x6, 0x6, 0x4, 0x4, 0x6, 0x4, 0x6, 0x6, 0x6, 0x6, 0x6,
    0x6, 0x6, 0x6, 0x6, 0x5, 0x5, 0x5, 0x5, 0x5, 0x5, 0x5, 0x5, 0x5, 0x5, 0x4, 0x4, 0x4, 0x4, 0x6, 0x5, 0x5, 0x5, 0x5,
    0x5, 0x5, 0x5, 0x5, 0x2, 0x9, 0x9, 0x8, 0x8, 0x9, 0x8, 0x9, 0x9, 0x6, 0x6, 0x9, 0x9, 0x9, 0x9, 0x7, 0x8, 0x9, 0x9,
    0x9, 0x8, 0x8, 0x9, 0x9, 0x8, 0x8, 0x8, 0x8, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x9, 0x8,
    0x9, 0x9, 0x8, 0x9, 0x8, 0x9, 0x8, 0x8, 0x9, 0x9, 0x8, 0x8, 0x4, 0x8, 0x8, 0x9, 0x9, 0x9, 0x9, 0x9};
const u8 gCommandGlyphIndices[8] = {0xf2, 0xf4, 0xf6, 0xf8, 0xfa, 0xfc, 0xfe, 0x0};
const u32 gGlyphMasks[2] = {0xffffffff, 0xdddddddd};
const u16 gObjVramOffsetBySlot[4] = {0x0, 0x14, 0x25, 0x36};
const u16 gGlyphCodes[388] = {
    0x3042, 0x3044, 0x3046, 0x3048, 0x304a, 0x304b, 0x304c, 0x304d, 0x304e, 0x304f, 0x3050, 0x3051, 0x3052, 0x3053,
    0x3054, 0x3055, 0x3056, 0x3057, 0x3058, 0x3059, 0x305a, 0x305b, 0x305c, 0x305d, 0x305e, 0x305f, 0x3060, 0x3061,
    0x3062, 0x3064, 0x3065, 0x3066, 0x3067, 0x3068, 0x3069, 0x306a, 0x306b, 0x306c, 0x306d, 0x306e, 0x306f, 0x3070,
    0x3071, 0x3072, 0x3073, 0x3074, 0x3075, 0x3076, 0x3077, 0x3078, 0x3079, 0x307a, 0x307b, 0x307c, 0x307d, 0x307e,
    0x307f, 0x3080, 0x3081, 0x3082, 0x3084, 0x3086, 0x3088, 0x3089, 0x308a, 0x308b, 0x308c, 0x308d, 0x308f, 0x3092,
    0x3093, 0x3041, 0x3043, 0x3045, 0x3047, 0x3049, 0x3063, 0x3083, 0x3085, 0x3087, 0x30a2, 0x30a4, 0x30a6, 0x30a8,
    0x30aa, 0x30ab, 0x30ac, 0x30ad, 0x30ae, 0x30af, 0x30b0, 0x30b1, 0x30b2, 0x30b3, 0x30b4, 0x30b5, 0x30b6, 0x30b7,
    0x30b8, 0x30b9, 0x30ba, 0x30bb, 0x30bc, 0x30bd, 0x30be, 0x30bf, 0x30c0, 0x30c1, 0x30c2, 0x30c4, 0x30c5, 0x30c6,
    0x30c7, 0x30c8, 0x30c9, 0x30ca, 0x30cb, 0x30cc, 0x30cd, 0x30ce, 0x30cf, 0x30d0, 0x30d1, 0x30d2, 0x30d3, 0x30d4,
    0x30d5, 0x30d6, 0x30d7, 0x30d8, 0x30d9, 0x30da, 0x30db, 0x30dc, 0x30dd, 0x30de, 0x30df, 0x30e0, 0x30e1, 0x30e2,
    0x30e4, 0x30e6, 0x30e8, 0x30e9, 0x30ea, 0x30eb, 0x30ec, 0x30ed, 0x30ef, 0x30f2, 0x30f3, 0x30a1, 0x30a3, 0x30a5,
    0x30a7, 0x30a9, 0x30c3, 0x30e3, 0x30e5, 0x30e7, 0x41,   0x42,   0x43,   0x44,   0x45,   0x46,   0x47,   0x48,
    0x49,   0x4a,   0x4b,   0x4c,   0x4d,   0x4e,   0x4f,   0x50,   0x51,   0x52,   0x53,   0x54,   0x55,   0x56,
    0x57,   0x58,   0x59,   0x5a,   0x61,   0x62,   0x63,   0x64,   0x65,   0x66,   0x67,   0x68,   0x69,   0x6a,
    0x6b,   0x6c,   0x6d,   0x6e,   0x6f,   0x70,   0x71,   0x72,   0x73,   0x74,   0x75,   0x76,   0x77,   0x78,
    0x79,   0x7a,   0x30,   0x31,   0x32,   0x33,   0x34,   0x35,   0x36,   0x37,   0x38,   0x39,   0x300c, 0x300d,
    0x3f,   0x21,   0x2e,   0x20,   0x3001, 0x27,   0x2026, 0x3002, 0xff5e, 0x2c,   0x26,   0x30fc, 0x2022, 0x5b,
    0x5d,   0x28,   0x29,   0x2b,   0x2d,   0xd7,   0xf7,   0x3d,   0x201c, 0x201d, 0x2f,   0x3a,   0x3b,   0x2a,
    0xb1,   0x3000, 0x3000, 0x3000, 0x25,   0x23,   0x24,   0x3c,   0x3e,   0x40,   0x5c,   0x5e,   0x5f,   0x60,
    0x7b,   0x7d,   0x7e,   0x20ac, 0x2026, 0x152,  0x2122, 0x153,  0xa1,   0xa2,   0xa3,   0xa9,   0xae,   0xb0,
    0xbf,   0xc0,   0xc1,   0xc2,   0xc4,   0xc7,   0xc8,   0xc9,   0xca,   0xcb,   0xcc,   0xcd,   0xce,   0xcf,
    0xd1,   0xd2,   0xd3,   0xd4,   0xd6,   0xd9,   0xda,   0xdb,   0xdc,   0xdf,   0xe0,   0xe1,   0xe2,   0xe4,
    0xe7,   0xe8,   0xe9,   0xea,   0xeb,   0xec,   0xed,   0xee,   0xef,   0xf1,   0xf2,   0xf3,   0xf4,   0xf6,
    0xf9,   0xfa,   0xfb,   0xfc,   0xff5c, 0x221e, 0x2234, 0x2606, 0x2605, 0x203b, 0x3012, 0x2192, 0x2190, 0x2191,
    0x2193, 0xe019, 0xe01a, 0xe01b, 0xe01c, 0x266d, 0x266a, 0x25cb, 0x25cf, 0x25ce, 0x25c7, 0x25c6, 0x25a1, 0x25a0,
    0x25b3, 0x25b2, 0x25bd, 0x25bc, 0xe006, 0xe000, 0xe001, 0xe002, 0xe003, 0xe004, 0xe005, 0xe008, 0xe009, 0xe00a,
    0xe00b, 0xe00c, 0xe00d, 0xe00e, 0xe00f, 0xe012, 0xe013, 0xe007, 0xe015, 0xe016, 0xe017, 0xe018, 0xe010, 0xe011,
    0xe028, 0x2033, 0x60,   0xff3c, 0xff0f, 0x30f4, 0x30f5, 0x30f6, 0x30ee, 0x308e};

#pragma thumb on

void InitTextRendering(void) {
    s32 lineBufferBlockCount;
    void *lineBuffers;
    if (gRegionCode == REGION_CODE_J) {
        lineBufferBlockCount = 0x1d;
    } else {
        lineBufferBlockCount = 0x3c;
    }
    lineBuffers = AllocFromCurrentHeap(lineBufferBlockCount << 6);
    gTopLineBuffer = (u32 *) lineBuffers;
    gBottomLineBuffer = gTopLineBuffer + lineBufferBlockCount * 8;
    gGlyphWidths = gGlyphWidthTable;
    FreeAndSetFontData(LoadFileToHeapAndStoreCache(FILE_MESSAGE_COMMON_USA_D_2D_MARIO_3DFONT_NCG_BIN));
    FreeAndSetTextData(LoadFileToHeapAndStoreCache(FILE_MESSAGE_COMMON_USA_MSG_DATA_BIN));
}

void FreeAndSetTextData(void *textData) {
    if (gTextData != NULL) {
        FreeBlockIfNotNull(gTextData);
    }
    gTextData = textData;
}

void FreeAndSetFontData(void *fontData) {
    if (gFontData != NULL) {
        FreeBlockIfNotNull(gFontData);
    }
    gFontData = fontData;
}

void SetupTextTargetsAndClearMap(u8 *tileData, u16 blankIndex, u32 entryNibble, u16 *screenMap, u16 offset,
                                 u8 widthTiles, u8 lineCount) {
    SetTextTargets(tileData, blankIndex, entryNibble, screenMap, offset, widthTiles, lineCount);
    MIi_CpuClear16(gBlankTileIndex, screenMap, 0x800);
    gRenderedTextIndex = -1;
    gGlyphMaskSelect = 0;
    gCommandRecordIndex = 0;
}

void SetTextTargets(u8 *tileData, u16 blankIndex, u32 entryNibble, u16 *screenMap, u16 offset, u8 widthTiles,
                    u8 lineCount) {
    SetTileTarget(tileData, blankIndex);
    gMapEntryBits = entryNibble << 12;
    SetScreenMapTarget(screenMap, offset, widthTiles, lineCount);
}

void SetTileTarget(u8 *tileData, u16 blankIndex) {
    gTileData = tileData;
    gBlankTileIndex = blankIndex;
    gFirstTextTileIndex = blankIndex + 1;
    MIi_CpuClear32(0, tileData + blankIndex * 32, 0x20);
    gTileCursor = 0;
}

void SetScreenMapTarget(u16 *screenMap, u32 offset, u8 widthTiles, u8 lineCount) {
    gScreenMap = screenMap;
    gScreenMapAtOffset = screenMap + offset;
    gLineWidthTiles = widthTiles;
    gLineCount = lineCount;
}

void ClearScreenMapRows(u16 *screenMap, u8 widthTiles, s32 lineCount) {
    s32 i;
    for (i = 0; i < lineCount; i++) {
        u8 byteCount = widthTiles * 2;
        MIi_CpuClear16(gBlankTileIndex, screenMap, byteCount);
        screenMap += 0x20;
    }
}

u16 GetFallbackGlyphIndex(void) {
    return 0xeb;
}

void ConvertTextToGlyphs(ParticipantInfo *text, ConvertedText *out) {
    s32 count;
    u8 width;
    s32 i;
    if (text == NULL) {
        out->mGlyphCount = 0;
        out->mPixelWidth = 0;
        return;
    }
    count = text->mNickNameLength;
    width = 0;
    for (i = 0; i < count; i++) {
        s32 j = 0;
        u16 code = text->mNickName.mGlyphCodes[i];
        const u16 *codeCursor;
        if (code == 0xff01 || code == 0xff1f) {
            code = (code & 0xff) + 0x20;
        }
        codeCursor = gGlyphCodes;
        while (j < 0x184 && code != *codeCursor) {
            codeCursor++;
            j++;
        }
        if (j >= 0x184) {
            out->mGlyphIndices[i] = GetFallbackGlyphIndex();
        } else {
            out->mGlyphIndices[i] = j;
        }
        width += gGlyphWidths[out->mGlyphIndices[i]];
    }
    out->mGlyphCount = count;
    out->mPixelWidth = width;
}

void ResetGlyphBuffers(u8 pixelOffset) {
    s32 wordCount;
    gPixelOffset = pixelOffset;
    gBufferIndex = 0;
    if (gRegionCode == REGION_CODE_J) {
        wordCount = 0x1d;
    } else {
        wordCount = 0x3c;
    }
    wordCount <<= 5;
    MIi_CpuClear32(0, gTopLineBuffer, wordCount);
    MIi_CpuClear32(0, gBottomLineBuffer, wordCount);
}

u32 GetTextWidth(u16 *text) {
    u32 width = 0;
    while (1) {
        u16 code = *text;
        switch (code) {
            case TEXT_UNIT_COMMAND:
                width += GetCommandWidth(text + 1);
                text += text[1] & 0xff;
                break;
            case TEXT_UNIT_LINE_END:
            case TEXT_UNIT_END:
                return width;
            default:
                width += gGlyphWidths[code];
                text++;
                break;
        }
    }
}

u32 GetCommandWidth(u16 *command) {
    u16 commandValue = command[1];
    switch (command[0] >> 8) {
        case TEXT_COMMAND_PARTICIPANT_INFO_TEXT:
            if (commandValue == 1) {
                ConvertedText convertedText;
                ParticipantInfo *participantInfo;
                if (gParticipantInfos[gCommandRecordIndex].mIsFilled == 0) {
                    participantInfo = NULL;
                } else {
                    participantInfo = &gParticipantInfos[gCommandRecordIndex];
                }
                ConvertTextToGlyphs(participantInfo, &convertedText);
                return convertedText.mPixelWidth;
            }
            return 0;

        case TEXT_COMMAND_GLYPH_PAIR: {
            u8 firstGlyphIndex = gCommandGlyphIndices[commandValue];
            u8 *glyphWidths = gGlyphWidths;
            return glyphWidths[firstGlyphIndex] + (glyphWidths + firstGlyphIndex)[1];
        }
    }

    return 0;
}

u32 AppendLineGlyphs(u8 pixelOffset) {
    ResetGlyphBuffers(pixelOffset);
    while (1) {
        u16 *position = gTextPos;
        u16 code = *position;
        switch (code) {
            case TEXT_UNIT_END:
                return 1;
            case TEXT_UNIT_COMMAND:
                AppendCommandGlyphs(position + 1);
                gTextPos += gTextPos[1] & 0xff;
                break;
            case TEXT_UNIT_LINE_END:
                gTextPos = position + 1;
                return 0;
            default:
                AppendGlyph(code, gGlyphMaskSelect);
                gTextPos++;
                break;
        }
    }
}

void AppendCommandGlyphs(u16 *command) {
    u16 commandValue = command[1];
    switch (command[0] >> 8) {
        case TEXT_COMMAND_PARTICIPANT_INFO_TEXT:
            if (commandValue == 1) {
                ConvertedText convertedText;
                s32 i;
                ParticipantInfo *participantInfo;
                if (gParticipantInfos[gCommandRecordIndex].mIsFilled == 0) {
                    participantInfo = NULL;
                } else {
                    participantInfo = &gParticipantInfos[gCommandRecordIndex];
                }
                ConvertTextToGlyphs(participantInfo, &convertedText);
                for (i = 0; i < convertedText.mGlyphCount; i++) {
                    AppendGlyph(convertedText.mGlyphIndices[i], gGlyphMaskSelect);
                }
            }
            break;

        case TEXT_COMMAND_GLYPH_PAIR: {
            u8 firstGlyphIndex = gCommandGlyphIndices[commandValue];
            AppendGlyph(firstGlyphIndex, gGlyphMaskSelect);
            AppendGlyph((u8) (firstGlyphIndex + 1), gGlyphMaskSelect);
            break;
        }
    }
}

void AppendGlyph(u32 glyph, u32 maskSelect) {
    u32 mask = gGlyphMasks[maskSelect & 1];
    u32 *topSource = PTR_AT(u32, gFontData, ((glyph & 0x1f) + (glyph & 0x1e0) * 2) << 5);
    u32 *bottomSource = topSource + 0x100;
    s32 i = 0;
    u32 shiftLeft;
    u32 shiftRight;
    u32 pixelOffset;
    pixelOffset = gPixelOffset;
    shiftLeft = pixelOffset * 4;
    shiftRight = (8 - pixelOffset) * 4;
    for (; i < 8; i++) {
        u32 topBits = *topSource & mask;
        u32 bottomBits = *bottomSource & mask;
        if (pixelOffset == 0) {
            gTopLineBuffer[gBufferIndex] = topBits;
            gBottomLineBuffer[gBufferIndex] = bottomBits;
        } else {
            gTopLineBuffer[gBufferIndex] |= topBits << shiftLeft;
            topBits >>= shiftRight;
            gTopLineBuffer[gBufferIndex + 8] = topBits;
            gBottomLineBuffer[gBufferIndex] |= bottomBits << shiftLeft;
            bottomBits >>= shiftRight;
            gBottomLineBuffer[gBufferIndex + 8] = bottomBits;
        }
        topSource++;
        bottomSource++;
        gBufferIndex++;
    }
    gBufferIndex -= 8;
    {
        s32 endOffset = pixelOffset + gGlyphWidths[glyph];
        if (endOffset >= 8) {
            gBufferIndex += endOffset & ~7;
        }
        gPixelOffset = endOffset & 7;
    }
}

void RenderTextToScreenMap(u32 textIndex, u16 tileOffset, u16 mapOffset, u32 alignment, u8 maskSelect) {
    u8 *dataCursor = (u8 *) gTextData + 0x20;
    s32 isTextEnd;
    u16 lineWidthTiles;
    gTextPos =
        (u16 *) (*((u32 *) (dataCursor + textIndex * 8 + 16)) + (u32) (dataCursor + *((u32 *) (dataCursor + 4)) + 8));
    gRenderedTextIndex = textIndex;
    gGlyphMaskSelect = maskSelect;
    ClearScreenMapRows(gScreenMapAtOffset, gLineWidthTiles, gLineCount);
    do {
        u32 mapEntryValue;
        s32 textWidth;
        u16 *mapCursor;
        s32 j;
        s32 startPixelOffset;
        MIi_CpuClear32(0, gTileData + (gFirstTextTileIndex + tileOffset << 5), gLineWidthTiles << 6);
        mapCursor = gScreenMapAtOffset;
        mapCursor += mapOffset;
        mapEntryValue = gMapEntryBits | gFirstTextTileIndex + tileOffset;
        j = 0;
        lineWidthTiles = gLineWidthTiles;
        for (; j < lineWidthTiles; j++) {
            mapCursor[0] = mapEntryValue;
            mapCursor[0x20] = mapEntryValue + lineWidthTiles;
            mapCursor++;
            mapEntryValue++;
        }

        textWidth = GetTextWidth(gTextPos);
        if (alignment == 1) {
            startPixelOffset = gLineWidthTiles * 8 - textWidth >> 1;
        } else {
            startPixelOffset = 0;
        }
        isTextEnd = AppendLineGlyphs(startPixelOffset & 7);
        dataCursor = gTileData + ((startPixelOffset >> 3) + (gFirstTextTileIndex + tileOffset) << 5);
        j = textWidth + (startPixelOffset & 7) + 7 >> 3 << 5;
        MIi_CpuCopy32(gTopLineBuffer, dataCursor, j);
        dataCursor += gLineWidthTiles * 32;
        MIi_CpuCopy32(gBottomLineBuffer, dataCursor, j);
        tileOffset = tileOffset + gLineWidthTiles * 2;
        mapOffset = mapOffset + 0x40;
    } while (isTextEnd == 0);
    gTileCursor = tileOffset;
}

void ParticipantInfo::RenderTextToTiles(u8 *tiles, s32 widthTiles, u32 alignment, u32 maskSelect) {
    ConvertedText convertedText;
    s32 startPixelOffset;
    s32 i;
    u8 *copyDestination;
    u32 copySize;
    MIi_CpuClear32(0, tiles, widthTiles << 6);
    ConvertTextToGlyphs(this, &convertedText);
    if (convertedText.mGlyphCount != 0) {
        if (alignment == 1) {
            startPixelOffset = (widthTiles * 8 - convertedText.mPixelWidth) >> 1;
        } else {
            startPixelOffset = 0;
        }
        ResetGlyphBuffers(startPixelOffset & 7);
        for (i = 0; i < convertedText.mGlyphCount; i++) {
            AppendGlyph(convertedText.mGlyphIndices[i], maskSelect);
        }
        copyDestination = tiles + ((startPixelOffset >> 3) << 5);
        copySize = ((convertedText.mPixelWidth + (startPixelOffset & 7) + 7) >> 3) << 5;
        MIi_CpuCopy32(gTopLineBuffer, copyDestination, copySize);
        copyDestination += widthTiles * 32;
        MIi_CpuCopy32(gBottomLineBuffer, copyDestination, copySize);
    }
}

void RenderEntryTextToScreenMap(u32 entryIndex, u16 mapOffset, s32 widthTiles, u32 alignment, u8 maskSelect) {
    u16 *mapCursor;
    u32 mapEntryValue;
    s32 i;
    ParticipantInfo *participantInfo;
    if (gParticipantInfos[entryIndex].mIsFilled == 0) {
        participantInfo = NULL;
    } else {
        participantInfo = &gParticipantInfos[entryIndex];
    }
    participantInfo->RenderTextToTiles(gTileData + (gFirstTextTileIndex + gTileCursor << 5), widthTiles, alignment,
                                       maskSelect);
    mapCursor = gScreenMap + mapOffset;
    mapEntryValue = gMapEntryBits | gFirstTextTileIndex + gTileCursor;
    for (i = 0; i < widthTiles; i++) {
        mapCursor[0] = mapEntryValue;
        mapCursor[0x20] = mapEntryValue + widthTiles;
        mapCursor++;
        mapEntryValue++;
    }
    gTileCursor += widthTiles * 2;
}

void ParticipantInfo::RenderTextToObjVram(s32 destination, s32 slot, s32 alignment, volatile u8 maskSelect) {
    ConvertedText convertedText;
    ConvertTextToGlyphs(this, &convertedText);
    if (convertedText.mGlyphCount != 0) {
        s32 startPixelOffset;
        s32 i;
        s32 j;
        u8 *copyDestination;
        if (alignment == 1) {
            startPixelOffset = (0x60 - convertedText.mPixelWidth) >> 1;
        } else {
            startPixelOffset = 3;
        }
        ResetGlyphBuffers(startPixelOffset & 7);
        i = startPixelOffset >> 3;
        gBufferIndex += (u32) i << 3;
        for (i = 0; i < convertedText.mGlyphCount; i++) {
            AppendGlyph(convertedText.mGlyphIndices[i], maskSelect);
        }
        if (destination != 1) {
            copyDestination = OBJ_VRAM_U8 + (gObjVramOffsetBySlot[slot] << 7);
            for (j = 0; j < 3; j++) {
                MIi_CpuCopy32(gTopLineBuffer + j * 32, copyDestination, 0x80);
                MIi_CpuCopy32(gBottomLineBuffer + j * 32, copyDestination + 0x80, 0x80);
                copyDestination += 0x100;
            }
        }
        if (destination != 0) {
            copyDestination = SUB_OBJ_VRAM_U8 + (gObjVramOffsetBySlot[slot] << 7);
            for (j = 0; j < 3; j++) {
                MIi_CpuCopy32(gTopLineBuffer + j * 32, copyDestination, 0x80);
                MIi_CpuCopy32(gBottomLineBuffer + j * 32, copyDestination + 0x80, 0x80);
                copyDestination += 0x100;
            }
        }
    }
}
#pragma thumb off

void *gTextData;
u8 gLineCount;
u8 gGlyphMaskSelect;
u16 gTileCursor;
u16 *gScreenMap;
u16 gFirstTextTileIndex;
u8 *gGlyphWidths;
u8 gLineWidthTiles;
u16 *gTextPos;
u8 *gTileData;
void *gFontData;
u32 *gTopLineBuffer;
u32 gBufferIndex;
u32 *gBottomLineBuffer;
u16 gMapEntryBits;
u8 gCommandRecordIndex;
u16 *gScreenMapAtOffset;
u8 gPixelOffset;
u16 gBlankTileIndex;
