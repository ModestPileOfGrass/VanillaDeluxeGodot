// 42 packed pictures of the original's own screens that are part of its program, not of its files: the start-up screen, the
// touch buttons and the frames of the minigames. The decompiled source had their bytes. Here they come from the player's
// ROM, like everything else, so neither the source nor the built game holds them.
#include "platform.h"
#include "types.h"

extern "C" void MIi_UncompressBackward(u8 *end);
extern "C" {
void *malloc(__SIZE_TYPE__ size);
void free(void *p);
void *memcpy(void *dst, const void *src, __SIZE_TYPE__ size);
void *memset(void *dst, int value, __SIZE_TYPE__ size);
}

u16 gBg1CharDataCompressed[560];
u8 gMainBg0CharData[1518];
u8 gMainBg0ScrData[494];
u8 gSubBg2CharData[3368];
u8 gSubBg2ScrData[696];
u8 gKind22Chars[376];
u8 gKind27Chars[380];
u8 gKind21Chars[408];
u8 gKind14Chars[448];
u8 gKind40Chars[472];
u8 gKind39Chars[484];
u8 gKind41Chars[536];
u8 gKind43Chars[560];
u8 gKind25Chars[616];
u8 gParticipantKindChars[624];
u8 gKind45Chars[632];
u8 gKind42Chars[636];
u8 gKind7Chars[644];
u8 gKind44Chars[648];
u8 gKind20Chars[740];
u8 gKindsAfterParticipantChars[836];
u8 gKind26Chars[996];
u8 gKind4Chars[1048];
u8 gKind23Chars[1048];
u8 gKind12Chars[1072];
u8 gKind13Chars[1092];
u8 gKind24Chars[1148];
u8 gKind3Chars[1152];
u8 gKind11Chars[1172];
u8 gKind10Chars[1272];
u8 gKind6Chars[1280];
u8 gKind16Chars[1284];
u8 gKind15Chars[1308];
u8 gKind8Chars[1336];
u8 gKind9Chars[1352];
u8 gKind5Chars[1412];
u8 gKind19Chars[1472];
u8 gPlayerEntriesChars[1828];
u8 gKind18Chars[1888];
u8 gKind17Chars[1988];
u8 gValueTableCompressedObjHalfwords[952];
u8 gKindChars0[848];

