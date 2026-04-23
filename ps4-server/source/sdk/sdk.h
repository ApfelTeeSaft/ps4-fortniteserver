#pragma once

#include "basic_types.h"
#include "ue4_core.h"
#include "fortnite.h"

inline void (*ProcessEvent)(void* object, void* func, void* params);

inline uintptr_t Imagebase = 0;
