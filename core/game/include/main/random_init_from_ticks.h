#pragma once

#include "types.h"
#include "main/wireless_connection_stages.h"

class RandomState;

extern RandomState gTickSeededRandomState;

void SetCaptureOutputEffect(u32 effectType);

void SetCaptureOutputFromLevel(u32 level);
void InitRandomFromTicks(void);
