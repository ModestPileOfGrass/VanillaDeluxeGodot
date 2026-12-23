#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/odd_actor_images.h"

OamSourceEntry *gOddActorImages[5] = {gOddActorImage0, gOddActorImage1, gOddActorImage2, gOddActorImage3,
                                      gOddActorImage4};
OamSourceEntry gOddActorImage2[4] = {{0x1e480f0, 0x301a}, {0x1480f0, 0x301a}, {0x1f040f8, 0xcc}, {0x40f8, 0xffff00cd}};
OamSourceEntry gOddActorImage1[4] = {
    {0x1e740f8, 0x3097}, {0x1f700f8, 0x3099}, {0x100940f8, 0x3097}, {0x100100f8, 0xffff3099}};
OamSourceEntry gOddActorImage3[6] = {{0x1840f8, 0x3097},   {0x2800f8, 0x3099}, {0x11d840f8, 0x3097},
                                     {0x11d000f8, 0x3099}, {0x1f040f8, 0xec},  {0x40f8, 0xffff00ed}};
OamSourceEntry gOddActorImage4[6] = {{0x1e000fb, 0x301c}, {0x1d800fb, 0x301c}, {0x1d000fb, 0x301c},
                                     {0x1800fb, 0x301c},  {0x2000fb, 0x301c},  {0x2800fb, 0xffff301c}};
OamSourceEntry gOddActorImage0[6] = {{0x1f800fb, 0x301c}, {0x1f000fb, 0x301c}, {0x1e800fb, 0x301c},
                                     {0xfb, 0x301c},      {0x800fb, 0x301c},   {0x1000fb, 0xffff301c}};
