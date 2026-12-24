// NVIDIA's 3D-guided neural rendering ("DLSS 5") in slot VK_SLOT_NEURAL, after DLSS. The official way only: an ordinary NGX
// feature with NVIDIA's own signed library nvngx_dlssnr.dll, which the player brings himself. It is never part of the
// repository or a package. GeForce RTX 50.
#pragma once
#include "dlss.h"
// The same values as for DLSS: color and output have the full size, preset is the style 0..2.
int neural_values(const DlssFrame *f);
void neural_strength(int structure, int tone, int skin, int all);   // percent, from the next picture on
const char *neural_state(void);
int neural_runs(void);
