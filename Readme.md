# libraylib2D_ps4

Static wrapper for the **Raylib** 2D API targeting **PlayStation 4 (OpenOrbis PS4 Toolchain)**, built on top of **SDL2**.

Allows compiling 2D games and tests in C using familiar Raylib functions (`InitWindow`, `BeginDrawing`, `Camera2D`, `DrawTexturePro`, `LoadMusicStream`, among others) and packaging them into a native PS4 `.pkg`.

## Requirements

* **OpenOrbis PS4 Toolchain** installed and configured.
* `OO_PS4_TOOLCHAIN` environment variable exported in your terminal session:
  ```bash
  export OO_PS4_TOOLCHAIN=/path/to/PS4Toolchain
  ```
* Build tools:
  * `clang` / `clang++`
  * `llvm-ar`
  * `ld.lld`
  * `python3` (used to generate `pkg.gp4` in the test project)
  * `PkgTool.Core` and `create-fself` (located in `$(OO_PS4_TOOLCHAIN)/bin/linux/`)
* Libraries in the toolchain:
  * `SDL2` and `SDL2_image` (along with their headers in `$(OO_PS4_TOOLCHAIN)/include/`)

## Project Structure

```text
.
├── include/
│   └── raylib.h          # Public wrapper header
├── src/
│   └── raylib_sdl.c      # C implementation over SDL2 (video, audio, input, camera)
├── test/                 # Isolated project to validate building and .pkg packaging
│   ├── assets/           # Game resources packaged into /app0/assets/
│   ├── sce_module/       # Optional: extra PRXs if required at runtime
│   ├── sce_sys/          # Package metadata (icon0.png, about/right.sprx, param.sfo)
│   ├── src/
│   │   └── main.c        # Smoke test
│   ├── gerar_gp4.py      # Script that generates pkg.gp4 with assets and eboot.bin
│   └── Makefile          # Compiles ELF/eboot.bin and builds the .pkg
└── Makefile              # Compiles libraylib2D_ps4.a and installs it into PS4Toolchain
```

## Building and Installing into the Toolchain

From the **project root**, run:

```bash
make clean && make && make install
```

This will:
1. Compile `src/raylib_sdl.c` with `clang` targeting `x86_64-pc-freebsd12-elf`.
2. Archive the static library `libraylib2D_ps4.a` using `llvm-ar`.
3. Copy the files into your OpenOrbis Toolchain:
   * `$(OO_PS4_TOOLCHAIN)/lib/libraylib2D_ps4.a`
   * `$(OO_PS4_TOOLCHAIN)/include/raylib.h`

### Verify installation

```bash
ls -la "$OO_PS4_TOOLCHAIN/lib/libraylib2D_ps4.a" "$OO_PS4_TOOLCHAIN/include/raylib.h"
```

Once installation is confirmed, the local temporary files (`*.o` and `*.a`) in the root directory can be removed with `make clean`.

> Whenever you edit `src/raylib_sdl.c` or `include/raylib.h`, run `make clean && make && make install` again to update the copy inside the toolchain.

## Using in a Real PS4 Project

1. **In your C source code:**
   ```c
   #include "raylib.h"
   ```

2. **In your game's `Makefile`:**
   Add `-lraylib2D_ps4` to `LIBS` **before** `-lSDL2` and `-lSDL2_image` (link order matters for static `.a` libraries):
   ```makefile
   LIBS := -lraylib2D_ps4 -lc -lkernel -lc++ -lSceUserService -lSceVideoOut -lSceAudioOut -lScePad -lSceSysmodule -lSceFreeType -lSDL2 -lSDL2_image
   ```
   If your code or wrapper uses `math.h` functions, add `-lm` as needed.

3. **Asset paths on PS4:**
   Relative paths are mapped to `/app0/` on the console. Make sure your images and audio files are included in the `assets/` folder when generating `pkg.gp4`.

4. **Audio:**
   The wrapper automatically converts audio to `48 kHz / 16-bit / Stereo` via SDL2. When leaving scenes or exiting the game, call `UnloadMusicStream`, `UnloadSound`, and `CloseAudioDevice`.

## Running the Test Project (`test_ps4raylib/`)

The `test_ps4raylib/` folder contains an independent `Makefile` responsible for generating `eboot.bin` and the `.pkg` (`IV0000-BREW00999_00-RAYLIB2DTEST0000.pkg`):

```bash
cd test_ps4raylib
make clean && make
```

### Important packaging details

* **`sce_sys/`**: `param.sfo` is generated automatically by `PkgTool.Core` during `make`, but the `sce_sys/` directory must already exist (along with `icon0.png` and `about/right.sprx`).
* **`CONTENT_ID`**: keep the exact same value in both `test/Makefile` and `test/gerar_gp4.py`.
* **`sce_module/`**: keeping `libc.prx` and `libSceFios2.prx` is not mandatory if `eboot.bin` already resolves its dependencies statically. If PS4 `klog` reports a missing module at runtime, add only the required `.prx`.

### Validation on the PS4 console

1. Install the generated `.pkg` on the PS4.
2. Keep `klog` open before launching the app to monitor `eboot.bin` startup, SDL2 initialization, and any asset or module loading errors.
3. Even with an empty `assets/` folder, the smoke test will still render the background color, 2D primitives, and text on screen without crashing.

## Common Troubleshooting

* **`OO_PS4_TOOLCHAIN is not set`**: export the environment variable in your terminal before running `make`.
* **`undefined reference` to `SDL_*` or `stb_*` functions**: verify that `-lraylib2D_ps4` appears **before** `-lSDL2 -lSDL2_image` in `LIBS`.
* **Error generating `sce_sys/param.sfo`**: confirm that the `sce_sys/` directory exists and that `LD_LIBRARY_PATH` points to `$(OO_PS4_TOOLCHAIN)/bin/linux/libs11`.
* **Black screen or immediate crash on PS4**: check `klog` to distinguish between a missing `.prx` module, a video/audio initialization error, or a failed asset load under `/app0/`.