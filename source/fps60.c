// SPDX-License-Identifier: GPL-2.0-only
#include <stdint.h>

typedef uint8_t u8;
typedef uint32_t u32;
typedef uint64_t u64;

#define HIDDEN __attribute__((visibility("hidden")))
#define EXPORT __attribute__((visibility("default")))
#define NN(name) __asm__(name)

#define MAIN_QUERY_RETURN 0x30587D4
#define MAIN_BUILD_ID 0xC816F68
#define MAIN_SCENE_ACTIVE 0xDB8C270
#define MAIN_FRAME_RATES 0xDE29EA8
#define MAIN_PACER 0xE30EC50
#define MAIN_SIMULATION 0xEF5BCA8
#define MAIN_RESOLUTION 0xF03E8F8

#define RENDERER_DEVICE 0x23A8
#define RENDERER_NX 0x23B0
#define RENDERER_DISPLAY 0x2438
#define DEVICE_PRESENT_INTERVAL 0x64
#define DEVICE_PRESENT_INTERVAL_SETTING 0x90
#define NX_EXTENDED_RATE 0x40
#define NX_EXTENDED_ENABLE 0x5E
#define FRAME_RATES_SCENE 0x28
#define PACER_TARGET 0x10
#define SIMULATION_MAX_FPS 0x34
#define SIMULATION_FORCED_RATE 0x38
#define RESOLUTION_GPU_TARGET_MS 0x104

extern void gsSetSwapInterval(void* window, int interval) NN("_ZN2nn2gs3sdk31SetNativeWindowNextSwapIntervalEPvi");
extern u32 viQueryRefreshRate(u32* rate, u8* unknown, const void* display)
    NN("_ZN2nn2vi30QueryDisplayCurrentRefreshRateEPNS0_11RefreshRateEPbPKNS0_7DisplayE");

typedef struct {
    u64 original, forced;
    int active;
} Override;

HIDDEN __attribute__((aligned(16))) u8 moduleObject[0x400];

static const u8* renderer;
static const u8* main_base;
static Override simulation_rate, simulation_max_fps;
static Override present_interval, present_interval_setting, extended_enable, pacer_target, gpu_target;

static u32 floatBits(float number) {
    const union { float number; u32 bits; } value = {number};
    return value.bits;
}

static u64 doubleBits(double number) {
    const union { double number; u64 bits; } value = {number};
    return value.bits;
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

static int isPlaying(void) {
    const u8* base = __atomic_load_n(&main_base, __ATOMIC_ACQUIRE);
    return base && !*(const volatile u8*)(base + MAIN_SCENE_ACTIVE);
}

static void apply(Override* override, u8* at, u64 value, u32 size, int force) {
    if (!force && !override->active) return;
    u64 current = 0;
    for (u32 k = 0; k < size; k++) current |= (u64)at[k] << 8 * k;
    if (!override->active || current != override->forced) override->original = current;
    const u64 next = force ? value : override->original;
    override->forced = next;
    if (size == 8) *(volatile u64*)at = next;
    else if (size == 4) *(volatile u32*)at = (u32)next;
    else *(volatile u8*)at = (u8)next;
    override->active = force;
}

static void applySimulation(void) {
    u8* simulation = mainObject(MAIN_SIMULATION);
    if (!simulation) return;
    apply(&simulation_rate, simulation + SIMULATION_FORCED_RATE, 60, 4, 1);
    apply(&simulation_max_fps, simulation + SIMULATION_MAX_FPS, floatBits(60), 4, 1);
}

static void applyDisplay(int playing) {
    u8* device = rendererObject(RENDERER_DEVICE);
    u8* nx = rendererObject(RENDERER_NX);
    const u8* rates = mainObject(MAIN_FRAME_RATES);
    if (!device || !nx) return;
    apply(&present_interval, device + DEVICE_PRESENT_INTERVAL, 1, 4, playing);
    apply(&present_interval_setting, device + DEVICE_PRESENT_INTERVAL_SETTING, 1, 4, playing);
    apply(&extended_enable, nx + NX_EXTENDED_ENABLE, 0, 1, playing);
    if (!playing && rates) *(volatile u32*)(nx + NX_EXTENDED_RATE) = *(const volatile u32*)(rates + FRAME_RATES_SCENE);
}

static void applyFrameTime(int playing) {
    u8* pacer = mainObject(MAIN_PACER);
    u8* resolution = mainObject(MAIN_RESOLUTION);
    if (pacer) apply(&pacer_target, pacer + PACER_TARGET, doubleBits(60), 8, playing);
    if (resolution) apply(&gpu_target, resolution + RESOLUTION_GPU_TARGET_MS, floatBits(16), 4, playing);
}

EXPORT void updatePresentInterval(void** window, int interval)
    NN("_ZN2nn3wsi5ounce6native12NativeWindow21UpdatePresentIntervalEi");
void updatePresentInterval(void** window, int interval) {
    const int playing = isPlaying();
    if (__atomic_load_n(&main_base, __ATOMIC_ACQUIRE)) {
        applySimulation();
        applyDisplay(playing);
        applyFrameTime(playing);
    }
    gsSetSwapInterval(*window, playing ? 1 : interval);
}

HIDDEN u32 queryRefreshRate(u32* rate, const void* display, const u8* caller_x20, u64 return_address) {
    u8 unknown = 0;
    const u32 rc = viQueryRefreshRate(rate, &unknown, display);
    if (!rc && unknown) *rate = 0;
    if ((return_address & 0xFFF) != (MAIN_QUERY_RETURN & 0xFFF)) return rc;
    const u8* base = (const u8*)(return_address - MAIN_QUERY_RETURN);
    if (isSupportedVersion(base) && pointerAt(caller_x20, RENDERER_DISPLAY) == display) {
        __atomic_store_n(&renderer, caller_x20, __ATOMIC_RELEASE);
        __atomic_store_n(&main_base, base, __ATOMIC_RELEASE);
    }
    return rc;
}

HIDDEN void moduleInit(void) {}
