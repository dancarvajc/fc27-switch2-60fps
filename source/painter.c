// SPDX-License-Identifier: GPL-2.0-only
#include "painter.h"

#include "nvn.h"

#define TEXT_TOP ((PANEL_LINE_HEIGHT - FONT_SIZE) / 2)

typedef struct {
    float red, green, blue;
} Color;

static const Color Paper = {0.05f, 0.07f, 0.12f}, Ink = {0.85f, 0.87f, 0.9f}, SelectedInk = {0.35f, 0.95f, 0.55f};

static u64 packBits(Color color, float scale, u32 bits) {
    const float highest = scale * (float)((1u << bits) - 1);
    return (u64)(color.red * highest + 0.5f) | (u64)(color.green * highest + 0.5f) << bits |
           (u64)(color.blue * highest + 0.5f) << 2 * bits;
}

static u64 packHalfFloats(Color color) {
    const union { _Float16 numbers[4]; u64 bits; } linear = {
        {(_Float16)(color.red * color.red), (_Float16)(color.green * color.green), (_Float16)(color.blue * color.blue), 1}};
    return linear.bits;
}

static u64 encode(int format, Color color) {
    switch (format) {
    case NVN_BGRA8:
    case NVN_BGRX8:
    case NVN_BGRA8_SRGB:
    case NVN_BGRX8_SRGB:
        return packBits((Color){color.blue, color.green, color.red}, 1, 8) | 0xFF000000;
    case NVN_RGB10A2:
        // In HDR10, 1.0 is 10,000 nits. Up to 0.65, text is readable there and in SDR.
        return packBits(color, 0.65f, 10) | 0xC0000000;
    case NVN_RGBA16F:
    case NVN_RGBX16F:
        return packHalfFloats(color);
    default:
        return packBits(color, 1, 8) | 0xFF000000;
    }
}

static int hasInk(const Panel* panel, u32 x, u32 y) {
    const u32 line = y % PANEL_LINE_HEIGHT - TEXT_TOP;
    const char letter = panel->text[y / PANEL_LINE_HEIGHT][x / FONT_SIZE];
    if (line >= FONT_SIZE || letter < FONT_FIRST || letter > FONT_LAST) return 0;
    return Font[letter - FONT_FIRST][line] >> x % FONT_SIZE & 1;
}

u32 pixelSize(int format) {
    switch (format) {
    case NVN_RGBA8:
    case NVN_RGBX8:
    case NVN_RGBA8_SRGB:
    case NVN_RGBX8_SRGB:
    case NVN_BGRA8:
    case NVN_BGRX8:
    case NVN_BGRA8_SRGB:
    case NVN_BGRX8_SRGB:
    case NVN_RGB10A2:
        return 4;
    case NVN_RGBA16F:
    case NVN_RGBX16F:
        return 8;
    default:
        return 0;
    }
}

void paintPanel(const Panel* panel, const Picture* picture, void* pixels) {
    const u64 paper = encode(picture->format, Paper);
    const u64 inks[] = {encode(picture->format, Ink), encode(picture->format, SelectedInk)};
    const u32 scale = (u32)picture->scale;
    const u32 width = panel->columns * FONT_SIZE * scale, height = panel->rows * PANEL_LINE_HEIGHT * scale;
    const int is_wide = pixelSize(picture->format) == 8;
    for (u32 row = 0; row < height; row++) {
        const u32 y = (picture->is_upside_down ? height - 1 - row : row) / scale;
        const u64 ink = inks[y / PANEL_LINE_HEIGHT == panel->selected_row];
        for (u32 column = 0; column < width; column++) {
            const u64 color = hasInk(panel, column / scale, y) ? ink : paper;
            if (is_wide) ((u64*)pixels)[row * width + column] = color;
            else ((u32*)pixels)[row * width + column] = (u32)color;
        }
    }
}
