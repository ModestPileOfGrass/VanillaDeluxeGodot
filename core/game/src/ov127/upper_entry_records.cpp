#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"

OamSourceEntry *gUpperEntryRecordsPointer = gUpperEntryRecords;
OamSourceEntry gUpperEntryRecords[8] = {{0xc1dc00cc, 0x8},   {0x401c80cc, 0x10},    {0x401c80ec, 0x90},
                                        {0xc1dc400c, 0x108}, {0x401c800c, 0x110},   {0x41dc402c, 0x188},
                                        {0x41fc402c, 0x18c}, {0x1c002c, 0xffff0190}};
