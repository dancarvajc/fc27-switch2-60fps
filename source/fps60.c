// SPDX-License-Identifier: GPL-2.0-only
#include "fps60.h"

#include "dlss.h"
#include "settings.h"

#define MAIN_QUERY_RETURN 0x30587D4
#define MAIN_BUILD_ID 0xC816F68
#define MAIN_SCENE_ACTIVE 0xDB8C270
#define MAIN_SCALE_LIMITS 0xE2B78D0
#define MAIN_PACER 0xE30EC50
#define MAIN_SIMULATION 0xEF5BCA8
#define MAIN_WORLD_VIEW 0xF03E678
#define MAIN_RESOLUTION 0xF03E8F8

#define RENDERER_SCREENS 0x1170
#define RENDERER_DEVICE 0x23A8
#define RENDERER_NX 0x23B0
#define RENDERER_DISPLAY 0x2438
#define SCREEN_OUTPUT 0x50
#define OUTPUT_WIDTH 0x48
#define OUTPUT_HEIGHT 0x4C
#define DEVICE_PRESENT_INTERVAL 0x64
#define DEVICE_PRESENT_INTERVAL_SETTING 0x90
#define DEVICE_REFRESH_RATE 0xB0
#define DEVICE_DISABLE_VRR 0x102
#define NX_TV_OUTPUT 0x34
#define NX_EXTENDED_RATE 0x40
#define NX_EXTENDED_ENABLE 0x5E
#define PACER_TARGET 0x10
#define WORLD_VIEW_RENDER_SIZE 0x1430
#define WORLD_VIEW_UPSCALED_SIZE 0x1448
#define SIMULATION_MAX_FPS 0x34
#define SIMULATION_FORCED_RATE 0x38
#define RESOLUTION_GPU_TARGET_MS 0x104
#define SCALE_DOCKED_MIN 0x4C
#define SCALE_HANDHELD_MAX 0x60
#define SCALE_DOCKED_MAX 0xA4
#define SCALE_HANDHELD_MIN 0xE0
#define SCALE_RANGE 0.02f
#define DLSS_SCALE_RANGE 0.0005f
#define OPERATION_MODE_DOCKED 1
#define GPU_MS_AT_60_HZ 16

extern void gsSetSwapInterval(void* window, int interval) NN("_ZN2nn2gs3sdk31SetNativeWindowNextSwapIntervalEPvi");
extern u8 oeGetOperationMode(void) NN("_ZN2nn2oe16GetOperationModeEv");
extern u32 viQueryRefreshRate(u32* rate, u8* unknown, const void* display)
    NN("_ZN2nn2vi30QueryDisplayCurrentRefreshRateEPNS0_11RefreshRateEPbPKNS0_7DisplayE");

typedef struct {
    u32 original, forced;
    int active;
} Override;

typedef struct {
    Override highest, lowest;
} ScaleOverride;

HIDDEN __attribute__((aligned(16))) u8 moduleObject[0x400];

static const u8* renderer;
static const u8* main_base;
static Override display_rate, tv_output;
static ScaleOverride handheld_scale, docked_scale;
static u32 refresh_rate;

static u32 floatBits(float number) {
    const union { float number; u32 bits; } value = {number};
    return value.bits;
}

static float floatFrom(u32 bits) {
    const union { u32 bits; float number; } value = {bits};
    return value.number;
}

static u8* pointerAt(const u8* base, u32 offset) { return base ? *(u8* const volatile*)(base + offset) : 0; }

static u8* mainObject(u32 offset) { return pointerAt(__atomic_load_n(&main_base, __ATOMIC_ACQUIRE), offset); }

static u8* rendererObject(u32 offset) { return pointerAt(__atomic_load_n(&renderer, __ATOMIC_ACQUIRE), offset); }

