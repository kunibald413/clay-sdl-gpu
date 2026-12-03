#ifndef CLAY_SDL_GPU_H_
#define CLAY_SDL_GPU_H_

#include <SDL3/SDL.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "clay.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct clay_sdl_gpu_shader_data {
    const void *code;
    size_t code_size;
    SDL_GPUShaderFormat format;
    const char *entrypoint;
} clay_sdl_gpu_shader_data;

typedef struct clay_sdl_font {
    void *stb_font_info;   // stbtt_fontinfo*
    unsigned char *ttf_data;
    float base_size;
    void *baked_chars;     // stbtt_bakedchar[96] (ASCII 32..127)
} clay_sdl_font;

// Default init: uses embedded shaders from pakced header automatically
bool clay_sdl_gpu_init(
    SDL_Window *win,
    SDL_GPUDevice *device,
    SDL_GPUTextureFormat color_format,
    Uint32 max_quads);

// Custom init: pass your own shaders (e.g., loaded from disk for hot-reloading)
bool clay_sdl_gpu_init_with_shaders(
    SDL_Window *win,
    SDL_GPUDevice *device,
    SDL_GPUTextureFormat color_format,
    clay_sdl_gpu_shader_data vert_shader,
    clay_sdl_gpu_shader_data frag_shader,
    Uint32 max_quads);

// Load a TTF font into slot `font_id` (0..15) and bake into the GPU atlas
bool clay_sdl_gpu_load_font(uint16_t font_id, const char *ttf_path, float bake_pixel_height);

// Text measurement callback for Clay_SetMeasureTextFunction
Clay_Dimensions clay_sdl_gpu_measure_text(Clay_StringSlice text, Clay_TextElementConfig *config, void *userData);

// Helper to load an image via stb_image into an SDL_GPUTexture* (pass to Clay's imageData)
SDL_GPUTexture *clay_sdl_gpu_load_texture(const char *image_path, int *out_w, int *out_h);

// Call BEFORE beginning your render pass (uploads dynamic vertex/index data in a copy pass)
void clay_sdl_gpu_prepare_render(SDL_GPUCommandBuffer *cmd_buf, Clay_RenderCommandArray *commands);

// Call INSIDE an active render pass targeting your swapchain
void clay_sdl_gpu_render(SDL_GPUCommandBuffer *cmd_buf, SDL_GPURenderPass *render_pass);

void clay_sdl_gpu_shutdown(void);

#ifdef __cplusplus
}
#endif

#endif // CLAY_SDL_GPU_H_

// ==================== IMPLEMENTATION ====================
#ifdef CLAY_SDL_GPU_IMPLEMENTATION
#undef CLAY_SDL_GPU_IMPLEMENTATION

#include <stdlib.h>
#include <string.h>

#include "clay_sdl_gpu_shaders.h"


#ifndef STB_TRUETYPE_IMPLEMENTATION
#define STB_TRUETYPE_IMPLEMENTATION
#endif
#include "stb_truetype.h"

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#endif
#include "stb_image.h"

#define CLAY_GPU_MAX_FONTS (16)
#define CLAY_GPU_ATLAS_SIZE (1024)

#define CLAY_GPU_FIRST_CHAR (32)
#define CLAY_GPU_CHAR_COUNT (96)
#define CLAY_GPU_LAST_CHAR  (CLAY_GPU_FIRST_CHAR + CLAY_GPU_CHAR_COUNT) // 128

#define CLAY_GPU_ATLAS_STRIP_SCALE (4.0f)

#define GPU_VERTS_PER_QUAD (4)
#define GPU_IDXS_PER_QUAD (6)

typedef struct clay_gpu_vertex {
    float pos[2];
    float uv[2];
    uint8_t color[4];
    float rect[4];    // x, y, w, h
    float radii[4];   // tl, tr, br, bl
    float borders[4]; // left, right, top, bottom
    uint32_t type;    // 0 = rect/border, 1 = text, 2 = image
} clay_gpu_vertex;

typedef struct clay_gpu_draw_batch {
    SDL_GPUTexture *texture;
    SDL_Rect scissor;
    bool has_scissor;
    uint32_t index_offset;
    uint32_t index_count;
} clay_gpu_draw_batch;

typedef struct clay_gpu_mat4 {
    float m[4*4]; // column major
} clay_gpu_mat4;

static struct {
    SDL_Window *win;
    SDL_GPUDevice *device;
    SDL_GPUGraphicsPipeline *pipeline;
    SDL_GPUSampler *sampler;

    SDL_GPUTexture *font_atlas_tex;
    uint8_t *font_atlas_bitmap;
    int atlas_cursor_y;
    clay_sdl_font fonts[CLAY_GPU_MAX_FONTS];

    SDL_GPUBuffer *vertex_buffer;
    SDL_GPUBuffer *index_buffer;
    SDL_GPUTransferBuffer *transfer_buffer;
    uint32_t max_quads;

