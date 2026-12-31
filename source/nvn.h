// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include "common.h"

#define NVN_RGBA8 0x25
#define NVN_RGBA16F 0x29
#define NVN_RGBX8_SRGB 0x37
#define NVN_RGBA8_SRGB 0x38
#define NVN_RGB10A2 0x3D
#define NVN_RGBX8 0x6D
#define NVN_RGBX16F 0x71
#define NVN_BGRX8 0x99
#define NVN_BGRA8 0x9A
#define NVN_BGRX8_SRGB 0x9B
#define NVN_BGRA8_SRGB 0x9C

#define NVN_DEVICE_DLSS 0x400
#define NVN_SCRATCH_SCALE_FACTOR 24
#define NVN_CPU_NO_ACCESS 0x1
#define NVN_CPU_UNCACHED 0x2
#define NVN_GPU_CACHED 0x20
#define NVN_ORIGIN_LOWER_LEFT 0
#define NVN_BARRIER_DRAWN_PICTURE 0x13

typedef struct {
    __attribute__((aligned(16))) u8 data[0x200];
} NvnObject;

typedef struct {
    int x, y, width, height;
} NvnRect;

typedef struct {
    int x, y, z, width, height, depth;
} NvnCopyRegion;

typedef void* (*NvnGetProcAddress)(const void* device, const char* name);

typedef struct {
    int (*WindowBuilderGetNumTextures)(const void* builder);
    const void* (*WindowBuilderGetTexture)(const void* builder, int index);
    int (*DeviceGetWindowOriginMode)(const void* device);
    void (*DeviceGetInteger)(const void* device, int name, int* value);
    void (*WindowGetCrop)(const void* window, NvnRect* crop);
    int (*TextureGetWidth)(const void* texture);
    int (*TextureGetHeight)(const void* texture);
    int (*TextureGetFormat)(const void* texture);
    void (*MemoryPoolBuilderSetDevice)(NvnObject* builder, void* device);
    void (*MemoryPoolBuilderSetDefaults)(NvnObject* builder);
    void (*MemoryPoolBuilderSetFlags)(NvnObject* builder, int flags);
    void (*MemoryPoolBuilderSetStorage)(NvnObject* builder, void* memory, u64 size);
    u8 (*MemoryPoolInitialize)(NvnObject* pool, const NvnObject* builder);
    u64 (*MemoryPoolGetBufferAddress)(const NvnObject* pool);
    u8 (*CommandBufferInitialize)(NvnObject* commands, void* device);
    void (*CommandBufferAddCommandMemory)(NvnObject* commands, const NvnObject* pool, s64 offset, u64 size);
    void (*CommandBufferAddControlMemory)(NvnObject* commands, void* memory, u64 size);
    void (*CommandBufferBeginRecording)(NvnObject* commands);
    void (*CommandBufferBarrier)(void* commands, int barrier);
    void (*CommandBufferSetShaderScratchMemory)(void* commands, const NvnObject* pool, s64 offset, u64 size);
    void (*CommandBufferCopyBufferToTexture)(NvnObject* commands, u64 source, const void* texture, const void* view,
                                             const NvnCopyRegion* region, int flags);
    u64 (*CommandBufferEndRecording)(NvnObject* commands);
    void (*QueueSubmitCommands)(void* queue, int count, const u64* handles);
    void (*DlssNetworkBuilderSetPreset)(void* builder, int preset);
} NvnFunctions;

HIDDEN int loadNvn(NvnFunctions* nvn, const void* device, NvnGetProcAddress getProcAddress);
HIDDEN int initializeNvnPool(const NvnFunctions* nvn, NvnObject* pool, void* device, int flags, void* memory, u64 size);
