#pragma once

#include <SDL.h>

// Source rectangles (x, y, width, height) inside SpaceInvaders.png.
namespace Sprites {

constexpr SDL_Rect kPlayer{68, 4, 9, 10};
constexpr SDL_Rect kPlayerBullet{39, 5, 1, 6};

// Invaders live in a grid of 16x16 cells: one row per invader type,
// and two columns (frame 0 and frame 1) for the 2-frame animation.
constexpr int kInvaderCellSize = 16;
constexpr int kInvaderTypes    = 5;

constexpr SDL_Rect invaderFrame(int type, int frame) {
    return SDL_Rect{frame * kInvaderCellSize, type * kInvaderCellSize,
                    kInvaderCellSize, kInvaderCellSize};
}

constexpr SDL_Rect kInvaderBullet{38, 21, 3, 7};

constexpr SDL_Rect kUfo{48, 5, 16, 7};

// Explosion: two 16x16 frames stacked vertically (frame 0 is the small burst,
// frame 1 is the expanded one). The burst is centered in its cell.
constexpr int kExplosionCellSize   = 16;
constexpr int kExplosionFrameCount = 2;

constexpr SDL_Rect explosionFrame(int frame) {
    return SDL_Rect{32, 48 + frame * kExplosionCellSize, kExplosionCellSize, kExplosionCellSize};
}

// The intact barrier. Its pixels are copied at startup and then eroded one
// bullet at a time, so the damaged-barrier sprites in the sheet are not needed.
constexpr SDL_Rect kBarrier{51, 20, 26, 12};

// --- SpaceInvaders_Health.png ------------------------------------------------
// Six frames stacked vertically: frame 0 = full bar (5 segments) ... frame 5 = empty.
constexpr int kHealthFrameWidth  = 32;
constexpr int kHealthFrameHeight = 16;

constexpr SDL_Rect healthFrame(int frame) {
    return SDL_Rect{0, frame * kHealthFrameHeight, kHealthFrameWidth, kHealthFrameHeight};
}
}  // namespace Sprites
