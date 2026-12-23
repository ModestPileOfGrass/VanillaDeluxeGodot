#pragma once

#include "types.h"

typedef struct PieceSizes PieceSizes;
typedef struct MbRequestPieceBuf MbRequestPieceBuf;

extern u8 gLastPieceIndex;
extern struct MbRequestPieceBuf *req_buf;
extern PieceSizes gPieceSizes;
