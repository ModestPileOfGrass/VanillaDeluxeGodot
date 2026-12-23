#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/even_actor_images.h"

OamSourceEntry gEvenActorImage1[2] = {{0x81e880f4, 0x3017}, {0x900880f4, 0xffff3017}};
OamSourceEntry *gEvenActorImages[5] = {gEvenActorImage0, gEvenActorImage1, gEvenActorImage2, gEvenActorImage3,
                                       gEvenActorImage4};
OamSourceEntry gEvenActorImage3[4] = {
    {0x801780f4, 0x3017}, {0x402780f4, 0x3019}, {0x91d980f4, 0x3017}, {0x51d180f4, 0xffff3019}};
OamSourceEntry gEvenActorImage2[4] = {
    {0x41e580f4, 0x301f}, {0x401380f4, 0x301f}, {0x1e50014, 0x307a}, {0x130014, 0xffff307a}};
OamSourceEntry gEvenActorImage4[8] = {{0x401800f4, 0x3014}, {0x2880f4, 0x3016},      {0x184004, 0x3054},
                                      {0x280004, 0x3056},   {0x51d800f4, 0x3014},    {0x11d080f4, 0x3016},
                                      {0x11d84004, 0x3054}, {0x11d00004, 0xffff3056}};
OamSourceEntry gEvenActorImage0[8] = {{0x41e800f4, 0x3014}, {0x1f880f4, 0x3016},     {0x1e84004, 0x3054},
                                      {0x1f80004, 0x3056},  {0x500800f4, 0x3014},    {0x100080f4, 0x3016},
                                      {0x10084004, 0x3054}, {0x10000004, 0xffff3056}};
