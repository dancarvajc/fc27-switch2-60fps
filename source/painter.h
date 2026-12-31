// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include "font.h"
#include "panel.h"

#define PANEL_LINE_HEIGHT 12

typedef struct {
    int format, scale, is_upside_down;
} Picture;

HIDDEN u32 pixelSize(int format);
HIDDEN void paintPanel(const Panel* panel, const Picture* picture, void* pixels);
