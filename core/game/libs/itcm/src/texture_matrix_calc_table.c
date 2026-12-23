#include "render_object_resources.h"
#include "texture_matrix_calc_variants.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "linked_list_ops.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "model_draw_state.h"

#pragma define_section ITCM_DATA ".text" ".bss" abs32 RWX
#pragma section ITCM_DATA begin

void (*calcTexMtx_[8])(MtxFx44 *a, NNSG3dMatAnmResult *b) = {
    texmtxCalc_flag_,  texmtxCalc_flagS_,  texmtxCalc_flagR_,  texmtxCalc_flagRS_,
    texmtxCalc_flagT_, texmtxCalc_flagTS_, texmtxCalc_flagTR_,
    (void (*)(MtxFx44 *, NNSG3dMatAnmResult *)) texmtxCalc_flagTRS_,
};

#pragma section ITCM_DATA end
