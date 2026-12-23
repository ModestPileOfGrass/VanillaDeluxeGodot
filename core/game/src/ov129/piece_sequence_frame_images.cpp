#include "main/sub_oam_entries.h"
#include "ov130/model_render_default_scale.h"
#include "ov129/decor_kind_sequence_tables.h"
#include "ov129/piece_sequence_frame_images.h"

// The data order shows two objects here; the five entries are read as one run from the first.
OamSourceEntry gPieceSequence0Frame0Image[2] = {{0x1f480fc, 0x584d}, {0x41f400e8, 0x540d}};
OamSourceEntry gPieceSequence0Frame0ImageTail[3] = {
    {0x41f900d6, 0x544e}, {0x81f000dd, 0x5409}, {0x81f000ee, 0xffff5889}};
OamSourceEntry gPieceSequence0Frame1Image[5] = {
    {0x1f480fc, 0x584d}, {0x41f600ec, 0x540d}, {0x41fb00da, 0x544e}, {0x81f200e1, 0x5409}, {0x81f000ee, 0xffff5889}};
OamSourceEntry gPieceSequence0Frame2Image[6] = {{0x400300e6, 0x584e}, {0x41fe00f7, 0x580d}, {0x81fa40ed, 0x5809},
                                                {0x81ea00ee, 0x588d}, {0x800280ee, 0x5892}, {0x401280ee, 0xffff5894}};
OamSourceEntry gPieceSequence1Frame2Image[6] = {{0x51ed00e6, 0x584e}, {0x51f200f7, 0x580d}, {0x91e640ed, 0x5809},
                                                {0x91f600ee, 0x588d}, {0x91ee80ee, 0x5892}, {0x51e680ee, 0xffff5894}};
FrameSequenceRow gFirstSequenceTableRows[6] = {
    gPieceSequence0Frame0Image,     3, 0, gPieceSequence0Frame1Image,     5,    0,
    gPieceSequence0Frame2Image,     4, 0, gFirstSequenceTableFrame3Image, 4,    0,
    gFirstSequenceTableFrame4Image, 4, 0, gFirstSequenceTableFrame5Image, 0x3c, 0};
FrameSequenceRow gSecondSequenceTableRows[6] = {
    gSecondSequenceTableFrame0Image, 3, 0, gSecondSequenceTableFrame1Image, 5,    0,
    gPieceSequence1Frame2Image,      4, 0, gSecondSequenceTableFrame3Image, 4,    0,
    gSecondSequenceTableFrame4Image, 4, 0, gSecondSequenceTableFrame5Image, 0x3c, 0};
