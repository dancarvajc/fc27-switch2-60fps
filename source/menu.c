// SPDX-License-Identifier: GPL-2.0-only
#include "menu.h"

#include "buttons.h"
#include "dlss.h"
#include "fps60.h"
#include "settings.h"

#define TOGGLE_BUTTONS (BUTTON_STICK_L | BUTTON_STICK_R)
#define TITLE_ROW 1
#define FIRST_SETTING_ROW 3
#define DLSS_ROW 13
#define HELP_ROW 14
#define TEXT_COLUMN 2
#define NAME_COLUMN 4
#define DLSS_COLUMN 8
#define VALUE_COLUMN 20
#define NEXT_COLUMN 33
#define DISPLAY_COLUMN 17
#define FPS_COLUMN 27
#define NUMBER_WIDTH 3
#define COUNTER_COLUMNS 11
#define COUNTER_COLUMN 1

extern s64 osTick(void) NN("_ZN2nn2os13GetSystemTickEv");
extern s64 osTickFrequency(void) NN("_ZN2nn2os22GetSystemTickFrequencyEv");

static Panel panel;
static Setting cursor;
static u64 last_buttons;
static int is_open, is_waiting_for_release;
static u32 second_frames, measured_fps, dlss_passes;
static Size render_size, upscaled_size;
static s64 second_start;

static void measure(void) {
    const s64 now = osTick(), frequency = osTickFrequency(), elapsed = now - second_start;
    second_frames++;
    if (elapsed < frequency) return;
    measured_fps = (u32)((second_frames * frequency + elapsed / 2) / elapsed);
    render_size = currentRenderSize();
    upscaled_size = currentUpscaledSize();
    dlss_passes = takeDlssPasses();
    second_frames = 0;
    second_start = now;
}

static void navigate(u64 pressed) {
    if (pressed & BUTTON_UP && cursor > 0) cursor--;
    if (pressed & BUTTON_DOWN && cursor < SETTING_COUNT - 1) cursor++;
    if (pressed & BUTTON_LEFT) changeSetting(cursor, -1);
    if (pressed & BUTTON_RIGHT) changeSetting(cursor, 1);
    if (pressed & BUTTON_B) is_open = 0;
}

static void readInput(void) {
    const u64 buttons = readButtons(), pressed = buttons & ~last_buttons;
    if ((buttons & TOGGLE_BUTTONS) == TOGGLE_BUTTONS && pressed & TOGGLE_BUTTONS) is_open = !is_open;
    else if (is_open) navigate(pressed);
    last_buttons = buttons;
    is_waiting_for_release = is_open || (is_waiting_for_release && buttons);
    hideButtonsFromGame(is_waiting_for_release);
}

static void put(Panel* next, u32 row, u32 column, const char* text) {
    while (*text && column < PANEL_COLUMNS) next->text[row][column++] = *text++;
}

static void putNumber(Panel* next, u32 row, u32 column, u32 number, const char* unit) {
    u32 at = column + NUMBER_WIDTH;
    put(next, row, at, unit);
    do next->text[row][--at] = (char)('0' + number % 10);
    while ((number /= 10) && at > column);
}

static u32 putDigits(Panel* next, u32 row, u32 column, u32 number) {
    u32 end = column + 1;
    for (u32 rest = number; rest >= 10; rest /= 10) end++;
    for (u32 at = end; at > column; number /= 10) next->text[row][--at] = (char)('0' + number % 10);
    return end;
}

static u32 putSize(Panel* next, u32 row, u32 column, Size size) {
    const u32 separator = putDigits(next, row, column, size.width);
    put(next, row, separator, "x");
    return putDigits(next, row, separator + 1, size.height);
}

static char modelLetter(int preset) { return (char)(preset == DLSS_PRESET_DEFAULT ? 0 : 'A' + preset - 1); }

static void putDlssStatus(Panel* next) {
    put(next, DLSS_ROW, TEXT_COLUMN, "DLSS:");
    if (dlss_passes) {
        const char model[] = {' ', modelLetter(runningDlssPreset()), 0};
        u32 end = putSize(next, DLSS_ROW, DLSS_COLUMN, render_size);
        put(next, DLSS_ROW, end, " to ");
        end = putSize(next, DLSS_ROW, end + 4, upscaled_size);
        put(next, DLSS_ROW, end, model);
    } else {
        put(next, DLSS_ROW, DLSS_COLUMN, isDlssAvailable() ? "not running" : "not available");
    }
}

static void putValue(Panel* next, u32 row, Setting setting) {
    const Size size = setting == SETTING_RESOLUTION ? fixedRenderSize() : (Size){0};
    if (size.width) putSize(next, row, VALUE_COLUMN, size);
    else put(next, row, VALUE_COLUMN, settingValue(setting));
}

static Panel emptyPanel(u32 columns, u32 rows) {
    Panel next = {.columns = columns, .rows = rows, .selected_row = rows};
    for (u32 row = 0; row < PANEL_ROWS; row++)
        for (u32 column = 0; column < PANEL_COLUMNS; column++) next.text[row][column] = ' ';
    return next;
}

static void show(Panel* next) {
    int is_changed = next->rows != panel.rows || next->selected_row != panel.selected_row;
    for (u32 k = 0; k < sizeof(next->text); k++) is_changed |= (&next->text[0][0])[k] != (&panel.text[0][0])[k];
    if (!is_changed) return;
    next->revision = panel.revision + 1;
    panel = *next;
}

static void showMenu(void) {
    const u32 refresh_rate = displayRefreshRate();
    Panel next = emptyPanel(PANEL_COLUMNS, PANEL_ROWS);
    next.selected_row = FIRST_SETTING_ROW + cursor;
    put(&next, TITLE_ROW, TEXT_COLUMN, "FC27-60fps");
    if (refresh_rate) putNumber(&next, TITLE_ROW, DISPLAY_COLUMN, refresh_rate, " Hz");
    else put(&next, TITLE_ROW, DISPLAY_COLUMN, "VRR");
    putNumber(&next, TITLE_ROW, FPS_COLUMN, measured_fps, " fps");
    for (u32 setting = 0; setting < SETTING_COUNT; setting++) {
        const u32 row = FIRST_SETTING_ROW + setting;
        put(&next, row, NAME_COLUMN, settingName(setting));
        putValue(&next, row, setting);
    }
    put(&next, next.selected_row, VALUE_COLUMN - 2, "<");
    put(&next, next.selected_row, NEXT_COLUMN, ">");
    putDlssStatus(&next);
    put(&next, HELP_ROW, TEXT_COLUMN, "D-pad: change   B: close");
    show(&next);
}

static void showCounter(void) {
    Panel next = emptyPanel(COUNTER_COLUMNS, render_size.width ? 2 : 1);
    next.is_at_right = 1;
    putNumber(&next, 0, COUNTER_COLUMN, measured_fps, " fps");
    if (render_size.width) putSize(&next, 1, COUNTER_COLUMN, render_size);
    show(&next);
}

const Panel* updateMenu(void) {
    measure();
    readInput();
    if (is_open) showMenu();
    else if (isFpsCounterEnabled()) showCounter();
    else return 0;
    return &panel;
}

void closeMenu(void) {
    is_open = 0;
    is_waiting_for_release = 0;
    hideButtonsFromGame(0);
}
