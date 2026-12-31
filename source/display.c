// SPDX-License-Identifier: GPL-2.0-only
#include "dlss.h"
#include "fps60.h"
#include "menu.h"
#include "nvn.h"
#include "painter.h"
#include "scratch.h"
#include "settings.h"

#define PAGE_SIZE 0x1000
#define MAX_TEXTURES 8
#define MAX_SCALE 3
#define LINES_PER_SCALE 360
#define RECORDING_COUNT 4
#define COMMAND_SIZE 0x2000
#define CONTROL_SIZE 0x1000
#define IMAGE_COUNT 2
#define IMAGE_PIXELS (PANEL_COLUMNS * FONT_SIZE * MAX_SCALE * PANEL_ROWS * PANEL_LINE_HEIGHT * MAX_SCALE)
#define IMAGE_SIZE ((IMAGE_PIXELS * 4 + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1))
#define FRAMES_PER_IMAGE 4

typedef struct {
    u8 commands[RECORDING_COUNT][COMMAND_SIZE];
    u8 images[IMAGE_COUNT][IMAGE_SIZE];
} GpuMemory;

typedef struct {
    NvnGetProcAddress getProcAddress;
    void (*setDeviceFlags)(void* builder, int flags);
    u8 (*initializeDevice)(void* device, void* builder);
    void (*setScratchMemory)(void* commands, const void* pool, s64 offset, u64 size);
    void (*evaluateDlss)(void* commands, const void* network, const void* parameters);
    void (*getDlssSizes)(const void* builder, int* best_width, int* best_height, int* lowest_width, int* lowest_height,
                         int* highest_width, int* highest_height, float* sharpness);
    u8 (*initializeDlss)(void* network, void* builder);
    void (*setMotionScale)(void* parameters, float x, float y);
    void (*setBuilderDevice)(void* builder, void* device);
    u8 (*initializeWindow)(void* window, const void* builder);
    void (*presentTexture)(void* queue, void* window, int index);
} GameNvn;

extern void* sdkBootstrapLoader(const char* name) NN("nvnBootstrapLoaderInternal");
extern int strcmp(const char* a, const char* b);

static GameNvn game;
static NvnFunctions nvn;
static int device_flags;
static void *window_device, *ready_device;
static const void* textures[MAX_TEXTURES];
static int texture_count;
static NvnObject pool, command_buffer;
static u64 pool_address;
static Picture painted;
static int painted_width, painted_height, is_painted_at_right;
static u32 painted_revision, painted_image, painted_frame, frame;
static __attribute__((aligned(PAGE_SIZE))) GpuMemory memory;
static __attribute__((aligned(16))) u8 control_memory[RECORDING_COUNT][CONTROL_SIZE];

static int prepareDevice(void) {
    if (ready_device && ready_device == window_device) return 1;
    if (!initializeNvnPool(&nvn, &pool, window_device, NVN_CPU_UNCACHED | NVN_GPU_CACHED, &memory, sizeof(memory)))
        return 0;
    if (!nvn.CommandBufferInitialize(&command_buffer, window_device)) return 0;
    pool_address = nvn.MemoryPoolGetBufferAddress(&pool);
    painted = (Picture){0};
    ready_device = window_device;
    return 1;
}

static NvnRect visibleArea(const void* window, const void* texture) {
    NvnRect area = {0};
    nvn.WindowGetCrop(window, &area);
    if (area.width <= 0 || area.height <= 0)
        area = (NvnRect){0, 0, nvn.TextureGetWidth(texture), nvn.TextureGetHeight(texture)};
    return area;
}

static int chooseScale(int height, u32 pixel_size) {
    const int highest = pixel_size == 8 ? MAX_SCALE - 1 : MAX_SCALE, scale = height / LINES_PER_SCALE;
    return scale < 1 ? 1 : scale > highest ? highest : scale;
}

static int isPainted(const Picture* wanted) {
    return painted.format == wanted->format && painted.scale == wanted->scale &&
           painted.is_upside_down == wanted->is_upside_down;
}