static int isSupportedVersion(const u8* base) {
    static const u8 BuildId[] = {0x59, 0xF0, 0xC9, 0x69, 0xE2, 0xD7, 0x3B, 0x5A, 0xFD, 0xB8,
                                 0x99, 0xD5, 0xD4, 0xB7, 0x78, 0x9D, 0x49, 0x0B, 0xDD, 0x24};
    for (u32 k = 0; k < sizeof(BuildId); k++)
        if (base[MAIN_BUILD_ID + k] != BuildId[k]) return 0;
    return 1;
}

static const FrameLimit* currentFrameLimit(void) {
    const u8* base = __atomic_load_n(&main_base, __ATOMIC_ACQUIRE);
    return *(const volatile u8*)(base + MAIN_SCENE_ACTIVE) ? sceneFrameLimit() : matchFrameLimit();
}

static void write(u8* at, u32 value) { *(volatile u32*)at = value; }

static void apply(Override* override, u8* at, u32 value, int force) {
    if (!force && !override->active) return;
    const u32 current = *(const volatile u32*)at;
    if (!override->active || current != override->forced) override->original = current;
    override->forced = force ? value : override->original;
    write(at, override->forced);
    override->active = force;
}

static void applySimulation(const FrameLimit* limit) {
    u8* simulation = mainObject(MAIN_SIMULATION);
    if (!simulation) return;
    write(simulation + SIMULATION_FORCED_RATE, 60);
    write(simulation + SIMULATION_MAX_FPS, floatBits(limit->fps > 60 ? (float)limit->fps : 60));
}

static void applyDisplay(const FrameLimit* limit) {
    u8* device = rendererObject(RENDERER_DEVICE);
    u8* nx = rendererObject(RENDERER_NX);
    if (!device || !nx) return;
    apply(&display_rate, device + DEVICE_REFRESH_RATE, floatBits(120), isFastScreenEnabled());
    *(volatile u8*)(device + DEVICE_DISABLE_VRR) = !isVrrEnabled();
    apply(&tv_output, nx + NX_TV_OUTPUT, selectedTvOutput()->size, selectedTvOutput()->size != TV_OUTPUT_1080P);
    write(device + DEVICE_PRESENT_INTERVAL, limit->interval);
    write(device + DEVICE_PRESENT_INTERVAL_SETTING, limit->interval);
    // The normal interval counts sixtieths of a second on any screen. Only the extended one gives other frame rates.
    *(volatile u8*)(nx + NX_EXTENDED_ENABLE) = limit->extended_rate != 0;
    if (limit->extended_rate) write(nx + NX_EXTENDED_RATE, limit->extended_rate);
}

static void applyFrameTime(const FrameLimit* limit) {
    u8* pacer = mainObject(MAIN_PACER);
    u8* resolution = mainObject(MAIN_RESOLUTION);
    if (pacer) *(volatile double*)(pacer + PACER_TARGET) = limit->fps;
    const float gpu_ms = limit->gpu_ms < GPU_MS_AT_60_HZ && !isFastScreenEnabled() ? GPU_MS_AT_60_HZ : limit->gpu_ms;
    if (resolution) write(resolution + RESOLUTION_GPU_TARGET_MS, floatBits(gpu_ms));
}

static float originalScale(const ScaleOverride* scale, const u8* highest) {
    const float original = floatFrom(scale->highest.active ? scale->highest.original : *(const volatile u32*)highest);
    return original > 0 ? original : 1;
}

static float fixedScale(const ScaleOverride* scale, const u8* highest) {
    return originalScale(scale, highest) * (float)selectedResolution()->percent / 100;
}

static void applyScale(ScaleOverride* scale, u8* highest, u8* lowest) {
    const int is_dlss = isDlssEnabled(), is_fixed = is_dlss || selectedResolution()->percent != 0;
    const float target = is_dlss ? originalScale(scale, highest) : fixedScale(scale, highest);
    // With equal limits the engine shuts dynamic resolution down. A narrow range only makes it choose new sizes.
    // DLSS writes no picture if the game draws less than its profile asks for, so its range only leaves one size.
    const float range = is_dlss ? DLSS_SCALE_RANGE : SCALE_RANGE;
    apply(&scale->highest, highest, floatBits(target), is_fixed);
    apply(&scale->lowest, lowest, floatBits(target - range), is_fixed);
}

