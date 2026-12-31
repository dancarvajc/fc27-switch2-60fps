// SPDX-License-Identifier: GPL-2.0-only
#include "nvn.h"

int loadNvn(NvnFunctions* nvn, const void* device, NvnGetProcAddress getProcAddress) {
#define LOAD(function)                                                          \
    if (!(nvn->function = __extension__(__typeof__(nvn->function))              \
              getProcAddress(device, "nvn" #function))) return 0;
    LOAD(WindowBuilderGetNumTextures)
    LOAD(WindowBuilderGetTexture)
    LOAD(DeviceGetWindowOriginMode)
    LOAD(DeviceGetInteger)
    LOAD(WindowGetCrop)
    LOAD(TextureGetWidth)
    LOAD(TextureGetHeight)
    LOAD(TextureGetFormat)
    LOAD(MemoryPoolBuilderSetDevice)
    LOAD(MemoryPoolBuilderSetDefaults)
    LOAD(MemoryPoolBuilderSetFlags)
    LOAD(MemoryPoolBuilderSetStorage)
    LOAD(MemoryPoolInitialize)
    LOAD(MemoryPoolGetBufferAddress)
    LOAD(CommandBufferInitialize)
    LOAD(CommandBufferAddCommandMemory)
    LOAD(CommandBufferAddControlMemory)
    LOAD(CommandBufferBeginRecording)
    LOAD(CommandBufferBarrier)
    LOAD(CommandBufferSetShaderScratchMemory)
    LOAD(CommandBufferCopyBufferToTexture)
    LOAD(CommandBufferEndRecording)
    LOAD(QueueSubmitCommands)
    LOAD(DlssNetworkBuilderSetPreset)
#undef LOAD
    return 1;
}

int initializeNvnPool(const NvnFunctions* nvn, NvnObject* pool, void* device, int flags, void* memory, u64 size) {
    NvnObject builder;
    nvn->MemoryPoolBuilderSetDevice(&builder, device);
    nvn->MemoryPoolBuilderSetDefaults(&builder);
    nvn->MemoryPoolBuilderSetFlags(&builder, flags);
    nvn->MemoryPoolBuilderSetStorage(&builder, memory, size);
    return nvn->MemoryPoolInitialize(pool, &builder);
}