    clay_gpu_vertex *cpu_verts;
    uint32_t *cpu_indices;
    uint32_t vert_count;
    uint32_t index_count;

    clay_gpu_draw_batch *batches;
    uint32_t batch_count;
    uint32_t batch_capacity;
} g_clay_gpu;

typedef enum clay_gpu_prim_type {
    CLAY_GPU_PRIM_RECT  = 0,
    CLAY_GPU_PRIM_TEXT  = 1,
    CLAY_GPU_PRIM_IMAGE = 2
} clay_gpu_prim_type;

static void clay_gpu_push_batch(
    SDL_GPUTexture *tex, 
    SDL_Rect scissor, 
    bool has_scissor, 
    uint32_t idx_offset, 
    uint32_t idx_count
) {
    if (idx_count == 0) return;

    // Merge with previous batch if texture and scissor match
    if (g_clay_gpu.batch_count > 0) {
        clay_gpu_draw_batch *prev = &g_clay_gpu.batches[g_clay_gpu.batch_count - 1];
        bool same_scissor = (prev->has_scissor == has_scissor) &&
            (!has_scissor || (prev->scissor.x == scissor.x && prev->scissor.y == scissor.y &&
                              prev->scissor.w == scissor.w && prev->scissor.h == scissor.h));
        if (prev->texture == tex && same_scissor) {
            prev->index_count += idx_count;
            return;
        }
    }

    if (g_clay_gpu.batch_count >= g_clay_gpu.batch_capacity) {
        g_clay_gpu.batch_capacity = g_clay_gpu.batch_capacity 
        ? g_clay_gpu.batch_capacity * 2 
        : 64;

        g_clay_gpu.batches = (clay_gpu_draw_batch *)realloc(
            g_clay_gpu.batches, 
            g_clay_gpu.batch_capacity * sizeof(clay_gpu_draw_batch)
        );
    }

    g_clay_gpu.batches[g_clay_gpu.batch_count++] = (clay_gpu_draw_batch){
        .texture = tex,
        .scissor = scissor,
        .has_scissor = has_scissor,
        .index_offset = idx_offset,
        .index_count = idx_count
    };
}




static void clay_gpu_push_quad(
    float x, float y, float w, float h,
    float u0, float v0, float u1, float v1,
    Clay_Color col,
    const float rect[4],
    const float radii[4],
    const float borders[4],
    uint32_t type,
    SDL_GPUTexture *tex,
    SDL_Rect scissor,
    bool has_scissor)
{
    if (g_clay_gpu.vert_count + 4 > g_clay_gpu.max_quads * 4) return;

    uint32_t base_v = g_clay_gpu.vert_count;
    uint32_t base_i = g_clay_gpu.index_count;

    uint8_t c[4] = { (uint8_t)col.r, (uint8_t)col.g, (uint8_t)col.b, (uint8_t)col.a };
    float zero4[4] = {0};
    const float *r_rect = rect ? rect : zero4;
    const float *r_radii = radii ? radii : zero4;
    const float *r_borders = borders ? borders : zero4;

    clay_gpu_vertex v_template = {
        .color = { c[0], c[1], c[2], c[3] },
        .rect = { r_rect[0], r_rect[1], r_rect[2], r_rect[3] },
        .radii = { r_radii[0], r_radii[1], r_radii[2], r_radii[3] },
        .borders = { r_borders[0], r_borders[1], r_borders[2], r_borders[3] },
        .type = type
    };

    g_clay_gpu.cpu_verts[base_v + 0] = v_template;
    g_clay_gpu.cpu_verts[base_v + 0].pos[0] = x;     g_clay_gpu.cpu_verts[base_v + 0].pos[1] = y;
    g_clay_gpu.cpu_verts[base_v + 0].uv[0]  = u0;    g_clay_gpu.cpu_verts[base_v + 0].uv[1]  = v0;

    g_clay_gpu.cpu_verts[base_v + 1] = v_template;
    g_clay_gpu.cpu_verts[base_v + 1].pos[0] = x + w; g_clay_gpu.cpu_verts[base_v + 1].pos[1] = y;
    g_clay_gpu.cpu_verts[base_v + 1].uv[0]  = u1;    g_clay_gpu.cpu_verts[base_v + 1].uv[1]  = v0;

    g_clay_gpu.cpu_verts[base_v + 2] = v_template;
    g_clay_gpu.cpu_verts[base_v + 2].pos[0] = x + w; g_clay_gpu.cpu_verts[base_v + 2].pos[1] = y + h;
    g_clay_gpu.cpu_verts[base_v + 2].uv[0]  = u1;    g_clay_gpu.cpu_verts[base_v + 2].uv[1]  = v1;

    g_clay_gpu.cpu_verts[base_v + 3] = v_template;
    g_clay_gpu.cpu_verts[base_v + 3].pos[0] = x;     g_clay_gpu.cpu_verts[base_v + 3].pos[1] = y + h;
    g_clay_gpu.cpu_verts[base_v + 3].uv[0]  = u0;    g_clay_gpu.cpu_verts[base_v + 3].uv[1]  = v1;

    g_clay_gpu.cpu_indices[base_i + 0] = base_v + 0;
    g_clay_gpu.cpu_indices[base_i + 1] = base_v + 1;
    g_clay_gpu.cpu_indices[base_i + 2] = base_v + 2;
    g_clay_gpu.cpu_indices[base_i + 3] = base_v + 2;
    g_clay_gpu.cpu_indices[base_i + 4] = base_v + 3;
    g_clay_gpu.cpu_indices[base_i + 5] = base_v + 0;

    g_clay_gpu.vert_count += GPU_VERTS_PER_QUAD;
    g_clay_gpu.index_count += GPU_IDXS_PER_QUAD;

    clay_gpu_push_batch(tex, scissor, has_scissor, base_i, GPU_IDXS_PER_QUAD);
}


