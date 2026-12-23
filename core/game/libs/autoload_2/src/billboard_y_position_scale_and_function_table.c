#include "draw_opcodes_and_render_init.h"
#include "node_mix_opcode.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "geometry_flush_and_node_opcodes.h"
#include "node_opcodes_and_joint_send.h"

#pragma explicit_zero_data on
s32 gSbcBillboardYScale[3] = {0, 0, 0};
s32 gSbcBillboardYPosition[3] = {0, 0, 0};
#pragma explicit_zero_data off

void *NNS_G3dFuncSbcTable[32] = {NNSi_G3dFuncSbc_NOP,      NNSi_G3dFuncSbc_RET,    NNSi_G3dFuncSbc_NODE,
                           NNSi_G3dFuncSbc_MTX,      NNSi_G3dFuncSbc_MAT,    NNSi_G3dFuncSbc_SHP,
                           NNSi_G3dFuncSbc_NODEDESC, NNSi_G3dFuncSbc_BB,     NNSi_G3dFuncSbc_BBY,
                           NNSi_G3dFuncSbc_NODEMIX,  NNSi_G3dFuncSbc_CALLDL, NNSi_G3dFuncSbc_POSSCALE,
                           NNSi_G3dFuncSbc_ENVMAP,   NNSi_G3dFuncSbc_PRJMAP};
