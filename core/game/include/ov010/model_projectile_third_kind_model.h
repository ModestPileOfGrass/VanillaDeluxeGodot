#pragma once

#include "types.h"
#include "main/model_render.h"
#include "ov010/model_projectile.h"

struct BoundsRect;

struct ColliderParams;

extern const s32 gThirdKindVelocityXs[2];
extern const BoundsRect gThirdKindBoundsRect;
extern const ColliderParams gThirdKindAbsAngle2000To6000Params;
extern const ColliderParams gThirdKindAbsAngleOutsideParams;

class ModelProjectile;

class ThirdKindModel : public KindModel {
public:
    ThirdKindModel();
    virtual ~ThirdKindModel();
    virtual BOOL TryCreateModel();
    virtual void DrawProjectileModel(ModelProjectile *projectile);

    /* 04 */ ModelRender mModelRender;
};
