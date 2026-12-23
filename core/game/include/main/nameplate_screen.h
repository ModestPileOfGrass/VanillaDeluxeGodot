#pragma once

#include "types.h"

class NameplateScreen;

void InitTextRendering(void);

void LoadOverlaysAndSetMenuLevel(s32 unusedArgument);
void LoadTwoOverlaysIfFlagSet(s32 unusedArgument);
NameplateScreen *CreateNameplateScreen(void);
