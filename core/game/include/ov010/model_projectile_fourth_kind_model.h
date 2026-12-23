#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"
#include "ov010/model_projectile.h"

struct BoundsRect;

struct ColliderParams;

class ReactiveObject;

struct TileBoundsRecord;

class CountdownTimer;

class BareReactiveObject : public ReactiveObject {
public:
    virtual ~BareReactiveObject() {}
};

extern const TileBoundsRecord gModelProjectileSideBounds;
extern const TileBoundsRecord gModelProjectileUndersideBounds;
extern const TileBoundsRecord gModelProjectileTopBounds;
extern const BoundsRect gFourthKindBoundsRect;
extern const ColliderParams gFourthKindColliderParams;

class ModelProjectile;

class FourthKindModel : public KindModel {
public:
    FourthKindModel();
    virtual ~FourthKindModel();
    virtual BOOL TryCreateModel();
    virtual void DrawProjectileModel(ModelProjectile *projectile);

    /* 04 */ ModelRender mModelRender;
};
