#pragma once

#include "types.h"
#include "main/model_render.h"
#include "ov010/model_projectile.h"

struct BoundsRect;

struct ColliderParams;

extern const BoundsRect gFifthKindBoundsRect;
extern const ColliderParams gFifthKindColliderParams;

class ModelProjectile;

class Bone0KindModel : public KindModel {
public:
    Bone0KindModel();
    virtual ~Bone0KindModel();
    virtual BOOL TryCreateModel();
    virtual void DrawProjectileModel(ModelProjectile *projectile);

    /* 04 */ ModelRender mModelRender;
};
