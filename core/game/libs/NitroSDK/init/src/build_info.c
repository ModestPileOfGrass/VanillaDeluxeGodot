#include "types.h"

typedef struct BuildInfoLayout {
    /* 00 */ u32 mBlockList;
    /* 04 */ u32 mBlockListEnd;
    /* 08 */ u32 mBlockSource;
    /* 0c */ u32 mClearStart;
    /* 10 */ u32 mClearEnd;
    /* 14 */ u32 mWord_14;
    /* 18 */ u32 mWord_18;
    /* 1c */ u32 mWord_1c;
    /* 20 */ u32 mWord_20;
    /* 24 */ char mBackup[1172];
} BuildInfoLayout;

#pragma define_section INIT_TEXT ".text" ".bss" abs32 RWX
#pragma section INIT_TEXT begin

BuildInfoLayout BuildInfo = {
    0x0208e060, 0x0208e090, 0x02043380, 0x02043380, 0x02043380, 0, 0x03007532, 0xdec00621, 0x2106c0de,
    "[SDK+NINTENDO:BACKUP]",
};

#pragma section INIT_TEXT end
