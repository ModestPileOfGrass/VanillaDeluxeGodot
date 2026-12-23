#include "main/sub_oam_entries.h"
#include "ov128/lane_bridge_scene_wrong_figure_images.h"

OamSourceEntry gWrongFigureImage2Entries[3] = {{0x81eb00e0, 0x3009}, {0x400b80e0, 0x300d}, {0x81f04000, 0xffff205a}};
OamSourceEntry gWrongFigureImage3Entries[3] = {{0x81ec00e0, 0x300e}, {0x400c80e0, 0x3012}, {0x81f04000, 0xffff205a}};
OamSourceEntry gWrongFigureImage1Entries[3] = {{0x81eb00e0, 0x3004}, {0x400b80e0, 0x3008}, {0x81f04000, 0xffff205a}};
OamSourceEntry *gWrongFigureOamEntriesByImage[4] = {gWrongFigureImage0Entries, gWrongFigureImage1Entries,
                                                    gWrongFigureImage2Entries, gWrongFigureImage3Entries};
OamSourceEntry gWrongFigureImage0Entries[2] = {{0x81ef00e0, 0x3000}, {0x81f04000, 0xffff205a}};
