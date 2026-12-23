#pragma once

// Handler step protocol of mCurrentFuncStep, mDrawFuncStep and mSecondCurrentFuncStep. Replacing a handler calls
// the old one once with the step at FUNC_STEP_EXIT (when there is one), then the new one once with FUNC_STEP_ENTER; a
// handler may do setup under FUNC_STEP_ENTER and cleanup under FUNC_STEP_EXIT, and steps 1, 2, ... are its own.
#define FUNC_STEP_ENTER 0
#define FUNC_STEP_EXIT (-1)
