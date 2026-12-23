#pragma once
#include "types.h"

struct ParticipantInfo;

struct ConvertedText {
    /* 00 */ u16 mGlyphIndices[10];
    /* 14 */ u8 mGlyphCount;
    /* 15 */ u8 mPixelWidth;
};

// Code units of the text read by GetTextWidth and AppendLineGlyphs: a command (length in the low byte of the next
// unit), a line end that AppendLineGlyphs steps past, and the text end.
#define TEXT_UNIT_COMMAND 0xfe

#define TEXT_UNIT_LINE_END 0xfd

#define TEXT_UNIT_END 0xff

// Command kinds (high byte of the first command unit): the glyphs of a ParticipantInfo text, or the glyph pair
// gCommandGlyphIndices[value].
#define TEXT_COMMAND_PARTICIPANT_INFO_TEXT 1

#define TEXT_COMMAND_GLYPH_PAIR 2

extern u8 gGlyphWidthTable[];
extern const u8 gCommandGlyphIndices[8];
extern const u32 gGlyphMasks[2];
extern const u16 gObjVramOffsetBySlot[4];
extern const u16 gGlyphCodes[388];
extern u8 gGlyphMaskSelect;
extern u8 gCommandRecordIndex;
extern u8 gLineWidthTiles;
extern u8 gLineCount;
extern u8 gPixelOffset;
extern u16 gFirstTextTileIndex;
extern u16 gBlankTileIndex;
extern u16 gMapEntryBits;
extern u16 gTileCursor;
extern u32 gBufferIndex;
extern u8 *gGlyphWidths;
extern u32 *gBottomLineBuffer;
extern u16 *gScreenMap;
extern u16 *gScreenMapAtOffset;
extern u16 *gTextPos;
extern u8 *gTileData;
extern void *gTextData;
extern void *gFontData;
extern u32 *gTopLineBuffer;

void InitTextRendering(void);
void FreeAndSetTextData(void *textData);
void FreeAndSetFontData(void *fontData);

void SetupTextTargetsAndClearMap(u8 *tileData, u16 blankIndex, u32 entryNibble, u16 *screenMap, u16 offset,
                                 u8 widthTiles, u8 lineCount);

void SetTextTargets(u8 *tileData, u16 blankIndex, u32 entryNibble, u16 *screenMap, u16 offset, u8 widthTiles,
                    u8 lineCount);

void SetTileTarget(u8 *tileData, u16 blankIndex);
void SetScreenMapTarget(u16 *screenMap, u32 offset, u8 widthTiles, u8 lineCount);
void ClearScreenMapRows(u16 *screenMap, u8 widthTiles, s32 lineCount);

u16 GetFallbackGlyphIndex(void);

void ConvertTextToGlyphs(ParticipantInfo *text, ConvertedText *out);
void ResetGlyphBuffers(u8 pixelOffset);

u32 GetTextWidth(u16 *text);
u32 GetCommandWidth(u16 *command);
u32 AppendLineGlyphs(u8 pixelOffset);

void AppendCommandGlyphs(u16 *command);
void AppendGlyph(u32 glyph, u32 maskSelect);
void RenderTextToScreenMap(u32 textIndex, u16 tileOffset, u16 mapOffset, u32 alignment, u8 maskSelect);
void RenderEntryTextToScreenMap(u32 entryIndex, u16 mapOffset, s32 widthTiles, u32 alignment, u8 maskSelect);

extern s16 gRenderedTextIndex;
