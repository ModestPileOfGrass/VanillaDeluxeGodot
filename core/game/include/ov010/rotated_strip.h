#pragma once

#include "types.h"

class TextureHolder;

struct TextureParams;

void SetTexImageParamAndPlttBase(TextureParams *textureParams);
void WriteTextureParams(TextureHolder *holder, TextureParams *record, u32 flags, u32 textureIndex, u32 plttIndex);

struct ProcessKindRecord;

extern ProcessKindRecord gHiddenBlockRecord;

void LoadIDokanNsbtx(void);

struct TextureParams {
    void SetTextureParams(u32 texImageParam, u32 paletteBase);
    /* 00 */ u32 mTexImageParam;
    /* 04 */ u32 mTexPlttBase;
};
