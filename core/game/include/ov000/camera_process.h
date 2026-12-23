#pragma once
#include "types.h"
#include "matrix_copy_44_to_43_and_identity.h"
#include "matrix_copy_43_to_44_and_identity.h"
#include "autoload_2/process_create_delete.h"
#include "model_draw_state.h"

class Vector;

struct LightMaterialRow {
    /* 00 */ s16 mLightVectorX;
    /* 02 */ s16 mLightVectorY;
    /* 04 */ s16 mLightVectorZ;
    /* 06 */ u16 mLightColor;
    /* 08 */ u16 mMaterialDiffuse;
    /* 0a */ u16 mMaterialAmbient;
    /* 0c */ u16 mMaterialEmission;
};

extern const LightMaterialRow gLightMaterialTable[6];
extern Vector gLightVectors[4];
extern u16 gLightColors[4];
extern u16 gMaterialAmbient;
extern u16 gMaterialDiffuse;
extern u16 gMaterialEmission;

void SetMaterialColors(void);
void SetLightAndMaterialFromTable(u32 tableIndex);
void NormalizeAndStoreLightVector(s32 index, Vector *vector);

class CameraPose;

extern CameraPose *gCameraObject;
extern s32 gCameraZoom;
extern u16 gMaterialAmbient;
extern u16 gMaterialDiffuse;

class CameraProcess : public EndOnFailedCreateProcess {
public:
    CameraProcess() {
        MTX_Identity44_(&mUnk_5c);
        MTX_Identity43_(&mViewMatrix);
    }
    virtual ~CameraProcess() {}
    virtual s32 DrawObject();

    /* 5c */ MtxFx44 mUnk_5c;
    /* 9c */ MtxFx43 mViewMatrix;
};
