#include "matrix_rotation_z.h"
#include "registers.h"

void G3_RotZ(s32 a, s32 b) {
    reg_G3_MTX_MULT_3x3 = b;
    reg_G3_MTX_MULT_3x3 = a;
    reg_G3_MTX_MULT_3x3 = 0;
    reg_G3_MTX_MULT_3x3 = -a;
    reg_G3_MTX_MULT_3x3 = b;
    reg_G3_MTX_MULT_3x3 = 0;
    reg_G3_MTX_MULT_3x3 = 0;
    reg_G3_MTX_MULT_3x3 = 0;
    reg_G3_MTX_MULT_3x3 = 0x1000;
}
