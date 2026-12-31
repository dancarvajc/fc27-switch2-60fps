// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include "common.h"

typedef struct {
    u32 width, height;
} Size;

HIDDEN int isGameSupported(void);
HIDDEN u32 displayRefreshRate(void);
HIDDEN Size fixedRenderSize(void);
HIDDEN Size currentRenderSize(void);
HIDDEN Size currentUpscaledSize(void);