static void paint(const Panel* panel, const Picture* wanted) {
    const int is_gpu_done = !painted.format || frame - painted_frame >= FRAMES_PER_IMAGE;
    if ((isPainted(wanted) && painted_revision == panel->revision) || !is_gpu_done) return;
    painted_image = (painted_image + 1) % IMAGE_COUNT;
    paintPanel(panel, wanted, memory.images[painted_image]);
    painted = *wanted;
    painted_width = (int)panel->columns * FONT_SIZE * wanted->scale;
    painted_height = (int)panel->rows * PANEL_LINE_HEIGHT * wanted->scale;
    is_painted_at_right = panel->is_at_right;
    painted_revision = panel->revision;
    painted_frame = frame;
}

static void copyToPicture(void* queue, const void* texture, NvnRect area) {
    const u32 recording = frame % RECORDING_COUNT;
    const int margin = area.width / 24, top = area.height / 14;
    const int left = is_painted_at_right ? area.width - margin - painted_width : margin;
    const int bottom = area.height - top - painted_height;
    const NvnCopyRegion region = {
        area.x + left, area.y + (painted.is_upside_down ? bottom : top), 0, painted_width, painted_height, 1};
    const u64 image = pool_address + (u64)(memory.images[painted_image] - (u8*)&memory);
    nvn.CommandBufferAddCommandMemory(&command_buffer, &pool, memory.commands[recording] - (u8*)&memory, COMMAND_SIZE);
    nvn.CommandBufferAddControlMemory(&command_buffer, control_memory[recording], CONTROL_SIZE);
    nvn.CommandBufferBeginRecording(&command_buffer);
    nvn.CommandBufferBarrier(&command_buffer, NVN_BARRIER_DRAWN_PICTURE);
    nvn.CommandBufferCopyBufferToTexture(&command_buffer, image, texture, 0, &region, 0);
    nvn.CommandBufferBarrier(&command_buffer, NVN_BARRIER_DRAWN_PICTURE);
    const u64 commands = nvn.CommandBufferEndRecording(&command_buffer);
    nvn.QueueSubmitCommands(queue, 1, &commands);
}

static int drawPanel(void* queue, const void* window, int index, const Panel* panel) {
    if (index < 0 || index >= texture_count || !prepareDevice()) return 0;
    const void* texture = textures[index];
    const NvnRect area = visibleArea(window, texture);
    const int format = nvn.TextureGetFormat(texture);
    const u32 pixel_size = pixelSize(format);
    if (!pixel_size) return 0;
    const Picture wanted = {format, chooseScale(area.height, pixel_size),
                            nvn.DeviceGetWindowOriginMode(window_device) == NVN_ORIGIN_LOWER_LEFT};
    frame++;
    paint(panel, &wanted);
    if (isPainted(&wanted)) copyToPicture(queue, texture, area);
    return 1;
}

static void setDeviceFlags(void* builder, int flags) {
    device_flags = flags;
    game.setDeviceFlags(builder, flags);
}

static u8 initializeDevice(void* device, void* builder) {
    game.setDeviceFlags(builder, device_flags | NVN_DEVICE_DLSS);
    if (game.initializeDevice(device, builder)) {
        allowDlss(device);
        return 1;
    }
    game.setDeviceFlags(builder, device_flags);
    return game.initializeDevice(device, builder);
}

static void setScratchMemory(void* commands, const void* game_pool, s64 offset, u64 size) {
    rememberGameScratchMemory(size);
    game.setScratchMemory(commands, game_pool, offset, size);
}

static void evaluateDlss(void* commands, const void* network, const void* parameters) {
    countDlssPass();
    giveScratchMemory(&nvn, commands);
    game.evaluateDlss(commands, network, parameters);
}

// The game draws DLAA at the average of the best and the highest size, so it would never use the whole resolution.
static void getDlssSizes(const void* builder, int* best_width, int* best_height, int* lowest_width, int* lowest_height,
                         int* highest_width, int* highest_height, float* sharpness) {
    game.getDlssSizes(builder, best_width, best_height, lowest_width, lowest_height, highest_width, highest_height,
                      sharpness);
    if (selectedDlssProfile()->mode != DLSS_DLAA) return;
    *best_width = *highest_width;
    *best_height = *highest_height;
}

