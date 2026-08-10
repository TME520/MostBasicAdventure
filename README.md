# Most Basic Adventure

A deliberately small C++/SDL2 starting point for a Linux adventure game. It
opens a resizable window, draws the supplied PNG background and character, and
exits cleanly when any key is pressed (or the window is closed).

## Requirements

- A C++17 compiler and CMake 3.16 or newer
- SDL 2 and SDL2_image development packages

On Debian/Ubuntu (including ARM distributions such as Raspberry Pi OS):

```sh
sudo apt install build-essential cmake libsdl2-dev libsdl2-image-dev
```

SDL2 is available natively on both x86/x86-64 and ARM Linux. No architecture-
specific code is used by the game.

## Build and run

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/most-basic-adventure
```

The build copies `assets/` next to the executable. Keep that directory beside
the executable if you move it manually. For a system installation, run
`cmake --install build`; the program itself is installed under `bin` and the
images in an `assets` directory beside it.

The renderer first requests hardware acceleration and automatically falls back
to SDL's software renderer, making the example suitable for low-end systems.

## Build

```
rm -rf build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

## Run

```
./build/most-basic-adventure
```