bool clay_sdl_gpu_init(
    SDL_Window *win,
    SDL_GPUDevice *device,
    SDL_GPUTextureFormat color_format,
    Uint32 max_quads)
{
    SDL_GPUShaderFormat backend_formats = SDL_GetGPUShaderFormats(device);
    clay_sdl_gpu_shader_data vert_data = {0};
    clay_sdl_gpu_shader_data frag_data = {0};

    if (backend_formats & SDL_GPU_SHADERFORMAT_SPIRV) {
        vert_data = (clay_sdl_gpu_shader_data){ clay_vert_spv, clay_vert_spv_size, SDL_GPU_SHADERFORMAT_SPIRV, "main" };
        frag_data = (clay_sdl_gpu_shader_data){ clay_frag_spv, clay_frag_spv_size, SDL_GPU_SHADERFORMAT_SPIRV, "main" };
    } else if (backend_formats & SDL_GPU_SHADERFORMAT_MSL) {
        vert_data = (clay_sdl_gpu_shader_data){ clay_vert_msl, clay_vert_msl_size, SDL_GPU_SHADERFORMAT_MSL, "main0" };
        frag_data = (clay_sdl_gpu_shader_data){ clay_frag_msl, clay_frag_msl_size, SDL_GPU_SHADERFORMAT_MSL, "main0" };
    } else if (backend_formats & SDL_GPU_SHADERFORMAT_DXIL) {
        vert_data = (clay_sdl_gpu_shader_data){ clay_vert_dxil, clay_vert_dxil_size, SDL_GPU_SHADERFORMAT_DXIL, "main" };
        frag_data = (clay_sdl_gpu_shader_data){ clay_frag_dxil, clay_frag_dxil_size, SDL_GPU_SHADERFORMAT_DXIL, "main" };
    } else {
        return false;
    }

    return clay_sdl_gpu_init_with_shaders(win, device, color_format, vert_data, frag_data, max_quads);
}


