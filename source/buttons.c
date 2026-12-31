// SPDX-License-Identifier: GPL-2.0-only
#include "buttons.h"

#define PAD_CONNECTED 1
#define PAD_HANDHELD 0x20
#define PLAYER_COUNT 8
#define MAX_AGE_FRAMES 30

typedef struct {
    s64 sample;
    u64 buttons;
    int sticks[4];
    u32 attributes;
} PadState;

typedef struct {
    u64 buttons;
    u32 frame;
} HeldButtons;

typedef enum { PAD_FULL_KEY, PAD_HANDHELD_MODE, PAD_JOY_DUAL, PAD_JOY_LEFT, PAD_JOY_RIGHT, PAD_KIND_COUNT } PadKind;
typedef u32 (*ReadStates)(int* count, PadState* states, int size, const u32* id);

static HeldButtons held[PAD_KIND_COUNT][PLAYER_COUNT + 1];
static u32 current_frame;
static int is_hidden;

static void remember(PadKind kind, u32 id, const PadState* newest) {
    const u32 player = id == PAD_HANDHELD ? PLAYER_COUNT : id;
    if (player > PLAYER_COUNT) return;
    HeldButtons* pad = &held[kind][player];
    __atomic_store_n(&pad->buttons, newest->attributes & PAD_CONNECTED ? newest->buttons : 0, __ATOMIC_RELAXED);
    __atomic_store_n(&pad->frame, __atomic_load_n(&current_frame, __ATOMIC_RELAXED), __ATOMIC_RELAXED);
}

static int readStates(ReadStates read, PadKind kind, PadState* states, int size, const u32* id) {
    int count = 0;
    if (size <= 0) return 0;
    states[0].attributes = 0;
    if (read(&count, states, size, id)) return 0;
    remember(kind, *id, states);
    if (!__atomic_load_n(&is_hidden, __ATOMIC_RELAXED)) return count;
    for (int k = 0; k < count; k++) {
        states[k].buttons = 0;
        for (u32 axis = 0; axis < COUNT_OF(states[k].sticks); axis++) states[k].sticks[axis] = 0;
    }
    return count;
}

#define REPLACE_READER(kind, sdk_reader, reader, state)                               \
    extern u32 sdk_reader(int* count, PadState* states, int size, const u32* id)       \
        NN("_ZN2nn3hid6detail13GetNpadStatesEPiPNS0_" state "EiRKj");                  \
    EXPORT int reader(PadState* states, int size, const u32* id)                       \
        NN("_ZN2nn3hid13GetNpadStatesEPNS0_" state "EiRKj");                           \
    int reader(PadState* states, int size, const u32* id) { return readStates(sdk_reader, kind, states, size, id); }

REPLACE_READER(PAD_FULL_KEY, sdkFullKeyStates, fullKeyStates, "16NpadFullKeyState")
REPLACE_READER(PAD_HANDHELD_MODE, sdkHandheldStates, handheldStates, "17NpadHandheldState")
REPLACE_READER(PAD_JOY_DUAL, sdkJoyDualStates, joyDualStates, "16NpadJoyDualState")
REPLACE_READER(PAD_JOY_LEFT, sdkJoyLeftStates, joyLeftStates, "16NpadJoyLeftState")
REPLACE_READER(PAD_JOY_RIGHT, sdkJoyRightStates, joyRightStates, "17NpadJoyRightState")

EXPORT void joyDualState(PadState* state, const u32* id) NN("_ZN2nn3hid12GetNpadStateEPNS0_16NpadJoyDualStateERKj");
void joyDualState(PadState* state, const u32* id) { readStates(sdkJoyDualStates, PAD_JOY_DUAL, state, 1, id); }

u64 readButtons(void) {
    const u32 frame = __atomic_add_fetch(&current_frame, 1, __ATOMIC_RELAXED);
    u64 buttons = 0;
    for (u32 kind = 0; kind < PAD_KIND_COUNT; kind++)
        for (u32 player = 0; player <= PLAYER_COUNT; player++) {
            const HeldButtons* pad = &held[kind][player];
            if (frame - __atomic_load_n(&pad->frame, __ATOMIC_RELAXED) <= MAX_AGE_FRAMES)
                buttons |= __atomic_load_n(&pad->buttons, __ATOMIC_RELAXED);
        }
    return buttons;
}

void hideButtonsFromGame(int hide) { __atomic_store_n(&is_hidden, hide, __ATOMIC_RELAXED); }
