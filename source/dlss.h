// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include "common.h"

HIDDEN int isDlssAvailable(void);
HIDDEN int isDlssEnabled(void);
HIDDEN void allowDlss(u8* device);
HIDDEN void updateDlss(const u8* main_base);
HIDDEN int appliedDlssPreset(void);
HIDDEN int runningDlssPreset(void);
HIDDEN void setRunningDlssPreset(int preset);
HIDDEN void swapWeightsMemory(u8* device);
HIDDEN void countDlssPass(void);
HIDDEN u32 takeDlssPasses(void);
