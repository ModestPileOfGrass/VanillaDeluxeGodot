#pragma once

#include "types.h"
#include "render_object_resources_5.h"

typedef struct MtxFx44 MtxFx44;

#ifdef __cplusplus
extern "C" {
#endif

void texmtxCalc_flagRS_(MtxFx44 *matrix, NNSG3dMatAnmResult *matAnmResult);
void texmtxCalc_flagR_(MtxFx44 *matrix, NNSG3dMatAnmResult *matAnmResult);
void texmtxCalc_flagS_(MtxFx44 *matrix, NNSG3dMatAnmResult *matAnmResult);
void texmtxCalc_flagTRS_(MtxFx44 *matrix);
void texmtxCalc_flagTR_(MtxFx44 *matrix, NNSG3dMatAnmResult *matAnmResult);
void texmtxCalc_flagTS_(MtxFx44 *matrix, NNSG3dMatAnmResult *matAnmResult);
void texmtxCalc_flagT_(MtxFx44 *matrix, NNSG3dMatAnmResult *matAnmResult);
void texmtxCalc_flag_(MtxFx44 *matrix, NNSG3dMatAnmResult *matAnmResult);

#ifdef __cplusplus
}
#endif
