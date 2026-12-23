#include "main/textured_strip.h"
#include "main/touch_state.h"

void ClearTouchState(void) {
    s32 i;
    for (i = 0; i < 2; i++) {
        gTouchDown[i] = 0;
        gTouchChanged[i] = 0;
        gTouchX[i] = 0;
        gTouchY[i] = 0;
    }
}

void RefreshTouchState(void) {
    s32 i;
    for (i = 0; i < 2; i++) {
        u8 newDown = gTouchRecords[i].mDown;
        gTouchChanged[i] = newDown ^ gTouchDown[i];
        gTouchDown[i] = newDown;
        gTouchX[i] = gTouchRecords[i].mX;
        gTouchY[i] = gTouchRecords[i].mY;
    }
}

u8 gTouchDown[4];
u8 gTouchChanged[4];
u8 gTouchX[4];
u8 gTouchY[4];
