#pragma once

#include "types.h"
#include "main/model_render.h"
#include "ov010/rotated_strip.h"

struct NNSG3dRS;

class Process;

class ReactiveObject;
class ColliderObject;

class WNegi;

class TextureHolder;

void LoadObjLiftBlockNsbtx(void);

BOOL TryLocateObjLiftBlockTexture(TextureHolder *holder);

void WriteWNegiNodeRotationZ(NNSG3dRS *nodeCallbackState);
void ResolveWNegiRightSideContact(WNegi *owner, ColliderObject *reactiveObject);
void ResolveWNegiLeftSideContact(WNegi *owner, ColliderObject *reactiveObject);
void ResolveWNegiFullWidthSideContact(WNegi *owner, ColliderObject *reactiveObject);
void ResolveWNegiUndersideContact(WNegi *owner, ColliderObject *reactiveObject);
void ResolveWNegiTopContact(WNegi *owner, ColliderObject *reactiveObject);

BOOL LoadWNegiFiles(void);

Process *CreateWNegi(void);

struct QuadDrawer {
    void DrawQuadsAtPosition(Vector *drawPosition);
    void InitQuadsFromSize(s32 sizeX, s32 sizeY);
    void DrawQuads();
    void RefreshVertexPositions(s32 sizeX, s32 sizeY);
    void RefreshTexCoords(s32 sizeX, s32 sizeY);

    /* 00 */ TextureHolder mTextureHolder;
    /* 08 */ TextureParams mTextureParams;
    /* 10 */ u32 mTexCoordSizeXHighY;
    /* 14 */ u32 mTexCoordSizeXLowY;
    /* 18 */ u32 mTexCoordSizeYLowX;
    /* 1c */ u32 mTexCoordSizeYHighX;
    /* 20 */ u16 mLeftEdge;
    /* 22 */ u16 mRightEdge;
    /* 24 */ u16 mLeftInnerEdge;
    /* 26 */ u16 mBottomEdge;
    /* 28 */ u16 mRightInnerEdge;
    /* 2a */ u8 pad_2a[2];
};
