# CHIP-8 Emulator

A small CHIP-8 emulator project starter using C and SDL3. The current program
opens a resizable black window; CPU emulation, ROM loading, and CHIP-8 graphics
are not implemented yet.

## Requirements

- A C compiler
- CMake 3.16 or newer
- SDL3 development libraries

On macOS with Homebrew, install the dependencies with:

```sh
brew install cmake sdl3
```

## Build and run

From the project directory:

```sh
cmake -S . -B build
cmake --build build
./build/chip8
```

Close the window or press **Escape** to exit.