struct RomData {
    void *to;
    u32 size;
    s32 overlay;   // -1 = the part that is always loaded
    u32 address;   // where the DS has it
};
static const RomData kData[] = {
    {gBg1CharDataCompressed, sizeof gBg1CharDataCompressed, -1, 0x02039218},
    {gMainBg0CharData, sizeof gMainBg0CharData, 1, 0x020cd144},
    {gMainBg0ScrData, sizeof gMainBg0ScrData, 1, 0x020cd934},
    {gSubBg2CharData, sizeof gSubBg2CharData, 1, 0x020cdb24},
    {gSubBg2ScrData, sizeof gSubBg2ScrData, 1, 0x020ce86c},
    {gKind22Chars, sizeof gKind22Chars, 127, 0x020a9140},
    {gKind27Chars, sizeof gKind27Chars, 127, 0x020a92b8},
    {gKind21Chars, sizeof gKind21Chars, 127, 0x020a9434},
    {gKind14Chars, sizeof gKind14Chars, 127, 0x020a95cc},
    {gKind40Chars, sizeof gKind40Chars, 127, 0x020a978c},
    {gKind39Chars, sizeof gKind39Chars, 127, 0x020a9964},
    {gKind41Chars, sizeof gKind41Chars, 127, 0x020a9b48},
    {gKind43Chars, sizeof gKind43Chars, 127, 0x020a9d60},
    {gKind25Chars, sizeof gKind25Chars, 127, 0x020a9f90},
    {gParticipantKindChars, sizeof gParticipantKindChars, 127, 0x020aa1f8},
    {gKind45Chars, sizeof gKind45Chars, 127, 0x020aa468},
    {gKind42Chars, sizeof gKind42Chars, 127, 0x020aa6e0},
    {gKind7Chars, sizeof gKind7Chars, 127, 0x020aa95c},
    {gKind44Chars, sizeof gKind44Chars, 127, 0x020aabe0},
    {gKind20Chars, sizeof gKind20Chars, 127, 0x020aae68},
    {gKindsAfterParticipantChars, sizeof gKindsAfterParticipantChars, 127, 0x020ab14c},
    {gKind26Chars, sizeof gKind26Chars, 127, 0x020ab490},
    {gKind4Chars, sizeof gKind4Chars, 127, 0x020ab874},
    {gKind23Chars, sizeof gKind23Chars, 127, 0x020abc8c},
    {gKind12Chars, sizeof gKind12Chars, 127, 0x020ac0a4},
    {gKind13Chars, sizeof gKind13Chars, 127, 0x020ac4d4},
    {gKind24Chars, sizeof gKind24Chars, 127, 0x020ac918},
    {gKind3Chars, sizeof gKind3Chars, 127, 0x020acd94},
    {gKind11Chars, sizeof gKind11Chars, 127, 0x020ad214},
    {gKind10Chars, sizeof gKind10Chars, 127, 0x020ad6a8},
    {gKind6Chars, sizeof gKind6Chars, 127, 0x020adba0},
    {gKind16Chars, sizeof gKind16Chars, 127, 0x020ae0a0},
    {gKind15Chars, sizeof gKind15Chars, 127, 0x020ae5a4},
    {gKind8Chars, sizeof gKind8Chars, 127, 0x020aeac0},
    {gKind9Chars, sizeof gKind9Chars, 127, 0x020aeff8},
    {gKind5Chars, sizeof gKind5Chars, 127, 0x020af540},
    {gKind19Chars, sizeof gKind19Chars, 127, 0x020afac4},
    {gPlayerEntriesChars, sizeof gPlayerEntriesChars, 127, 0x020b0084},
    {gKind18Chars, sizeof gKind18Chars, 127, 0x020b07a8},
    {gKind17Chars, sizeof gKind17Chars, 127, 0x020b0f08},
    {gValueTableCompressedObjHalfwords, sizeof gValueTableCompressedObjHalfwords, 128, 0x020fe000},
    {gKindChars0, sizeof gKindChars0, 130, 0x021391cc},
};

static u32 word(u32 offset) { return *(const u32 *) (hw_rom + offset); }

// main: the unpacked first part of the program, which begins at base.
extern "C" BOOL romdata_load(const u8 *main, u32 base, u32 size) {
    u8 *image = NULL;
    s32 loaded = -1;
    u32 imageBase = 0, imageSize = 0;
    BOOL good = TRUE;
    for (const RomData &d : kData) {
        if (d.overlay >= 0 && d.overlay != loaded) {
            free(image);
            image = NULL;
            loaded = d.overlay;
            const u32 entry = word(0x50) + d.overlay * 32;  // overlay table: id, address, size, ..., file, packed size and flag
            if (entry + 32 > hw_rom_size) return FALSE;
            const u32 file = word(0x48) + word(entry + 24) * 8;
            if (file + 8 > hw_rom_size) return FALSE;
            const u32 from = word(file), length = word(file + 4) - from, packed = word(entry + 28);
            imageBase = word(entry + 4), imageSize = word(entry + 8);
            if (length > imageSize || imageSize > 0x100000 || from + length > hw_rom_size) return FALSE;
            image = (u8 *) malloc(imageSize);
            if (image == NULL) return FALSE;
            memset(image, 0, imageSize);
            memcpy(image, hw_rom + from, length);
            if ((packed >> 24 & 1) != 0) MIi_UncompressBackward(image + (packed & 0xffffff));
        }
        const u8 *from = d.overlay < 0 ? main : image;
        const u32 offset = d.address - (d.overlay < 0 ? base : imageBase), most = d.overlay < 0 ? size : imageSize;
        if (offset + d.size > most) good = FALSE;
        else memcpy(d.to, from + offset, d.size);
        if (((const u8 *) d.to)[0] != 0x10) good = FALSE;  // the mark of packed data
    }
    free(image);
    return good;
}

// For tests: one number over all of it. 0x8efd74ac with the USA version.
extern "C" u32 romdata_sum(void) {
    u32 h = 0x811c9dc5;
    for (const RomData &d : kData)
        for (u32 i = 0; i < d.size; i++) h = (h ^ ((const u8 *) d.to)[i]) * 0x01000193;
    return h;
}