bool clay_sdl_gpu_init_with_shaders(
    SDL_Window *win,
    SDL_GPUDevice *device,
    SDL_GPUTextureFormat color_format,
    clay_sdl_gpu_shader_data vert_data,
    clay_sdl_gpu_shader_data frag_data,
    Uint32 max_quads)
{
    memset(&g_clay_gpu, 0, sizeof(g_clay_gpu));
    g_clay_gpu.win = win;
    g_clay_gpu.device = device;
    g_clay_gpu.max_quads = max_quads;

    SDL_GPUShaderCreateInfo vs_info = {
        .code = (const Uint8 *)vert_data.code,
        .code_size = vert_data.code_size,
        .entrypoint = vert_data.entrypoint ? vert_data.entrypoint : "main",
        .format = vert_data.format,
        .stage = SDL_GPU_SHADERSTAGE_VERTEX,
        .num_uniform_buffers = 1
    };
    SDL_GPUShader *vs = SDL_CreateGPUShader(device, &vs_info);
    if (!vs) return false;

    SDL_GPUShaderCreateInfo fs_info = {
        .code = (const Uint8 *)frag_data.code,
        .code_size = frag_data.code_size,
        .entrypoint = frag_data.entrypoint ? frag_data.entrypoint : "main",
        .format = frag_data.format,
        .stage = SDL_GPU_SHADERSTAGE_FRAGMENT,
        .num_samplers = 1
    };
    SDL_GPUShader *fs = SDL_CreateGPUShader(device, &fs_info);
    if (!fs) {
        SDL_ReleaseGPUShader(device, vs);
        return false;
    }

    SDL_GPUVertexBufferDescription vb_desc = {
        .slot = 0,
        .pitch = sizeof(clay_gpu_vertex),
        .input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX
    };

    SDL_GPUVertexAttribute attrs[7] = {
        { .location = 0, .buffer_slot = 0, .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2,      .offset = offsetof(clay_gpu_vertex, pos) },
        { .location = 1, .buffer_slot = 0, .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2,      .offset = offsetof(clay_gpu_vertex, uv) },
        { .location = 2, .buffer_slot = 0, .format = SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM, .offset = offsetof(clay_gpu_vertex, color) },
        { .location = 3, .buffer_slot = 0, .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4,      .offset = offsetof(clay_gpu_vertex, rect) },
        { .location = 4, .buffer_slot = 0, .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4,      .offset = offsetof(clay_gpu_vertex, radii) },
        { .location = 5, .buffer_slot = 0, .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4,      .offset = offsetof(clay_gpu_vertex, borders) },
        { .location = 6, .buffer_slot = 0, .format = SDL_GPU_VERTEXELEMENTFORMAT_UINT,        .offset = offsetof(clay_gpu_vertex, type) }
    };

    SDL_GPUColorTargetDescription color_target = {
        .format = color_format,
        .blend_state = {
            .enable_blend = true,
            .src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA,
            .dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
            .color_blend_op = SDL_GPU_BLENDOP_ADD,
            .src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA,
            .dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
            .alpha_blend_op = SDL_GPU_BLENDOP_ADD,
            .color_write_mask = SDL_GPU_COLORCOMPONENT_R | SDL_GPU_COLORCOMPONENT_G |
            SDL_GPU_COLORCOMPONENT_B | SDL_GPU_COLORCOMPONENT_A
        }
    };

    SDL_GPUGraphicsPipelineCreateInfo pipe_info = {
        .vertex_shader = vs,
        .fragment_shader = fs,
        .vertex_input_state = {
            .vertex_buffer_descriptions = &vb_desc,
            .num_vertex_buffers = 1,
            .vertex_attributes = attrs,
            .num_vertex_attributes = SDL_arraysize(attrs)
        },
        .primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
        .rasterizer_state = {
            .fill_mode = SDL_GPU_FILLMODE_FILL,
            .cull_mode = SDL_GPU_CULLMODE_NONE,
            .front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE
        },
        .multisample_state = { .sample_count = SDL_GPU_SAMPLECOUNT_1 },
        .target_info = {
            .color_target_descriptions = &color_target,
            .num_color_targets = 1
        }
    };

    g_clay_gpu.pipeline = SDL_CreateGPUGraphicsPipeline(device, &pipe_info);
    SDL_ReleaseGPUShader(device, vs);
    SDL_ReleaseGPUShader(device, fs);
    if (!g_clay_gpu.pipeline) return false;

    // sampler
    SDL_GPUSamplerCreateInfo sampler_info = {
        .min_filter = SDL_GPU_FILTER_LINEAR,
        .mag_filter = SDL_GPU_FILTER_LINEAR,
        .mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_LINEAR,
        .address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
        .address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
        .address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE
    };
    g_clay_gpu.sampler = SDL_CreateGPUSampler(device, &sampler_info);

    g_clay_gpu.font_atlas_bitmap = (uint8_t *)calloc(CLAY_GPU_ATLAS_SIZE * CLAY_GPU_ATLAS_SIZE, 1);

    SDL_GPUTextureCreateInfo tex_info = {
        .type = SDL_GPU_TEXTURETYPE_2D,
        .format = SDL_GPU_TEXTUREFORMAT_R8_UNORM,
        .width = CLAY_GPU_ATLAS_SIZE,
        .height = CLAY_GPU_ATLAS_SIZE,
        .layer_count_or_depth = 1,
        .num_levels = 1,
        .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER
    };
    g_clay_gpu.font_atlas_tex = SDL_CreateGPUTexture(device, &tex_info);

    uint32_t vb_size = max_quads * GPU_VERTS_PER_QUAD * sizeof(clay_gpu_vertex);
    uint32_t ib_size = max_quads * GPU_IDXS_PER_QUAD  * sizeof(uint32_t);

    g_clay_gpu.vertex_buffer = SDL_CreateGPUBuffer(device, &(SDL_GPUBufferCreateInfo){
        .usage = SDL_GPU_BUFFERUSAGE_VERTEX, 
        .size = vb_size
    });
    g_clay_gpu.index_buffer = SDL_CreateGPUBuffer(device, &(SDL_GPUBufferCreateInfo){
        .usage = SDL_GPU_BUFFERUSAGE_INDEX, 
        .size = ib_size
    });
    g_clay_gpu.transfer_buffer = SDL_CreateGPUTransferBuffer(device, &(SDL_GPUTransferBufferCreateInfo){
        .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, 
        .size = vb_size + ib_size
    });
    g_clay_gpu.cpu_verts = (clay_gpu_vertex *)malloc(vb_size);
    g_clay_gpu.cpu_indices = (uint32_t *)malloc(ib_size);

    return true;
}

