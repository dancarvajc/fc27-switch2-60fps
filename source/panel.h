// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include "common.h"

#define PANEL_COLUMNS 36
#define PANEL_ROWS 16

typedef struct {
    char text[PANEL_ROWS][PANEL_COLUMNS];
    u32 columns, rows, selected_row, revision;
    int is_at_right;
} Panel;
