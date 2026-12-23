#pragma once

#include "types.h"
#include "ov010/model_projectile.h"
#include "main/model_render.h"

class ModelProjectile;

class BoomerangKindModel : public KindModel {
public:
    BoomerangKindModel();
    virtual ~BoomerangKindModel();
    virtual BOOL TryCreateModel();
    virtual void DrawProjectileModel(ModelProjectile *projectile);

    /* 04 */ ModelRender mModelRender;
};