bool clay_sdl_gpu_load_font(uint16_t font_id, const char *ttf_path, float bake_pixel_height) {
    if (font_id >= CLAY_GPU_MAX_FONTS) return false;
    size_t file_size = 0;
    unsigned char *ttf_data = (unsigned char *)SDL_LoadFile(ttf_path, &file_size);
    if (!ttf_data) return false;
    stbtt_fontinfo *info = (stbtt_fontinfo *)malloc(sizeof(stbtt_fontinfo));

    if (!stbtt_InitFont(info, ttf_data, 0)) {
        free(info);
        SDL_free(ttf_data);
        return false;
    }

    // Reserve a strip in the 1024x1024 atlas
    int strip_h = (int)(bake_pixel_height * CLAY_GPU_ATLAS_STRIP_SCALE);
    if (g_clay_gpu.atlas_cursor_y + strip_h > CLAY_GPU_ATLAS_SIZE) {
        free(info);
        SDL_free(ttf_data);
        return false;
    }
    stbtt_bakedchar *chars = (stbtt_bakedchar *)malloc(sizeof(stbtt_bakedchar) * CLAY_GPU_CHAR_COUNT);
    uint8_t *strip_ptr = g_clay_gpu.font_atlas_bitmap + (g_clay_gpu.atlas_cursor_y * CLAY_GPU_ATLAS_SIZE);

    int res = stbtt_BakeFontBitmap(ttf_data, 0, bake_pixel_height, 
        strip_ptr, CLAY_GPU_ATLAS_SIZE, strip_h, 
        CLAY_GPU_FIRST_CHAR, CLAY_GPU_CHAR_COUNT, chars
    );

    if (res <= 0) {
        free(chars);
        free(info);
        SDL_free(ttf_data);
        return false;
    }
    // Shift baked y0/y1 coordinates to account for atlas_cursor_y offset
    for (int i = 0; i < CLAY_GPU_CHAR_COUNT; i++) {
        chars[i].y0 += (unsigned short)g_clay_gpu.atlas_cursor_y;
        chars[i].y1 += (unsigned short)g_clay_gpu.atlas_cursor_y;
    }
    g_clay_gpu.atlas_cursor_y += strip_h;
    clay_sdl_font *f = &g_clay_gpu.fonts[font_id];
    f->stb_font_info = info;
    f->ttf_data = ttf_data;
    f->base_size = bake_pixel_height;
    f->baked_chars = chars;


    // Upload updated atlas to GPU
    uint32_t atlas_bytes = CLAY_GPU_ATLAS_SIZE * CLAY_GPU_ATLAS_SIZE;

    SDL_GPUTransferBuffer *tbuf = SDL_CreateGPUTransferBuffer(g_clay_gpu.device, &(SDL_GPUTransferBufferCreateInfo){
        .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, 
        .size = atlas_bytes
    });
    void *mapped = SDL_MapGPUTransferBuffer(g_clay_gpu.device, tbuf, false);
    memcpy(mapped, g_clay_gpu.font_atlas_bitmap, atlas_bytes);
    SDL_UnmapGPUTransferBuffer(g_clay_gpu.device, tbuf);

    SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(g_clay_gpu.device);
    SDL_GPUCopyPass *copy = SDL_BeginGPUCopyPass(cmd);

    SDL_UploadToGPUTexture(copy,
        &(SDL_GPUTextureTransferInfo){ .transfer_buffer = tbuf, .offset = 0 },
        &(SDL_GPUTextureRegion){ 
            .texture = g_clay_gpu.font_atlas_tex, 
            .w = CLAY_GPU_ATLAS_SIZE, 
            .h = CLAY_GPU_ATLAS_SIZE, 
            .d = 1
         },
        false
    );
    SDL_EndGPUCopyPass(copy);
    SDL_SubmitGPUCommandBuffer(cmd);
    SDL_ReleaseGPUTransferBuffer(g_clay_gpu.device, tbuf);
    return true;
}

Clay_Dimensions clay_sdl_gpu_measure_text(Clay_StringSlice text, Clay_TextElementConfig *config, void *userData) {
    (void)userData;
    if (config->fontId >= CLAY_GPU_MAX_FONTS || !g_clay_gpu.fonts[config->fontId].baked_chars) {
        return (Clay_Dimensions){ 0, (float)config->fontSize };
    }
    clay_sdl_font *font = &g_clay_gpu.fonts[config->fontId];
    stbtt_bakedchar *chars = (stbtt_bakedchar *)font->baked_chars;
    float scale = (float)config->fontSize / font->base_size;
    float width = 0.0f;
    for (int32_t i = 0; i < text.length; i++) {
        unsigned char c = (unsigned char)text.chars[i];
        if (c >= CLAY_GPU_FIRST_CHAR && c < CLAY_GPU_LAST_CHAR) {
            width += chars[c - CLAY_GPU_FIRST_CHAR].xadvance * scale;
            if (i + 1 < text.length) width += (float)config->letterSpacing;
        }
    }
    return (Clay_Dimensions){ width, (float)config->fontSize };
}

