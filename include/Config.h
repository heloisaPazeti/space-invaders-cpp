#pragma once

#include <cstddef>

// Central place for every tweakable game constant.
namespace Config {

// --- Display ---------------------------------------------------------------
// The original arcade resolution. The whole game is drawn at this size and
// SDL scales it up to the real window, which keeps pixels sharp.
constexpr int kLogicalWidth  = 224;
constexpr int kLogicalHeight = 256;
constexpr int kWindowScale   = 3;   // Initial window = logical size * scale

// --- Game loop -------------------------------------------------------------
constexpr double kFixedTimeStep = 1.0 / 60.0;  // Game logic runs at 60 updates/s
constexpr double kMaxFrameTime  = 0.25;        // Clamp to avoid the "spiral of death"

// --- Player ----------------------------------------------------------------
constexpr float kPlayerSpeed  = 100.0f;  // Pixels per second
constexpr float kPlayerStartY = 220.0f;

// --- Bullets ---------------------------------------------------------------
constexpr float       kPlayerBulletSpeed = 220.0f;  // Pixels per second
constexpr std::size_t kMaxPlayerBullets  = 1;       // Classic rule: one shot at a time

constexpr float       kInvaderBulletSpeed = 90.0f;  // Pixels per second
constexpr std::size_t kMaxInvaderBullets  = 3;      // Invader shots alive at once

// Random delay between invader shots, in seconds.
constexpr double kInvaderShotDelayMin = 0.4;
constexpr double kInvaderShotDelayMax = 1.4;

// --- Invaders --------------------------------------------------------------
constexpr int   kInvaderRows     = 5;
constexpr int   kInvaderColumns  = 11;
constexpr float kInvaderSpacingX = 16.0f;  // Distance between invader cells
constexpr float kInvaderSpacingY = 16.0f;

// Top-left corner of the formation. Starts horizontally centered.
constexpr float kInvaderStartX = (kLogicalWidth - kInvaderColumns * kInvaderSpacingX) / 2.0f;
constexpr float kInvaderStartY = 40.0f;  // Leaves room for the score at the top

constexpr float kInvaderStepX     = 2.0f;  // Pixels moved sideways per step
constexpr float kInvaderDropY     = 8.0f;  // Pixels moved down at the screen edge
constexpr float kFormationMargin  = 4.0f;  // Min distance from the screen edge

// Time between formation steps: slow with a full formation, fast with one invader left.
constexpr double kStepIntervalSlow = 0.8;   // Seconds
constexpr double kStepIntervalFast = 0.03;  // Seconds

// Collision box of an invader, relative to the top-left of its 16x16 sprite cell.
// It is smaller than the cell because the sprites have transparent margins.
constexpr float kInvaderHitboxOffsetX = 2.0f;
constexpr float kInvaderHitboxOffsetY = 4.0f;
constexpr float kInvaderHitboxWidth   = 12.0f;
constexpr float kInvaderHitboxHeight  = 8.0f;
}  // namespace Config

