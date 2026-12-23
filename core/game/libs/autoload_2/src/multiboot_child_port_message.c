#include "multiboot_child_port_message.h"
#include "multiboot_beacon_and_game_info.h"

extern Unk02098048 *p_mbi_param;

void ProcessMultiBootChildPortMessage(Unk020797ec *a) {
    if (a->mUnk_02 != 0) {
        return;
    }
    switch (a->mUnk_04) {
        case 7:
        case 9:
            break;
        case 21:
            p_mbi_param->mUnk_51c(9, a);
            break;
        case 25:
        case 26:
            break;
    }
}
