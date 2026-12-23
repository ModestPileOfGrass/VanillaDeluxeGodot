#pragma once

#include "main/sub_oam_entries.h"

#include "types.h"

struct FrameSequenceRow;

struct FrameSequenceTable;

extern FrameSequenceTable gMultiRingPieceSceneSequenceTable;
extern FrameSequenceTable gFirstPieceSequenceTable;

// code_02120ce0_ov129
extern OamSourceEntry gFirstPieceSequenceFrame1Image[];

extern OamSourceEntry gFirstPieceSequenceFrame2Image[];
extern OamSourceEntry gSecondPieceSequenceFrame2Image[];
extern OamSourceEntry gSecondPieceSequenceFrame1Image[];
extern OamSourceEntry gPieceSequenceSharedFirstImage[];
extern FrameSequenceRow gSecondPieceSequenceRows[];
extern FrameSequenceRow gFirstPieceSequenceRows[];
