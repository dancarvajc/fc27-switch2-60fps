// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include "common.h"

#define BUTTON_B (1u << 1)
#define BUTTON_STICK_L (1u << 4)
#define BUTTON_STICK_R (1u << 5)
#define BUTTON_LEFT (1u << 12)
#define BUTTON_UP (1u << 13)
#define BUTTON_RIGHT (1u << 14)
#define BUTTON_DOWN (1u << 15)

HIDDEN u64 readButtons(void);
HIDDEN void hideButtonsFromGame(int hide);
