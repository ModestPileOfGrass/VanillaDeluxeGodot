#include "autoload_2/multiboot_load_segments.h"

u32 MBi_defaultLoadSegList[3] = {2, 0, 1};

Unk02076718L gSegmentReadRangeTable[3] = {
    {0x4000, 0x1000},
    {0x7000, 0x1000},
    {0, 0},
};