static void applyResolution(void) {
    u8* limits = mainObject(MAIN_SCALE_LIMITS);
    if (!limits) return;
    applyScale(&handheld_scale, limits + SCALE_HANDHELD_MAX, limits + SCALE_HANDHELD_MIN);
    applyScale(&docked_scale, limits + SCALE_DOCKED_MAX, limits + SCALE_DOCKED_MIN);
}

static u32 scaledLikeTheEngine(const u8* length, float scale) {
    return ((u32)((float)*(const volatile u32*)length * scale + 0.5f) + 3) & ~3u;
}

static Size worldViewSize(u32 offset) {
    const u8* view = mainObject(MAIN_WORLD_VIEW);
    if (!view) return (Size){0};
    return (Size){*(const volatile u32*)(view + offset), *(const volatile u32*)(view + offset + 4)};
}

int isGameSupported(void) { return __atomic_load_n(&main_base, __ATOMIC_ACQUIRE) != 0; }

u32 displayRefreshRate(void) { return __atomic_load_n(&refresh_rate, __ATOMIC_RELAXED); }

Size fixedRenderSize(void) {
    const u8* limits = mainObject(MAIN_SCALE_LIMITS);
    const u8* output = pointerAt(rendererObject(RENDERER_SCREENS), SCREEN_OUTPUT);
    if (!limits || !output) return (Size){0};
    const float scale = oeGetOperationMode() == OPERATION_MODE_DOCKED ? fixedScale(&docked_scale, limits + SCALE_DOCKED_MAX)
                                                                     : fixedScale(&handheld_scale, limits + SCALE_HANDHELD_MAX);
    return (Size){scaledLikeTheEngine(output + OUTPUT_WIDTH, scale), scaledLikeTheEngine(output + OUTPUT_HEIGHT, scale)};
}

Size currentRenderSize(void) { return worldViewSize(WORLD_VIEW_RENDER_SIZE); }

Size currentUpscaledSize(void) { return worldViewSize(WORLD_VIEW_UPSCALED_SIZE); }

EXPORT void updatePresentInterval(void** window, int interval)
    NN("_ZN2nn3wsi5ounce6native12NativeWindow21UpdatePresentIntervalEi");
void updatePresentInterval(void** window, int interval) {
    if (isGameSupported()) {
        const FrameLimit* limit = currentFrameLimit();
        applySimulation(limit);
        applyDisplay(limit);
        applyFrameTime(limit);
        applyResolution();
        updateDlss(__atomic_load_n(&main_base, __ATOMIC_ACQUIRE));
        interval = (int)limit->interval;
    }
    gsSetSwapInterval(*window, interval);
}

HIDDEN u32 queryRefreshRate(u32* rate, const void* display, const u8* caller_x20, u64 return_address) {
    u8 unknown = 0;
    const u32 rc = viQueryRefreshRate(rate, &unknown, display);
    if (!rc && unknown) *rate = 0;
    if ((return_address & 0xFFF) != (MAIN_QUERY_RETURN & 0xFFF)) return rc;
    const u8* base = (const u8*)(return_address - MAIN_QUERY_RETURN);
    if (isSupportedVersion(base) && pointerAt(caller_x20, RENDERER_DISPLAY) == display) {
        if (!rc) __atomic_store_n(&refresh_rate, *rate, __ATOMIC_RELAXED);
        __atomic_store_n(&renderer, caller_x20, __ATOMIC_RELEASE);
        __atomic_store_n(&main_base, base, __ATOMIC_RELEASE);
    }
    return rc;
}

HIDDEN void moduleInit(void) {}
