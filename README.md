# Most Basic Adventure

A deliberately small C++/SDL2 starting point for a Linux adventure game. It
opens a resizable world map with a route and clickable points of interest. A
point loads and displays its destination PNG; Escape returns to the map (or
exits while already on the map).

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
rm -fr ./build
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

## Map

Pick one of the three circular destinations from the map. The mouse position
is translated into the map's 960x540 logical coordinate system, so clicking
continues to work when the window is resized or displayed on a HiDPI screen.
The map artwork is loaded from `assets/map-ready.png`, with destinations at
the artwork's Home, School, and Swimming pool markers.

Destinations are data-driven by the `kPointsOfInterest` array in
`src/main.cpp`. Each entry provides a position, hit radius, image path relative
to `assets/`, and window title. To add a location, copy its PNG under `assets/`
and add an array entry; the existing event loop will load it on click and the
build already copies the complete assets directory beside the executable.
