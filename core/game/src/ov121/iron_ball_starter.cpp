#include "ov121/iron_ball_starter.h"
#include "ov000/reactive_object.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "types.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov121/common.h"
#include "ov121/iron_ball.h"

Process *CreateIronBallStarter(void) {
    return new IronBallStarter;
}

s32 IronBallStarter::TryInitOnCreate() {
    mUnk_3f3 = mCreationParam & 0xf;
    mVisible = 0;
    return TRUE;
}

// If the tile at the position has bit 0x10000: sets the start request of the first IronBall with the same group id.
BOOL IronBallStarter::AdvanceNormalState() {
    if (GetTileValueAtFixedPos(mPos.x, mPos.y) & 0x10000) {
        IronBall *ironBall = (IronBall *) FindNextObjectOfKind(PROCESS_KIND_IRON_BALL, NULL);
        while (ironBall != NULL) {
            if (mUnk_3f3 == ironBall->mGroupId) {
                ironBall->mStartRequested = 1;
                RequestEndAndAdjustEntry(0);
                return TRUE;
            }
            ironBall = (IronBall *) FindNextObjectOfKind(PROCESS_KIND_IRON_BALL, ironBall);
        }
    }
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

void IronBallStarter::NotifyEndRequested() {}

s32 IronBallStarter::Release() {
    return TRUE;
}

ProcessKindRecord gIronBallStarterRecord = {{CreateIronBallStarter, 0x68, 0xe1}, 0};
