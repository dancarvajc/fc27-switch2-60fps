// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include "common.h"

typedef enum {
    SETTING_MATCH_LIMIT,
    SETTING_SCENE_LIMIT,
    SETTING_SCREEN,
    SETTING_VRR,
    SETTING_TV_OUTPUT,
    SETTING_RESOLUTION,
    SETTING_DLSS,
    SETTING_DLSS_MODEL,
    SETTING_FPS_COUNTER,
    SETTING_COUNT
} Setting;

typedef struct {
    const char* name;
    double fps;
    u32 interval;
    float gpu_ms;
    u32 extended_rate;
} FrameLimit;

typedef enum { TV_OUTPUT_1080P = 3, TV_OUTPUT_1440P = 4, TV_OUTPUT_4K = 5 } TvOutputSize;

typedef struct {
    const char* name;
    TvOutputSize size;
} TvOutput;

typedef struct {
    const char* name;
    u32 percent;
} Resolution;

typedef enum {
    DLSS_OFF = 0,
    DLSS_ULTRA_PERFORMANCE = 1024,
    DLSS_PERFORMANCE = 1025,
    DLSS_BALANCED = 1026,
    DLSS_QUALITY = 1027,
    DLSS_DLAA = 1030
} DlssMode;

typedef struct {
    const char* name;
    DlssMode mode;
} DlssProfile;

typedef enum { DLSS_PRESET_DEFAULT = 0, DLSS_PRESET_I = 9, DLSS_PRESET_J = 10, DLSS_PRESET_K = 11 } DlssPreset;

typedef struct {
    const char* name;
    DlssPreset preset;
} DlssModel;

HIDDEN const FrameLimit* matchFrameLimit(void);
HIDDEN const FrameLimit* sceneFrameLimit(void);
HIDDEN const TvOutput* selectedTvOutput(void);
HIDDEN const Resolution* selectedResolution(void);
HIDDEN const DlssProfile* selectedDlssProfile(void);
HIDDEN const DlssModel* selectedDlssModel(void);
HIDDEN int isFastScreenEnabled(void);
HIDDEN int isVrrEnabled(void);
HIDDEN int isFpsCounterEnabled(void);
HIDDEN const char* settingName(Setting setting);
HIDDEN const char* settingValue(Setting setting);
HIDDEN void changeSetting(Setting setting, int step);
