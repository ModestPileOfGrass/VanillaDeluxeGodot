#pragma once

#include "types.h"

struct ObjectPassList;

struct ObjectTree;

class ObjectIdList;

extern ObjectTree gConnectTree;

extern ObjectPassList gExecuteList;

extern ObjectPassList gDeleteList;

extern ObjectPassList gDrawList;

extern ObjectPassList gCreateList;

extern ObjectIdList gObjectIdLists[8];
