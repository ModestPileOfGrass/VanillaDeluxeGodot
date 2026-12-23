#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/correct_figure_frame_entries.h"

OamSourceEntry gCorrectFigureFrame0Entries[1] = {{0x81f000f0, 0xffff1080}};
OamSourceEntry gCorrectFigureFrame1Entries[1] = {{0x81f000f0, 0xffff1084}};
OamSourceEntry gCorrectFigureFrame2Entries[1] = {{0x81f000f0, 0xffff1088}};
OamSourceEntry gCorrectFigureFrame3Entries[1] = {{0x81f000f0, 0xffff108c}};
OamSourceEntry gCorrectFigureFrame4Entries[1] = {{0x81f880f0, 0xffff1091}};
OamSourceEntry gCorrectFigureFrame5Entries[1] = {{0x81f000f0, 0xffff1094}};
OamSourceEntry gCorrectFigureFrame6Entries[1] = {{0x81f000f0, 0xffff1098}};
OamSourceEntry gCorrectFigureFrame7Entries[1] = {{0x81f000f0, 0xffff109c}};
OamSourceEntry gCorrectFigureFrame8Entries[1] = {{0x91f000f0, 0xffff1098}};
OamSourceEntry gCorrectFigureFrame9Entries[1] = {{0x91f000f0, 0xffff1094}};
OamSourceEntry gCorrectFigureFrame10Entries[1] = {{0x91f880f0, 0xffff1091}};
OamSourceEntry gCorrectFigureFrame11Entries[1] = {{0x91f000f0, 0xffff108c}};
OamSourceEntry gCorrectFigureFrame12Entries[1] = {{0x91f000f0, 0xffff1088}};
OamSourceEntry gCorrectFigureFrame13Entries[1] = {{0x91f000f0, 0xffff1084}};
OamSourceEntry *gCorrectFigureFrameEntries[14] = {
    gCorrectFigureFrame0Entries,  gCorrectFigureFrame1Entries,  gCorrectFigureFrame2Entries,
    gCorrectFigureFrame3Entries,  gCorrectFigureFrame4Entries,  gCorrectFigureFrame5Entries,
    gCorrectFigureFrame6Entries,  gCorrectFigureFrame7Entries,  gCorrectFigureFrame8Entries,
    gCorrectFigureFrame9Entries,  gCorrectFigureFrame10Entries, gCorrectFigureFrame11Entries,
    gCorrectFigureFrame12Entries, gCorrectFigureFrame13Entries};