static int initializeNewModel(void* network, void* builder, int preset) {
    if (!prepareScratchMemory(&nvn, window_device)) return 0;
    nvn.DlssNetworkBuilderSetPreset(builder, preset);
    swapWeightsMemory(window_device);
    const int is_ready = game.initializeDlss(network, builder);
    swapWeightsMemory(window_device);
    if (!is_ready) nvn.DlssNetworkBuilderSetPreset(builder, DLSS_PRESET_DEFAULT);
    return is_ready;
}

// The game never checks the result, and it would stop as soon as it used a network that failed.
static u8 initializeDlss(void* network, void* builder) {
    const int preset = appliedDlssPreset();
    const int is_new = preset != DLSS_PRESET_DEFAULT && initializeNewModel(network, builder, preset);
    setRunningDlssPreset(is_new ? preset : DLSS_PRESET_DEFAULT);
    return is_new || game.initializeDlss(network, builder);
}

// The game sets the right scale and then replaces it with 1, so DLSS would believe that nothing moves.
static void setMotionScale(void* parameters, float x, float y) {
    if (x != 1 || y != 1) game.setMotionScale(parameters, x, y);
}

static void setBuilderDevice(void* builder, void* device) {
    window_device = device;
    game.setBuilderDevice(builder, device);
}

static void rememberTextures(const void* builder) {
    texture_count = 0;
    if (!window_device || !loadNvn(&nvn, window_device, game.getProcAddress)) return;
    const int count = nvn.WindowBuilderGetNumTextures(builder);
    texture_count = count < MAX_TEXTURES ? count : MAX_TEXTURES;
    for (int k = 0; k < texture_count; k++) textures[k] = nvn.WindowBuilderGetTexture(builder, k);
}

// The game writes the textures straight into the builder, without calling nvnWindowBuilderSetTextures.
static u8 initializeWindow(void* window, const void* builder) {
    rememberTextures(builder);
    return game.initializeWindow(window, builder);
}

static void presentTexture(void* queue, void* window, int index) {
    if (isGameSupported()) {
        const Panel* panel = updateMenu();
        if (panel && !drawPanel(queue, window, index, panel)) closeMenu();
    }
    game.presentTexture(queue, window, index);
}

static void* getProcAddress(const void* device, const char* name);

static void* replaceFunction(const char* name, void* function) {
#define REPLACE(nvn_name, replacement)                                           \
    if (function && !strcmp(name, nvn_name)) {                                   \
        game.replacement = __extension__(__typeof__(game.replacement))function;  \
        return __extension__(void*)replacement;                                  \
    }
    REPLACE("nvnDeviceGetProcAddress", getProcAddress)
    REPLACE("nvnDeviceBuilderSetFlags", setDeviceFlags)
    REPLACE("nvnDeviceInitialize", initializeDevice)
    REPLACE("nvnCommandBufferSetShaderScratchMemory", setScratchMemory)
    REPLACE("nvnCommandBufferEvaluateDlss", evaluateDlss)
    REPLACE("nvnDlssNetworkBuilderGetOptimalSettings", getDlssSizes)
    REPLACE("nvnDlssNetworkInitialize", initializeDlss)
    REPLACE("nvnDlssParametersSetMotionVectorScale", setMotionScale)
    REPLACE("nvnWindowBuilderSetDevice", setBuilderDevice)
    REPLACE("nvnWindowInitialize", initializeWindow)
    REPLACE("nvnQueuePresentTexture", presentTexture)
#undef REPLACE
    return function;
}

static void* getProcAddress(const void* device, const char* name) {
    return replaceFunction(name, game.getProcAddress(device, name));
}

EXPORT void* bootstrapLoader(const char* name) NN("nvnBootstrapLoader");
void* bootstrapLoader(const char* name) { return replaceFunction(name, sdkBootstrapLoader(name)); }
