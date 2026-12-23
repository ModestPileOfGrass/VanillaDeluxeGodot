#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/rising_penalty_entries.h"

OamSourceEntry gRisingPenaltyRiseFirstEntries[1] = {{0x81f040e0, 0xffff1018}};
OamSourceEntry gRisingPenaltyRiseSecondEntries[1] = {{0x81f040f0, 0xffff1058}};
OamSourceEntry gRisingPenaltyRiseThirdEntries[1] = {{0x81f040f0, 0xffff1010}};
OamSourceEntry gRisingPenaltyRiseFourthEntries[1] = {{0x81f04000, 0xffff1050}};
OamSourceEntry gRisingPenaltyPressedFirstEntries[1] = {{0x81f040e0, 0xffff101c}};
OamSourceEntry gRisingPenaltyPressedSecondEntries[1] = {{0x81f040f0, 0xffff105c}};
OamSourceEntry gRisingPenaltyPressedThirdEntries[1] = {{0x81f140f0, 0xffff1014}};
OamSourceEntry gRisingPenaltyPressedFourthEntries[1] = {{0x81f14000, 0xffff1054}};
RisingPenaltyEntries gRisingPenaltyEntries = {gRisingPenaltyRiseFirstEntries,    gRisingPenaltyRiseSecondEntries,
                                              gRisingPenaltyRiseThirdEntries,    gRisingPenaltyRiseFourthEntries,
                                              gRisingPenaltyPressedFirstEntries, gRisingPenaltyPressedSecondEntries,
                                              gRisingPenaltyPressedThirdEntries, gRisingPenaltyPressedFourthEntries};
