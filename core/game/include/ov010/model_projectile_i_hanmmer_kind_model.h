#pragma once

#include "types.h"
#include "main/model_render.h"
#include "ov010/model_projectile.h"

struct BoundsRect;

struct ColliderParams;

class Collider;

void SetColliderFlagOnBoomerangBros(Collider *self, Collider *other);

extern const s16 gSecondKindDirectionAngles[2];
extern const s32 gSecondKindVelocityXs[2];
extern const BoundsRect gSecondKindBoundsRect;
extern const ColliderParams gSecondKindColliderParams;

class ModelProjectile;

class IHanmmerKindModel : public KindModel {
public:
    IHanmmerKindModel();
    virtual ~IHanmmerKindModel();
    virtual BOOL TryCreateModel();
    virtual void DrawProjectileModel(ModelProjectile *projectile);

    /* 04 */ ModelRender mModelRender;
};
