#include "main/sub_oam_entries.h"

OamSourceEntry gLinkRoundBannerEntries[4] = {
    {0xc19040f0, 0}, {0xc1cf40f0, 8}, {0xc00e40f0, 0x10}, {0x804d00f0, 0xffff0018}};
OamSourceEntry *gLinkRoundBannerEntryList[1] = {gLinkRoundBannerEntries};
