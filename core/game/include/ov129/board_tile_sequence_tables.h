#pragma once

#include "main/sub_oam_entries.h"

#include "types.h"

struct FrameSequenceRow;

struct FrameSequenceTable;

extern FrameSequenceTable gFirstTileSequenceTable;
extern FrameSequenceTable gSecondTileSequenceTable;
extern FrameSequenceTable gThirdTileSequenceTable;

// code_0211f8fc_ov129
extern FrameSequenceRow gFirstTileSequenceRows[];

extern FrameSequenceRow gSecondTileSequenceRows[];
extern OamSourceEntry gFirstTileImage1And3Entries[];
extern OamSourceEntry gFirstTileImage2Entries[];
extern OamSourceEntry gFirstTileImage0Entries[];
extern OamSourceEntry gSecondTileImage0And4Entries[];
extern OamSourceEntry gSecondTileImage1And3Entries[];
extern OamSourceEntry gSecondTileImage2Entries[];
