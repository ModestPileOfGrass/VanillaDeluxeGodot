#include "ov129/create_multi_climb_scene.h"
#include "types.h"
#include "ov129/common.h"

Process *CreateMultiClimbScene(void) {
    return new MultiClimbScene();
}
