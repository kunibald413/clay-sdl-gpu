#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL_main.h>
#include <SDL3/SDL.h>

#define CLAY_IMPLEMENTATION
#include "clay.h"

#define DEMO_CLAY_VERSION_STR ("0.14") // as in clay.h

#define CLAY_SDL_GPU_IMPLEMENTATION
#include "clay_sdl_gpu.h"

// https://github.com/nicbarker/clay/blob/e6cc36941ab/examples/shared-layouts/clay-video-demo.c
#include "clay-video-demo.c"

// cui showcase (cui.h)
#include "cui_showcase.h"

#include <stdio.h>
#include <stdbool.h>

#define DEMO_FONT_PATH ("assets/Roboto-Regular.ttf")
#define DEMO_IMG_PATH ("assets/sample.png")

#define DEMO_MAX_QUADS (16384)
#define DEMO_SCROLL_DELTA (0.01f)
#define DEMO_USE_EMBEDDED_SHADERS (1)

static const Uint32 FONT_ID = 0;

typedef struct app_state {
    SDL_Window *window;
    SDL_GPUDevice *device;
    SDL_GPUTexture *sample_image;
    void *clay_memory;
    ClayVideoDemo_Data demoData;
    // 0 = image demo, 1 = clay video demo, 2 = cui showcase
    int demo_index; 
} AppState;

void HandleClayErrors(Clay_ErrorData errorData) {
    SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Clay Error: %.*s", (int)errorData.errorText.length, errorData.errorText.chars);
}

Clay_RenderCommandArray ClayImageSample_CreateLayout(SDL_GPUTexture *sample_image) {
    Clay_BeginLayout();

    Clay_Sizing layoutExpand = {
        .width = CLAY_SIZING_GROW(0),
        .height = CLAY_SIZING_GROW(0)
    };

    CLAY(CLAY_ID("OuterContainer"), {
        .backgroundColor = { 43, 41, 51, 255 },
        .layout = {
            .layoutDirection = CLAY_TOP_TO_BOTTOM,
            .sizing = layoutExpand,
            .padding = CLAY_PADDING_ALL(16),
            .childGap = 16
        }
    }) {
        CLAY(CLAY_ID("SampleImage"), {
            .layout = {
                .sizing = layoutExpand
            },
            .aspectRatio = { 23.0f / 42.0f },
            .image = {
                .imageData = sample_image,
            }
        });
    }

    return Clay_EndLayout(1);
}

SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    // sdl gpu basics
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "SDL_Init failed: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    AppState *state = SDL_calloc(1, sizeof(AppState));
    if (!state) {
        return SDL_APP_FAILURE;
    }
    state->demo_index = 0;
    *appstate = state;

    SDL_GPUShaderFormat supported_formats =
        SDL_GPU_SHADERFORMAT_SPIRV |
        SDL_GPU_SHADERFORMAT_DXIL  |
        SDL_GPU_SHADERFORMAT_MSL;

    state->device = SDL_CreateGPUDevice(supported_formats, true, NULL);
    if (!state->device) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "SDL_CreateGPUDevice failed: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    int ver = SDL_GetVersion();
    char title[128];
    SDL_snprintf(
        title,
        sizeof(title),
        "Clay %s | SDL %d.%d.%d GPU (%s)",
        DEMO_CLAY_VERSION_STR,
        SDL_VERSIONNUM_MAJOR(ver),
        SDL_VERSIONNUM_MINOR(ver),
        SDL_VERSIONNUM_MICRO(ver),
        SDL_GetGPUDeviceDriver(state->device)
    );

    SDL_Log("%s", title);
    state->window = SDL_CreateWindow(title, 960, 640, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!state->window) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "SDL_CreateWindow failed: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }


    if (!SDL_ClaimWindowForGPUDevice(state->device, state->window)) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "SDL_ClaimWindowForGPUDevice failed: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    SDL_SetGPUSwapchainParameters(state->device, state->window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, SDL_GPU_PRESENTMODE_VSYNC);

    SDL_GPUTextureFormat swapchain_format = SDL_GetGPUSwapchainTextureFormat(state->device, state->window);

