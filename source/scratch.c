// SPDX-License-Identifier: GPL-2.0-only
#include "scratch.h"

#define WARP_COUNT 384
#define WARP_SCRATCH_SIZE 0xC800
#define SCRATCH_SIZE (WARP_COUNT * WARP_SCRATCH_SIZE)

static NvnObject pool;
static void* pool_device;
static u64 game_scratch_size;
static __attribute__((aligned(0x1000))) u8 scratch[SCRATCH_SIZE];

static int isScratchBigEnough(const NvnFunctions* nvn, const void* device) {
    int warp_count = 0;
    nvn->DeviceGetInteger(device, NVN_SCRATCH_SCALE_FACTOR, &warp_count);
    return warp_count > 0 && warp_count <= WARP_COUNT;
}

int prepareScratchMemory(const NvnFunctions* nvn, void* device) {
    if (pool_device && pool_device == device) return 1;
    if (!isScratchBigEnough(nvn, device)) return 0;
    if (!initializeNvnPool(nvn, &pool, device, NVN_CPU_NO_ACCESS | NVN_GPU_CACHED, scratch, SCRATCH_SIZE)) return 0;
    __atomic_store_n(&pool_device, device, __ATOMIC_RELEASE);
    return 1;
}

void rememberGameScratchMemory(u64 size) {
    if (size > __atomic_load_n(&game_scratch_size, __ATOMIC_RELAXED))
        __atomic_store_n(&game_scratch_size, size, __ATOMIC_RELAXED);
}

// The game only reserves scratch memory for its own shaders, and the new models use more. The queue keeps the last
// memory it was given, so the shaders that come after DLSS use this one too and it cannot be smaller than the game's.
void giveScratchMemory(const NvnFunctions* nvn, void* commands) {
    if (!__atomic_load_n(&pool_device, __ATOMIC_ACQUIRE)) return;
    if (__atomic_load_n(&game_scratch_size, __ATOMIC_RELAXED) > SCRATCH_SIZE) return;
    nvn->CommandBufferBarrier(commands, NVN_BARRIER_DRAWN_PICTURE);
    nvn->CommandBufferSetShaderScratchMemory(commands, &pool, 0, SCRATCH_SIZE);
}
