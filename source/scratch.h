// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include "nvn.h"

HIDDEN int prepareScratchMemory(const NvnFunctions* nvn, void* device);
HIDDEN void rememberGameScratchMemory(u64 size);
HIDDEN void giveScratchMemory(const NvnFunctions* nvn, void* commands);
