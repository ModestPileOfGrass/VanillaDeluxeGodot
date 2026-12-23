#pragma once

#include "types.h"

class SLogo;

struct ProcessKindRecord;

extern ProcessKindRecord gSLogoRecord;

void ResetTitleSLogo(SLogo *logo);

BOOL LoadSLogoNsbmd(void);

class Process;

Process *CreateSLogo(void);

// Value of TitleSequence::mState.
#define TITLE_SEQUENCE_START_LUIGI_RIGHT 20

#define S_LOGO_STATE_START_BLEND_ON_CREATOR 0

#define S_LOGO_STATE_FADE_IN_THEN_SET_CREATOR 1
