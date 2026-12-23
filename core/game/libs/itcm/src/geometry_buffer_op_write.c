#include "geometry_buffer_op_write.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "autoload_3/geometry_buffer_state.h"
#include "registers.h"
#include "geometry_flush_and_node_opcodes.h"

void NNS_G3dGeBufferOP_N(u32 command, const void *parameters, u32 parameterCount) {
    Unk02092bb0 *d;
    u32 e;

    d = NNS_G3dGeBuffer;
    if (d != 0) {
        if (NNS_G3dFlagGXDmaAsync != 0 && d->mUnk_00 + 1 + parameterCount <= 0xc0) {
            e = d->mUnk_00;
            d->mUnk_00 = e + 1;
            NNS_G3dGeBuffer->mUnk_04[e] = command;
            if (parameterCount == 0) {
                return;
            }
            MIi_CpuCopyFast(parameters, &NNS_G3dGeBuffer->mUnk_04[NNS_G3dGeBuffer->mUnk_00], parameterCount * 4);
            NNS_G3dGeBuffer->mUnk_00 += parameterCount;
            return;
        }
        if (d->mUnk_00 != 0) {
            NNS_G3dGeFlushBuffer();
        } else if (NNS_G3dFlagGXDmaAsync != 0) {
            NNS_G3dGeWaitSendDL();
        }
    } else if (NNS_G3dFlagGXDmaAsync != 0) {
        NNS_G3dGeWaitSendDL();
    }
    reg_G3X_GXFIFO = command;
    MIi_CpuSend32(parameters, &reg_G3X_GXFIFO, parameterCount * 4);
}
