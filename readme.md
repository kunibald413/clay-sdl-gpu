# clay-sdl-gpu

single-header backend and demo for [clay](https://github.com/nicbarker/clay) using the [SDL3 GPU API](https://wiki.libsdl.org/SDL3/CategoryGPU).

("*single-header*" is a lie you also need `clay_sdl_gpu_shaders.h` along with `stb_truetype.h` and `stb_image.h`)

## build & run

tested on Windows using the **MSYS2 UCRT64** terminal:

```bash
git clone --recurse-submodules https://github.com/kunibald413/clay-sdl-gpu
cd clay-sdl-gpu
./run.sh   # build & run
```

## overview

- `src/clay_sdl_gpu.h` backend (`#define CLAY_SDL_GPU_IMPLEMENTATION`)
- `src/cui.h` reusable clay ui elements (`cui_*`)
- `src/cui_showcase.h` cui showcase (`CUI_CreateShowcaseLayout`)
- `src/main.c` demo (press `Space` to cycle demos)

## shader

prebuilt `shadercross` binaries here: [nightly builds](https://nightly.link/libsdl-org/SDL_shadercross/workflows/main/main) or [GitHub Actions artifacts](https://github.com/libsdl-org/SDL_shadercross/actions).

compile:

```bash
cd shaders
./compile_shaders.sh
# and pack into header
./pack_shaders.sh
```

## credits

- [clay](https://github.com/nicbarker/clay)
- [SDL](https://github.com/libsdl-org/SDL)
- [SDL_gpu_examples](https://github.com/TheSpydog/SDL_gpu_examples)
- [SDL_shadercross](https://github.com/libsdl-org/SDL_shadercross)
- [stb](https://github.com/nothings/stb)
