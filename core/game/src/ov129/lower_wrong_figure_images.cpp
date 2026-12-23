#include "main/sub_oam_entries.h"
#include "ov129/lower_wrong_figure_images.h"
#include "ov129/common.h"

OamSourceEntry gLowerWrongFigureImage0Entries[2] = {{0x81ef00e0, 0x3000}, {0x81f04000, 0xffff205a}};
OamSourceEntry *gLowerWrongFigureImages[4] = {gLowerWrongFigureImage0Entries, gLowerWrongFigureImage1Entries,
                                              gLowerWrongFigureImage2Entries, gLowerWrongFigureImage3Entries};
OamSourceEntry gLowerWrongFigureImage1Entries[3] = {
    {0x81eb00e0, 0x3004}, {0x400b80e0, 0x3008}, {0x81f04000, 0xffff205a}};
OamSourceEntry gLowerWrongFigureImage2Entries[3] = {
    {0x81eb00e0, 0x3009}, {0x400b80e0, 0x300d}, {0x81f04000, 0xffff205a}};
OamSourceEntry gLowerWrongFigureImage3Entries[3] = {
    {0x81ec00e0, 0x300e}, {0x400c80e0, 0x3012}, {0x81f04000, 0xffff205a}};
