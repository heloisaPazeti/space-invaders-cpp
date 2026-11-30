# Space Invaders (C++20 / SDL2)

A from-scratch clone of the classic arcade game, written in modern C++ **without
a game engine**. SDL2 is used only for the window, keyboard input, drawing and
audio output. Everything else is hand-written: the game loop, collisions, the
invader formation, destructible barriers, and even the sound effects.

This is a learning project, built to practice C++. It is an unofficial fan
project, not affiliated with Taito.

<p align="center">
  <img src="docs/gameplay.gif" alt="Gameplay" width="448">
</p>

## Features

- Fixed-timestep game loop (60 updates per second), so the logic is deterministic
- 5x11 invader formation that marches in steps and speeds up as invaders die
- Destructible barriers: damage is tracked per pixel
- Bonus UFO worth a random number of points
- Lives, score and waves that get faster and start lower
- Sound effects synthesized in code (square waves and noise), with no audio files
- Built-in bitmap font for the HUD, with no font library
- Runs silently if no audio device is available

## Controls

| Key        | Action                                  |
|------------|-----------------------------------------|
| Left / A   | Move left                               |
| Right / D  | Move right                              |
| Space      | Shoot                                   |
| Enter      | Start next wave / restart after game over |
| M          | Mute / unmute                           |
| Esc        | Quit                                    |

## Building

Requirements: a C++20 compiler, CMake 3.16 or newer, SDL2 and SDL2_image.

```bash
# Arch Linux
sudo pacman -S base-devel cmake sdl2 sdl2_image

# Debian / Ubuntu
sudo apt install build-essential cmake libsdl2-dev libsdl2-image-dev

# Fedora
sudo dnf install gcc-c++ cmake SDL2-devel SDL2_image-devel

# macOS (Homebrew)
brew install cmake sdl2 sdl2_image
```

```bash
cmake -S . -B build
cmake --build build
./build/space_invaders
```

The default build is optimized. For a debug build, add `-DCMAKE_BUILD_TYPE=Debug`
to the first command.

On Windows, install the libraries with [vcpkg](https://vcpkg.io)
(`vcpkg install sdl2 sdl2-image`) and configure with
`-DCMAKE_TOOLCHAIN_FILE=<vcpkg root>/scripts/buildsystems/vcpkg.cmake`.

Developed and tested on Arch Linux. Other platforms should work but are untested.
The game finds its assets relative to the executable, so it can be launched from
any directory.

## Project structure

```
include/   Headers
src/       Implementations
assets/    Sprite sheets and credits
docs/      README media
```

| Part            | Responsibility                                                        |
|-----------------|-----------------------------------------------------------------------|
| `Game`          | Main loop, game state machine, owns every game object                |
| `Renderer`      | SDL window and renderer (RAII); the only code that draws             |
| `Texture`       | RAII wrapper for an image on the GPU                                  |
| `Input`         | Keyboard state: held keys and "just pressed" keys                    |
| `Player`        | The cannon: movement, protection after being hit                      |
| `InvaderGrid`   | The whole formation: stepping, speed-up, which invaders may shoot    |
| `Invader`       | One invader: position, hitbox, points                                 |
| `Bullet`        | A projectile, used by both sides                                      |
| `Ufo`           | The bonus ship                                                        |
| `Barrier`       | Destructible shield, one pixel at a time                              |
| `Explosion`     | Short visual effect                                                   |
| `Text`          | 3x5 pixel bitmap font                                                 |
| `Synth`         | Builds sound effects as raw samples (no SDL)                          |
| `Mixer`         | Mixes several sounds into one stream (no SDL)                         |
| `Audio`         | Opens the audio device and plays the sounds                           |
| `Config`        | Every tweakable constant (speeds, sizes, points...)                   |
| `Sprites`       | Coordinates of each sprite inside the sprite sheets                   |

## Technical notes

- **Fixed timestep.** `Game::run` accumulates real elapsed time and advances the
  logic in identical 1/60 s steps, while drawing as often as the display allows.
- **RAII everywhere.** SDL resources (window, renderer, textures, surfaces, audio
  device and lock) are owned by objects that release them in their destructors.
  There is no manual `new` or `delete`.
- **Formation movement.** Invaders move together in small jumps; the interval
  between jumps shrinks as invaders die, like in the arcade.
- **Pixel-level barriers.** Each barrier is a copy of the pixels of the intact
  sprite. A bullet erases a ragged circle of pixels where it lands.
- **Procedural audio.** Effects are built from square waves and noise, mixed
  in real time in SDL's audio callback, with a lock protecting the shared mixer.

## Credits and licenses

- **Code:** MIT license, see [`LICENSE`](LICENSE).
- **Art:** *Invaders From Outerspace - Full Project Asset Pack* by
  [Comp-3 Interactive](https://comp3interactive.itch.io/invaders-from-outerspace-full-project-asset-pack).
  The art is **not** covered by the MIT license. See
  [`assets/CREDITS.md`](assets/CREDITS.md).
- **Sound:** generated by the game itself, no audio files.
- **Libraries:** SDL2 and SDL2_image (zlib license).
- *Space Invaders* is a trademark of Taito Corporation.

## Ideas for the future

- [ ] Title screen
- [ ] Saved high score
- [ ] Pause
- [ ] Gamepad support
- [ ] Automated tests for `Synth`, `Mixer` and `Barrier`
