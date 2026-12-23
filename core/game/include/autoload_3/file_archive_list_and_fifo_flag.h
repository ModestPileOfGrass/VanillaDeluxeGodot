#pragma once

#include "types.h"

typedef struct FSArchive FSArchive;
typedef union FileCommandData FileCommandData;

extern u16 FifoCtrlInit;
extern FSArchive *arc_list;
extern FileCommandData current_dir_pos;