SDL_GPUTexture *clay_sdl_gpu_load_texture(const char *image_path, int *out_w, int *out_h) {
    int w, h, channels;
    unsigned char *pixels = stbi_load(image_path, &w, &h, &channels, 4);
    if (!pixels) return NULL;
    if (out_w) *out_w = w;
    if (out_h) *out_h = h;

    uint32_t size = (uint32_t)(w * h * 4);
    SDL_GPUTexture *tex = SDL_CreateGPUTexture(g_clay_gpu.device, &(SDL_GPUTextureCreateInfo){
        .type = SDL_GPU_TEXTURETYPE_2D,
        .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
        .width = (uint32_t)w,
        .height = (uint32_t)h,
        .layer_count_or_depth = 1,
        .num_levels = 1,
        .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER
    });

    SDL_GPUTransferBuffer *tbuf = SDL_CreateGPUTransferBuffer(g_clay_gpu.device, 
        &(SDL_GPUTransferBufferCreateInfo){
            .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, 
            .size = size
        }
)   ;

    void *mapped = SDL_MapGPUTransferBuffer(g_clay_gpu.device, tbuf, false);
    memcpy(mapped, pixels, size);
    SDL_UnmapGPUTransferBuffer(g_clay_gpu.device, tbuf);
    stbi_image_free(pixels);

    SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(g_clay_gpu.device);
    SDL_GPUCopyPass *copy = SDL_BeginGPUCopyPass(cmd);
    SDL_UploadToGPUTexture(copy,
        &(SDL_GPUTextureTransferInfo){ .transfer_buffer = tbuf, .offset = 0 },
        &(SDL_GPUTextureRegion){ .texture = tex, 
            .w = (uint32_t)w, .h = (uint32_t)h, 
            .d = 1 
        },
        false
    );
    SDL_EndGPUCopyPass(copy);
    SDL_SubmitGPUCommandBuffer(cmd);
    SDL_ReleaseGPUTransferBuffer(g_clay_gpu.device, tbuf);
    return tex;
}

