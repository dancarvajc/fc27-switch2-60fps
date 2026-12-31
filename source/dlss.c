// SPDX-License-Identifier: GPL-2.0-only
#include "dlss.h"

#include "settings.h"

#define MAIN_GAME_RENDERER 0xDEF5148
#define MAIN_LISTENER_METHODS 0xCE31448
#define GAME_RENDERER_LISTENER 0x148
#define GAME_RENDERER_REFRESH 0x180
#define WORLD_TEMPORAL_UPSAMPLE_MODE 0xCC
#define WORLD_FRAME_SYNTHESIS_MODE 0x1C0
#define FRAME_SYNTHESIS_TEMPORAL_UPSAMPLE 2
#define DEVICE_OPTIONS_SIGNATURE 0x444E564E
#define DEVICE_OPTIONS_SIZE 0xB0
#define DEVICE_OPTIONS_ENABLE_DLSS 0xAD
#define MODE_PRESET_SHIFT 16
#define DEVICE_WEIGHTS_MEMORY 0x1E28
#define WEIGHTS_MEMORY_FREE 0xB00020
#define NEW_WEIGHTS_SIZE 0x1008000

typedef struct {
    void (*apply)(void* listener, u8* world_settings);
    u8 (*isChanged)(const void* listener);
} ListenerMethods;

typedef struct {
    u8* start;
    u64 size;
} FreeMemory;

static ListenerMethods game, replacement;
static int is_available, running_preset;
static u32 applied_mode, passes;
static __attribute__((aligned(0x1000))) u8 new_weights[NEW_WEIGHTS_SIZE];
static FreeMemory spare = {new_weights, NEW_WEIGHTS_SIZE};

// The engine ignores the upper half of the mode, but makes DLSS again when any bit changes.
static u32 selectedMode(void) {
    const u32 mode = selectedDlssProfile()->mode;
    return mode == DLSS_OFF ? DLSS_OFF : mode | (u32)selectedDlssModel()->preset << MODE_PRESET_SHIFT;
}

static void applyWorldSettings(void* listener, u8* world_settings) {
    const u32 mode = selectedMode();
    game.apply(listener, world_settings);
    if (mode != DLSS_OFF) {
        *(volatile u32*)(world_settings + WORLD_TEMPORAL_UPSAMPLE_MODE) = mode;
        *(volatile u32*)(world_settings + WORLD_FRAME_SYNTHESIS_MODE) = FRAME_SYNTHESIS_TEMPORAL_UPSAMPLE;
    }
    __atomic_store_n(&applied_mode, mode, __ATOMIC_RELAXED);
}

static void replaceMethods(const ListenerMethods** listener, const ListenerMethods* original) {
    if (*listener != original) return;
    game = *original;
    replacement = (ListenerMethods){applyWorldSettings, original->isChanged};
    __atomic_store_n(listener, &replacement, __ATOMIC_RELEASE);
}

int isDlssAvailable(void) { return __atomic_load_n(&is_available, __ATOMIC_RELAXED); }

int isDlssEnabled(void) { return isDlssAvailable() && selectedDlssProfile()->mode != DLSS_OFF; }

// The engine keeps its own device options right before the NVN device and only offers DLSS if they allow it.
void allowDlss(u8* device) {
    u8* options = device - DEVICE_OPTIONS_SIZE;
    if (*(const u32*)options != DEVICE_OPTIONS_SIGNATURE || *(const u16*)(options + 6) != DEVICE_OPTIONS_SIZE) return;
    options[DEVICE_OPTIONS_ENABLE_DLSS] = 1;
    __atomic_store_n(&is_available, 1, __ATOMIC_RELAXED);
}

void updateDlss(const u8* main_base) {
    u8* renderer = *(u8* const volatile*)(main_base + MAIN_GAME_RENDERER);
    if (!renderer || !isDlssAvailable()) return;
    if (isDlssEnabled())
        replaceMethods((const ListenerMethods**)(renderer + GAME_RENDERER_LISTENER),
                       (const ListenerMethods*)(main_base + MAIN_LISTENER_METHODS));
    if (__atomic_load_n(&applied_mode, __ATOMIC_RELAXED) != selectedMode())
        *(volatile u8*)(renderer + GAME_RENDERER_REFRESH) = 1;
}

int appliedDlssPreset(void) { return (int)(__atomic_load_n(&applied_mode, __ATOMIC_RELAXED) >> MODE_PRESET_SHIFT); }

int runningDlssPreset(void) { return __atomic_load_n(&running_preset, __ATOMIC_RELAXED); }

void setRunningDlssPreset(int preset) { __atomic_store_n(&running_preset, preset, __ATOMIC_RELAXED); }

// The SDK keeps the weights of every model it has used, and its memory is too small for the old and the new ones.
void swapWeightsMemory(u8* device) {
    FreeMemory* current = (FreeMemory*)(*(u8**)(device + DEVICE_WEIGHTS_MEMORY) + WEIGHTS_MEMORY_FREE);
    const FreeMemory previous = *current;
    *current = spare;
    spare = previous;
}

void countDlssPass(void) { __atomic_fetch_add(&passes, 1, __ATOMIC_RELAXED); }

u32 takeDlssPasses(void) { return __atomic_exchange_n(&passes, 0, __ATOMIC_RELAXED); }
