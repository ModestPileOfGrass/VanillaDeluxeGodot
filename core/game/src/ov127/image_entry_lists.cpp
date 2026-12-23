#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/image_entry_lists.h"

OamSourceEntry gImageOpponentSecondFrameEntries[2] = {{0xb1f880f8, 0x4}, {0x71f800e8, 0xffff0084}};
OamSourceEntry gImageSecondFrameEntries[2] = {{0x81f880e8, 0x4}, {0x41f80008, 0xffff0084}};
OamSourceEntry gImageFirstFrameEntries[2] = {{0x81f000e8, 0x0}, {0x81f04008, 0xffff0080}};
OamSourceEntry gImageOpponentFirstFrameEntries[2] = {{0xb1f000f8, 0x0}, {0xb1f040e8, 0xffff0080}};
OamSourceEntry gImageThirdFrameEntries[2] = {{0x41fc80e8, 0x11f}, {0x1fc8008, 0xffff019f}};
OamSourceEntry gImageOpponentThirdFrameEntries[2] = {{0x71fc80f8, 0x11f}, {0x31fc80e8, 0xffff019f}};
OamSourceEntry gImageEntryList6[3] = {{0x81f880f0, 0x2010}, {0x81f880e8, 0x116}, {0x41f80008, 0xffff0196}};
OamSourceEntry gImageEntryList7[3] = {{0x81f000f0, 0x1012}, {0x81f000e8, 0x112}, {0x81f04008, 0xffff0192}};
OamSourceEntry gImageEntryList8[3] = {{0x81f880f0, 0x1016}, {0x81f880e8, 0x116}, {0x41f80008, 0xffff0196}};
OamSourceEntry gImageEntryList9[3] = {{0x81f000f0, 0x1018}, {0x81f000e8, 0x112}, {0x81f04008, 0xffff0192}};
OamSourceEntry gImageEntryList10[3] = {{0x81f780f0, 0x101c}, {0x81f880e8, 0x116}, {0x41f80008, 0xffff0196}};
OamSourceEntry gImageEntryList11[3] = {{0x81ef00f0, 0x1086}, {0x81f000e8, 0x112}, {0x81f04008, 0xffff0192}};
OamSourceEntry gImageEntryList14[3] = {{0x81f880f0, 0x2090}, {0x81f880e8, 0x116}, {0x41f80008, 0xffff0196}};
OamSourceEntry gImageEntryList13[3] = {{0x81f000f0, 0x208c}, {0x81f000e8, 0x112}, {0x81f04008, 0xffff0192}};
OamSourceEntry gImageEntryList5[3] = {{0x81f000f0, 0x200c}, {0x81f000e8, 0x112}, {0x81f04008, 0xffff0192}};
OamSourceEntry gImageEntryList4[3] = {{0x81f880f0, 0x200a}, {0x81f880e8, 0x116}, {0x41f80008, 0xffff0196}};
OamSourceEntry gImageEntryList33[3] = {{0xb1f980f0, 0x101c}, {0xb1f880f8, 0x116}, {0x71f800e8, 0xffff0196}};
OamSourceEntry gImageEntryList16[3] = {{0x81f880f0, 0x2096}, {0x81f880e8, 0x116}, {0x41f80008, 0xffff0196}};
OamSourceEntry gImageEntryList15[3] = {{0x81f000f0, 0x2092}, {0x81f000e8, 0x112}, {0x81f04008, 0xffff0192}};
OamSourceEntry gImageEntryList19[3] = {{0x81f000f0, 0x2109}, {0x81f000e8, 0x112}, {0x81f04008, 0xffff0192}};
OamSourceEntry gImageEntryList20[3] = {{0x81f880f0, 0x201e}, {0x81f880e8, 0x116}, {0x41f80008, 0xffff0196}};
OamSourceEntry gImageEntryList21[3] = {{0x81f000f0, 0x110d}, {0x81f000e8, 0x112}, {0x81f04008, 0xffff0192}};
OamSourceEntry gImageEntryList22[3] = {{0x81f780f0, 0x109e}, {0x81f880e8, 0x116}, {0x41f80008, 0xffff0196}};
OamSourceEntry gImageEntryList41[3] = {{0xb1f980f0, 0x109c}, {0xb1f880f8, 0x116}, {0x71f800e8, 0xffff0196}};
OamSourceEntry gImageEntryList32[3] = {{0xb1f000f0, 0x1018}, {0xb1f000f8, 0x112}, {0xb1f040e8, 0xffff0192}};
OamSourceEntry gImageEntryList31[3] = {{0xb1f880f0, 0x1016}, {0xb1f880f8, 0x116}, {0x71f800e8, 0xffff0196}};
OamSourceEntry gImageEntryList45[3] = {{0xb1f980f0, 0x109e}, {0xb1f880f8, 0x116}, {0x71f800e8, 0xffff0196}};
OamSourceEntry gImageEntryList27[3] = {{0xb1f880f0, 0x200a}, {0xb1f880f8, 0x116}, {0x71f800e8, 0xffff0196}};
OamSourceEntry gImageEntryList40[3] = {{0xb1f000f0, 0x1098}, {0xb1f000f8, 0x112}, {0xb1f040e8, 0xffff0192}};
OamSourceEntry gImageEntryList28[3] = {{0xb1f000f0, 0x200c}, {0xb1f000f8, 0x112}, {0xb1f040e8, 0xffff0192}};
OamSourceEntry gImageEntryList12[3] = {{0x81f780f0, 0x108a}, {0x81f880e8, 0x116}, {0x41f80008, 0xffff0196}};
OamSourceEntry gImageEntryList3[3] = {{0x81f000f0, 0x2006}, {0x81f000e8, 0x112}, {0x81f04008, 0xffff0192}};
OamSourceEntry gImageEntryList39[3] = {{0xb1f880f0, 0x2096}, {0xb1f880f8, 0x116}, {0x71f800e8, 0xffff0196}};
OamSourceEntry gImageEntryList44[3] = {{0xb1f000f0, 0x110d}, {0xb1f000f8, 0x112}, {0xb1f040e8, 0xffff0192}};
OamSourceEntry gImageEntryList38[3] = {{0xb1f000f0, 0x2092}, {0xb1f000f8, 0x112}, {0xb1f040e8, 0xffff0192}};
OamSourceEntry gImageEntryList35[3] = {{0xb1f980f0, 0x108a}, {0xb1f880f8, 0x116}, {0x71f800e8, 0xffff0196}};
OamSourceEntry gImageEntryList36[3] = {{0xb1f000f0, 0x208c}, {0xb1f000f8, 0x112}, {0xb1f040e8, 0xffff0192}};
OamSourceEntry gImageEntryList29[3] = {{0xb1f880f0, 0x2010}, {0xb1f880f8, 0x116}, {0x71f800e8, 0xffff0196}};
OamSourceEntry gImageEntryList17[3] = {{0x81f000f0, 0x1098}, {0x81f000e8, 0x112}, {0x81f04008, 0xffff0192}};
OamSourceEntry gImageEntryList18[3] = {{0x81f780f0, 0x109c}, {0x81f880e8, 0x116}, {0x41f80008, 0xffff0196}};
OamSourceEntry gImageEntryList43[3] = {{0xb1f880f0, 0x201e}, {0xb1f880f8, 0x116}, {0x71f800e8, 0xffff0196}};
OamSourceEntry gImageEntryList37[3] = {{0xb1f880f0, 0x2090}, {0xb1f880f8, 0x116}, {0x71f800e8, 0xffff0196}};
OamSourceEntry gImageEntryList30[3] = {{0xb1f000f0, 0x1012}, {0xb1f000f8, 0x112}, {0xb1f040e8, 0xffff0192}};
OamSourceEntry gImageEntryList34[3] = {{0xb1f100f0, 0x1086}, {0xb1f000f8, 0x112}, {0xb1f040e8, 0xffff0192}};
OamSourceEntry gImageEntryList26[3] = {{0xb1f000f0, 0x2006}, {0xb1f000f8, 0x112}, {0xb1f040e8, 0xffff0192}};
OamSourceEntry gImageEntryList42[3] = {{0xb1f000f0, 0x2109}, {0xb1f000f8, 0x112}, {0xb1f040e8, 0xffff0192}};
ImageEntryLists gImageEntryLists = {gImageFirstFrameEntries,
                                    gImageSecondFrameEntries,
                                    gImageThirdFrameEntries,
                                    gImageEntryList3,
                                    gImageEntryList4,
                                    gImageEntryList5,
                                    gImageEntryList6,
                                    gImageEntryList7,
                                    gImageEntryList8,
                                    gImageEntryList9,
                                    gImageEntryList10,
                                    gImageEntryList11,
                                    gImageEntryList12,
                                    gImageEntryList13,
                                    gImageEntryList14,
                                    gImageEntryList15,
                                    gImageEntryList16,
                                    gImageEntryList17,
                                    gImageEntryList18,
                                    gImageEntryList19,
                                    gImageEntryList20,
                                    gImageEntryList21,
                                    gImageEntryList22,
                                    gImageOpponentFirstFrameEntries,
                                    gImageOpponentSecondFrameEntries,
                                    gImageOpponentThirdFrameEntries,
                                    gImageEntryList26,
                                    gImageEntryList27,
                                    gImageEntryList28,
                                    gImageEntryList29,
                                    gImageEntryList30,
                                    gImageEntryList31,
                                    gImageEntryList32,
                                    gImageEntryList33,
                                    gImageEntryList34,
                                    gImageEntryList35,
                                    gImageEntryList36,
                                    gImageEntryList37,
                                    gImageEntryList38,
                                    gImageEntryList39,
                                    gImageEntryList40,
                                    gImageEntryList41,
                                    gImageEntryList42,
                                    gImageEntryList43,
                                    gImageEntryList44,
                                    gImageEntryList45};