void clay_sdl_gpu_prepare_render(SDL_GPUCommandBuffer *cmd_buf, Clay_RenderCommandArray *commands) {
    g_clay_gpu.vert_count = 0;
    g_clay_gpu.index_count = 0;
    g_clay_gpu.batch_count = 0;

    SDL_Rect current_scissor = {0};
    bool has_scissor = false;
    for (int32_t i = 0; i < commands->length; i++) {
        Clay_RenderCommand *rcmd = Clay_RenderCommandArray_Get(commands, i);
        Clay_BoundingBox bb = rcmd->boundingBox;

        switch (rcmd->commandType) {
            case CLAY_RENDER_COMMAND_TYPE_RECTANGLE: {
                Clay_RectangleRenderData *cfg = &rcmd->renderData.rectangle;
                float rect[4]  = { bb.x, bb.y, bb.width, bb.height };
                float radii[4] = { 
                    cfg->cornerRadius.topLeft, 
                    cfg->cornerRadius.topRight, 
                    cfg->cornerRadius.bottomRight, 
                    cfg->cornerRadius.bottomLeft 
                };
                clay_gpu_push_quad(bb.x, bb.y, bb.width, bb.height, 0, 0, 1, 1,
                    cfg->backgroundColor, rect, radii, NULL, CLAY_GPU_PRIM_RECT, 
                    g_clay_gpu.font_atlas_tex, current_scissor, has_scissor
                );
            } break;

            case CLAY_RENDER_COMMAND_TYPE_BORDER: {
                Clay_BorderRenderData *cfg = &rcmd->renderData.border;
                float rect[4]    = { bb.x, bb.y, bb.width, bb.height };
                float radii[4]   = { 
                    cfg->cornerRadius.topLeft, 
                    cfg->cornerRadius.topRight, 
                    cfg->cornerRadius.bottomRight, 
                    cfg->cornerRadius.bottomLeft 
                };
                float borders[4] = { 
                    (float)cfg->width.left, 
                    (float)cfg->width.right, 
                    (float)cfg->width.top, 
                    (float)cfg->width.bottom 
                };
                clay_gpu_push_quad(bb.x, bb.y, bb.width, bb.height, 0, 0, 1, 1,
                    cfg->color, rect, radii, borders, CLAY_GPU_PRIM_RECT, 
                    g_clay_gpu.font_atlas_tex, current_scissor, has_scissor
                );
            } break;

            case CLAY_RENDER_COMMAND_TYPE_TEXT: {
                Clay_TextRenderData *cfg = &rcmd->renderData.text;
                if (cfg->fontId >= CLAY_GPU_MAX_FONTS || !g_clay_gpu.fonts[cfg->fontId].baked_chars) {
                    break;
                } 
                clay_sdl_font *font = &g_clay_gpu.fonts[cfg->fontId];
                stbtt_bakedchar *chars = (stbtt_bakedchar *)font->baked_chars;
                float scale = (float)cfg->fontSize / font->base_size;

                // Calculate baseline from font ascent
                int ascent, descent, line_gap;
                stbtt_GetFontVMetrics((stbtt_fontinfo *)font->stb_font_info, &ascent, &descent, &line_gap);
                float v_scale = stbtt_ScaleForPixelHeight((stbtt_fontinfo *)font->stb_font_info, (float)cfg->fontSize);
                float pen_x = bb.x;
                float baseline_y = bb.y + (ascent * v_scale);

                for (int32_t c_idx = 0; c_idx < cfg->stringContents.length; c_idx++) {
                    unsigned char ch = (unsigned char)cfg->stringContents.chars[c_idx];
                    if (ch < CLAY_GPU_FIRST_CHAR || ch >= CLAY_GPU_LAST_CHAR) continue;
                    stbtt_bakedchar *b = &chars[ch - CLAY_GPU_FIRST_CHAR];
                    float gx = pen_x + b->xoff * scale;
                    float gy = baseline_y + b->yoff * scale;
                    float gw = (b->x1 - b->x0) * scale;
                    float gh = (b->y1 - b->y0) * scale;
                    float u0 = b->x0 / (float)CLAY_GPU_ATLAS_SIZE;
                    float v0 = b->y0 / (float)CLAY_GPU_ATLAS_SIZE;
                    float u1 = b->x1 / (float)CLAY_GPU_ATLAS_SIZE;
                    float v1 = b->y1 / (float)CLAY_GPU_ATLAS_SIZE;
                    clay_gpu_push_quad(gx, gy, gw, gh, u0, v0, u1, v1,
                        cfg->textColor, NULL, NULL, NULL, CLAY_GPU_PRIM_TEXT, 
                        g_clay_gpu.font_atlas_tex, current_scissor, has_scissor
                    );
                    pen_x += b->xadvance * scale + (float)cfg->letterSpacing;
                }
            } break;

            case CLAY_RENDER_COMMAND_TYPE_IMAGE: {
                SDL_GPUTexture *tex = (SDL_GPUTexture *)rcmd->renderData.image.imageData;
                if (!tex) break;
                Clay_Color tint = rcmd->renderData.image.backgroundColor;
                if (tint.a == 0 && tint.r == 0 && tint.g == 0 && tint.b == 0) {
                tint = (Clay_Color){ 255, 255, 255, 255 };
                }
                clay_gpu_push_quad(bb.x, bb.y, bb.width, bb.height, 0, 0, 1, 1,
                    tint, NULL, NULL, NULL, CLAY_GPU_PRIM_IMAGE, 
                    tex, current_scissor, has_scissor);
            } break;

            case CLAY_RENDER_COMMAND_TYPE_SCISSOR_START: {
                current_scissor = (SDL_Rect){ (int)bb.x, (int)bb.y, (int)bb.width, (int)bb.height };
                has_scissor = true;
            } break;
                case CLAY_RENDER_COMMAND_TYPE_SCISSOR_END: {
                has_scissor = false;
            } break;
            default:
                break;
        } // end command switch

    } // end command loop

    if (g_clay_gpu.vert_count == 0) return;

    uint32_t vb_bytes = g_clay_gpu.vert_count * sizeof(clay_gpu_vertex);
    uint32_t ib_bytes = g_clay_gpu.index_count * sizeof(uint32_t);
    uint32_t vb_max_bytes = g_clay_gpu.max_quads * 4 * sizeof(clay_gpu_vertex);

    uint8_t *mapped = (uint8_t *)SDL_MapGPUTransferBuffer(g_clay_gpu.device, g_clay_gpu.transfer_buffer, true);
    memcpy(mapped, g_clay_gpu.cpu_verts, vb_bytes);
    memcpy(mapped + vb_max_bytes, g_clay_gpu.cpu_indices, ib_bytes);
    SDL_UnmapGPUTransferBuffer(g_clay_gpu.device, g_clay_gpu.transfer_buffer);

    SDL_GPUCopyPass *copy_pass = SDL_BeginGPUCopyPass(cmd_buf);

    SDL_UploadToGPUBuffer(copy_pass,
        &(SDL_GPUTransferBufferLocation){ .transfer_buffer = g_clay_gpu.transfer_buffer, .offset = 0 },
        &(SDL_GPUBufferRegion){ .buffer = g_clay_gpu.vertex_buffer, .offset = 0, .size = vb_bytes },
        true
    );

    SDL_UploadToGPUBuffer(copy_pass,
        &(SDL_GPUTransferBufferLocation){ .transfer_buffer = g_clay_gpu.transfer_buffer, .offset = vb_max_bytes },
        &(SDL_GPUBufferRegion){ .buffer = g_clay_gpu.index_buffer, .offset = 0, .size = ib_bytes },
        true
    );
    SDL_EndGPUCopyPass(copy_pass);
}

