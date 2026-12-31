// SPDX-License-Identifier: GPL-2.0-only
#include "settings.h"

#include "dlss.h"

enum { LIMIT_120, LIMIT_60, LIMIT_40, LIMIT_30 };
enum { SCREEN_60, SCREEN_120 };
enum { OUTPUT_1080P, OUTPUT_1440P, OUTPUT_4K };
enum { RESOLUTION_AUTO };
enum { SWITCH_OFF, SWITCH_ON };

static const FrameLimit FrameLimits[] = {
    [LIMIT_120] = {"120 fps", 120, 1, 8, 120},
    [LIMIT_60] = {"60 fps", 60, 1, 16, 0},
    [LIMIT_40] = {"40 fps", 40, 1, 25, 40},
    [LIMIT_30] = {"30 fps", 30, 2, 33, 0},
};
static const TvOutput TvOutputs[] = {
    [OUTPUT_1080P] = {"1080p", TV_OUTPUT_1080P},
    [OUTPUT_1440P] = {"1440p", TV_OUTPUT_1440P},
    [OUTPUT_4K] = {"4K", TV_OUTPUT_4K},
};
static const Resolution Resolutions[] = {{"Auto", 0}, {"100%", 100}, {"90%", 90}, {"80%", 80},
                                         {"70%", 70}, {"60%", 60},   {"50%", 50}};
static const DlssProfile DlssProfiles[] = {{"Off", DLSS_OFF},
                                           {"DLAA", DLSS_DLAA},
                                           {"Quality", DLSS_QUALITY},
                                           {"Balanced", DLSS_BALANCED},
                                           {"Performance", DLSS_PERFORMANCE},
                                           {"Ultra perf.", DLSS_ULTRA_PERFORMANCE}};
static const DlssModel DlssModels[] = {
    {"Default", DLSS_PRESET_DEFAULT}, {"J", DLSS_PRESET_J}, {"K", DLSS_PRESET_K}, {"I (light)", DLSS_PRESET_I}};
static const char* const Screens[] = {[SCREEN_60] = "60 Hz", [SCREEN_120] = "120 Hz"};
static const char* const Switches[] = {[SWITCH_OFF] = "Off", [SWITCH_ON] = "On"};
static const char* const Names[SETTING_COUNT] = {"Match",         "Menus/replays", "Screen",     "VRR",        "TV output",
                                                  "Internal res.", "DLSS",          "DLSS model", "FPS counter"};
static const int OptionCounts[SETTING_COUNT] = {
    COUNT_OF(FrameLimits), COUNT_OF(FrameLimits),  COUNT_OF(Screens),    COUNT_OF(Switches), COUNT_OF(TvOutputs),
    COUNT_OF(Resolutions), COUNT_OF(DlssProfiles), COUNT_OF(DlssModels), COUNT_OF(Switches)};

static int selected[SETTING_COUNT] = {
    [SETTING_MATCH_LIMIT] = LIMIT_60,
    [SETTING_SCENE_LIMIT] = LIMIT_30,
    [SETTING_VRR] = SWITCH_ON,
    [SETTING_TV_OUTPUT] = OUTPUT_1440P,
};

static int selectedOption(Setting setting) { return __atomic_load_n(&selected[setting], __ATOMIC_RELAXED); }

const FrameLimit* matchFrameLimit(void) { return &FrameLimits[selectedOption(SETTING_MATCH_LIMIT)]; }

const FrameLimit* sceneFrameLimit(void) { return &FrameLimits[selectedOption(SETTING_SCENE_LIMIT)]; }

const TvOutput* selectedTvOutput(void) { return &TvOutputs[selectedOption(SETTING_TV_OUTPUT)]; }

const Resolution* selectedResolution(void) {
    return &Resolutions[isDlssEnabled() ? RESOLUTION_AUTO : selectedOption(SETTING_RESOLUTION)];
}

const DlssProfile* selectedDlssProfile(void) { return &DlssProfiles[selectedOption(SETTING_DLSS)]; }

const DlssModel* selectedDlssModel(void) { return &DlssModels[selectedOption(SETTING_DLSS_MODEL)]; }

int isFastScreenEnabled(void) { return selectedOption(SETTING_SCREEN) == SCREEN_120; }

int isVrrEnabled(void) { return selectedOption(SETTING_VRR) == SWITCH_ON; }

int isFpsCounterEnabled(void) { return selectedOption(SETTING_FPS_COUNTER) == SWITCH_ON; }

const char* settingName(Setting setting) { return Names[setting]; }

const char* settingValue(Setting setting) {
    switch (setting) {
    case SETTING_MATCH_LIMIT:
        return matchFrameLimit()->name;
    case SETTING_SCENE_LIMIT:
        return sceneFrameLimit()->name;
    case SETTING_SCREEN:
        return Screens[selectedOption(setting)];
    case SETTING_TV_OUTPUT:
        return selectedTvOutput()->name;
    case SETTING_RESOLUTION:
        return isDlssEnabled() ? "Set by DLSS" : selectedResolution()->name;
    case SETTING_DLSS:
        return selectedDlssProfile()->name;
    case SETTING_DLSS_MODEL:
        return selectedDlssModel()->name;
    default:
        return Switches[selectedOption(setting)];
    }
}

void changeSetting(Setting setting, int step) {
    const int option = selectedOption(setting) + step;
    if (option >= 0 && option < OptionCounts[setting]) __atomic_store_n(&selected[setting], option, __ATOMIC_RELAXED);
}