#if DEMO_USE_EMBEDDED_SHADERS 
    SDL_Log("Default: using embedding shaders");
    if (!clay_sdl_gpu_init(state->window, state->device, swapchain_format, DEMO_MAX_QUADS)) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "clay_sdl_gpu_init failed");
        return SDL_APP_FAILURE;
    }
#else
    SDL_Log("loading shaders from file / custom");
    // shaders from file / custom shaders
    SDL_GPUShaderFormat backend_formats = SDL_GetGPUShaderFormats(state->device);
    clay_sdl_gpu_shader_data vert_data = {0};
    clay_sdl_gpu_shader_data frag_data = {0};

    if (backend_formats & SDL_GPU_SHADERFORMAT_SPIRV) {
        vert_data.code = SDL_LoadFile("shaders/compiled/clay.vert.spv", &vert_data.code_size);
        frag_data.code = SDL_LoadFile("shaders/compiled/clay.frag.spv", &frag_data.code_size);
        vert_data.format = frag_data.format = SDL_GPU_SHADERFORMAT_SPIRV;
        vert_data.entrypoint = frag_data.entrypoint = "main";
    } else if (backend_formats & SDL_GPU_SHADERFORMAT_MSL) {
        vert_data.code = SDL_LoadFile("shaders/compiled/clay.vert.msl", &vert_data.code_size);
        frag_data.code = SDL_LoadFile("shaders/compiled/clay.frag.msl", &frag_data.code_size);
        vert_data.format = frag_data.format = SDL_GPU_SHADERFORMAT_MSL;
        vert_data.entrypoint = frag_data.entrypoint = "main0";
    } else if (backend_formats & SDL_GPU_SHADERFORMAT_DXIL) {
        vert_data.code = SDL_LoadFile("shaders/compiled/clay.vert.dxil", &vert_data.code_size);
        frag_data.code = SDL_LoadFile("shaders/compiled/clay.frag.dxil", &frag_data.code_size);
        vert_data.format = frag_data.format = SDL_GPU_SHADERFORMAT_DXIL;
        vert_data.entrypoint = frag_data.entrypoint = "main";
    }

    if (!vert_data.code || !frag_data.code) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Failed to load shaders: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    // initialize clay sdl gpu Backend
    if (!clay_sdl_gpu_init_with_shaders(state->window, state->device, swapchain_format, vert_data, frag_data, DEMO_MAX_QUADS)) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "clay_sdl_gpu_init_with_shaders failed");
        return SDL_APP_FAILURE;
    }
    SDL_free((void *)vert_data.code);
    SDL_free((void *)frag_data.code);