void clay_sdl_gpu_render(SDL_GPUCommandBuffer *cmd_buf, SDL_GPURenderPass *render_pass) {
    if (g_clay_gpu.batch_count == 0) return;

    int win_w, win_h, fb_w, fb_h;
    SDL_GetWindowSize(g_clay_gpu.win, &win_w, &win_h);
    SDL_GetWindowSizeInPixels(g_clay_gpu.win, &fb_w, &fb_h);
    if (win_w == 0 || win_h == 0 || fb_w == 0 || fb_h == 0) return;

    float scale_x = (float)fb_w / (float)win_w;
    float scale_y = (float)fb_h / (float)win_h;

    // ortho projection from pixel to clipspace
    clay_gpu_mat4 proj = {{
        2.0f / (float)win_w,  0.0f,                 0.0f, 0.0f,
        0.0f,                -2.0f / (float)win_h,  0.0f, 0.0f,
        0.0f,                 0.0f,                -1.0f, 0.0f,
        -1.0f,                1.0f,                 0.0f, 1.0f
    }};
    SDL_BindGPUGraphicsPipeline(render_pass, g_clay_gpu.pipeline);

    SDL_SetGPUViewport(render_pass, &(SDL_GPUViewport) {
        .x = 0, .y = 0, 
        .w = (float)fb_w, 
        .h = (float)fb_h, 
        .min_depth = 0.0f, 
        .max_depth = 1.0f
    });
    SDL_PushGPUVertexUniformData(cmd_buf, 0, &proj, sizeof(proj));

    SDL_BindGPUVertexBuffers(render_pass, 0, &(SDL_GPUBufferBinding){ 
        .buffer = g_clay_gpu.vertex_buffer, 
        .offset = 0 
    }, 1);

    SDL_BindGPUIndexBuffer(render_pass, &(SDL_GPUBufferBinding){ 
            .buffer = g_clay_gpu.index_buffer, 
            .offset = 0 
        }, 
        SDL_GPU_INDEXELEMENTSIZE_32BIT
    );

    SDL_GPUTexture *bound_tex = NULL;
    for (uint32_t i = 0; i < g_clay_gpu.batch_count; i++) {
        clay_gpu_draw_batch *b = &g_clay_gpu.batches[i];
        if (b->texture != bound_tex) {
            SDL_BindGPUFragmentSamplers(render_pass, 0, &(SDL_GPUTextureSamplerBinding){
                .texture = b->texture, 
                .sampler = g_clay_gpu.sampler
            }, 1);
            bound_tex = b->texture;
        }
        SDL_Rect scissor = { 0, 0, fb_w, fb_h };
        if (b->has_scissor) {
            int sx = (int)(b->scissor.x * scale_x);
            int sy = (int)(b->scissor.y * scale_y);
            int sw = (int)(b->scissor.w * scale_x);
            int sh = (int)(b->scissor.h * scale_y);
            if (sx < 0) { sw += sx; sx = 0; }
            if (sy < 0) { sh += sy; sy = 0; }
            if (sx + sw > fb_w) sw = fb_w - sx;
            if (sy + sh > fb_h) sh = fb_h - sy;
            if (sw <= 0 || sh <= 0) continue;
            scissor = (SDL_Rect){ sx, sy, sw, sh };
        }
        SDL_SetGPUScissor(render_pass, &scissor);
        SDL_DrawGPUIndexedPrimitives(render_pass, b->index_count, 1, b->index_offset, 0, 0);
    }
}

void clay_sdl_gpu_shutdown(void) {
    SDL_WaitForGPUIdle(g_clay_gpu.device);
    for (int i = 0; i < CLAY_GPU_MAX_FONTS; i++) {
        free(g_clay_gpu.fonts[i].stb_font_info);
        free(g_clay_gpu.fonts[i].baked_chars);
        if (g_clay_gpu.fonts[i].ttf_data) SDL_free(g_clay_gpu.fonts[i].ttf_data);
    }
    free(g_clay_gpu.font_atlas_bitmap);
    free(g_clay_gpu.cpu_verts);
    free(g_clay_gpu.cpu_indices);
    free(g_clay_gpu.batches);
    SDL_ReleaseGPUGraphicsPipeline(g_clay_gpu.device, g_clay_gpu.pipeline);
    SDL_ReleaseGPUSampler(g_clay_gpu.device, g_clay_gpu.sampler);
    SDL_ReleaseGPUTexture(g_clay_gpu.device, g_clay_gpu.font_atlas_tex);
    SDL_ReleaseGPUBuffer(g_clay_gpu.device, g_clay_gpu.vertex_buffer);
    SDL_ReleaseGPUBuffer(g_clay_gpu.device, g_clay_gpu.index_buffer);
    SDL_ReleaseGPUTransferBuffer(g_clay_gpu.device, g_clay_gpu.transfer_buffer);
    memset(&g_clay_gpu, 0, sizeof(g_clay_gpu));
}

#endif // CLAY_SDL_GPU_IMPLEMENTATION