#endif // end custom shaders

    // load font & image with stb_truetype / stb_image
    if (!clay_sdl_gpu_load_font(FONT_ID, DEMO_FONT_PATH, 24.0f)) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Failed to load font: %s", DEMO_FONT_PATH);
        return SDL_APP_FAILURE;
    }

    state->sample_image = clay_sdl_gpu_load_texture(DEMO_IMG_PATH, NULL, NULL);
    if (!state->sample_image) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Failed to load image: %s", DEMO_IMG_PATH);
        return SDL_APP_FAILURE;
    }

    // init clay layout engine
    uint64_t totalMemorySize = Clay_MinMemorySize();
    state->clay_memory = SDL_malloc(totalMemorySize);
    Clay_Arena clayMemory = {
        .memory = state->clay_memory,
        .capacity = totalMemorySize
    };

    int width, height;
    SDL_GetWindowSize(state->window, &width, &height);
    Clay_Initialize(clayMemory, (Clay_Dimensions){ (float)width, (float)height }, (Clay_ErrorHandler){ HandleClayErrors });
    Clay_SetMeasureTextFunction(clay_sdl_gpu_measure_text, NULL);

    state->demoData = ClayVideoDemo_Initialize();

    SDL_Log("Press SPACE to cycle demos.");

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event) {
    AppState *state = appstate;

    switch (event->type) {
        case SDL_EVENT_QUIT:
            return SDL_APP_SUCCESS;

        case SDL_EVENT_KEY_UP:
            if (event->key.scancode == SDL_SCANCODE_SPACE) {
                state->demo_index++;
                if (state->demo_index > 2) {
                    state->demo_index = 0;
                }
            }
            break;

        case SDL_EVENT_WINDOW_RESIZED:
            Clay_SetLayoutDimensions((Clay_Dimensions){ (float)event->window.data1, (float)event->window.data2 });
            break;

        case SDL_EVENT_MOUSE_WHEEL:
            Clay_UpdateScrollContainers(true, (Clay_Vector2){ event->wheel.x, event->wheel.y }, DEMO_SCROLL_DELTA);
            break;

        default:
            break;
    }

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate) {
    AppState *state = appstate;

    float mouse_x, mouse_y;
    Uint32 buttons = SDL_GetMouseState(&mouse_x, &mouse_y);

    Clay_SetPointerState(
        (Clay_Vector2){ .x = mouse_x, .y = mouse_y },
        (buttons & SDL_BUTTON_LMASK) != 0
    );

    bool is_cui_showcase = state->demo_index == 2;

    if (is_cui_showcase) {
        static bool prev_down = false;
        float mouse_x, mouse_y;
        SDL_MouseButtonFlags buttons = SDL_GetMouseState(&mouse_x, &mouse_y);
        bool mouse_down = (buttons & SDL_BUTTON_LMASK) != 0;
        bool released = prev_down && !mouse_down;
        prev_down = mouse_down;
        cui_begin_frame(mouse_x, mouse_y, mouse_down, released);
    }

    Clay_RenderCommandArray render_commands = (
          (state->demo_index == 1)? ClayVideoDemo_CreateLayout(&state->demoData)
        : (is_cui_showcase)? CUI_CreateShowcaseLayout(1.0f/60.0f)
        : ClayImageSample_CreateLayout(state->sample_image)
    );

    SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(state->device);
    if (!cmd) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "SDL_AcquireGPUCommandBuffer failed: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    SDL_GPUTexture *swapchain_tex = NULL;
    Uint32 tex_width;
    Uint32 tex_height;
    if (SDL_WaitAndAcquireGPUSwapchainTexture(cmd, state->window, &swapchain_tex, &tex_width, &tex_height) && swapchain_tex) {
        // copy pass to upload dynamic ui quads to gpu buffers
        clay_sdl_gpu_prepare_render(cmd, &render_commands);

        // Render pass: draw UI batches to swapchain
        SDL_GPUColorTargetInfo color_target = {
            .texture = swapchain_tex,
            .clear_color = { 0.0f, 0.0f, 0.0f, 1.0f },
            .load_op = SDL_GPU_LOADOP_CLEAR,
            .store_op = SDL_GPU_STOREOP_STORE
        };
        SDL_GPURenderPass *pass = SDL_BeginGPURenderPass(cmd, &color_target, 1, NULL);
        clay_sdl_gpu_render(cmd, pass);
        SDL_EndGPURenderPass(pass);
    } else {
        // window minimized or smth else
        SDL_Delay(16);
    }

    SDL_SubmitGPUCommandBuffer(cmd);
    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result) {
    (void)result;
    AppState *state = appstate;

    if (state) {
        if (state->device) {
            clay_sdl_gpu_shutdown();
            if (state->sample_image) {
                SDL_ReleaseGPUTexture(state->device, state->sample_image);
            }
            if (state->window) {
                SDL_ReleaseWindowFromGPUDevice(state->device, state->window);
                SDL_DestroyWindow(state->window);
            }
            SDL_DestroyGPUDevice(state->device);
        }
        SDL_free(state->clay_memory);
        SDL_free(state);
    }

    SDL_Quit();
}
