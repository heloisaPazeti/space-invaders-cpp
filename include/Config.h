#pragma once

#include <cstddef>
#include <array>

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

constexpr int    kPlayerLives  = 5;  // Matches the 5 segments of the health bar sprite

constexpr double kPlayerInvulnerableTime = 1.5;  // Seconds of protection after being hit
constexpr double kPlayerBlinkInterval    = 0.1;  // Blink speed while protected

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

// Points for killing an invader, indexed by invader type (the sprite sheet row).
constexpr std::array<int, 5> kInvaderPoints{20, 30, 10, 10, 20};

// --- Waves -----------------------------------------------------------------
// Every new wave starts a bit lower and moves a bit faster.
constexpr float  kWaveStartOffsetY    = 8.0f;  // Extra starting height per wave
constexpr int    kMaxWaveStartOffsets = 4;     // Cap, so it never starts on top of the player
constexpr double kWaveSpeedupPerWave  = 0.08;  // Step interval shrinks by 8% per wave
constexpr double kMinWaveSpeedFactor  = 0.5;   // ...but never below 50% of the original

// --- Barriers --------------------------------------------------------------
constexpr int   kBarrierCount       = 4;
constexpr float kBarrierY           = 186.0f;  // Between the invaders and the player
constexpr int   kBarrierBlastRadius = 3;       // Pixels erased around a bullet impact

// --- UFO (bonus ship) ------------------------------------------------------
constexpr float  kUfoY        = 22.0f;  // Flies just under the HUD
constexpr float  kUfoSpeed    = 40.0f;  // Pixels per second
constexpr double kUfoDelayMin = 15.0;   // Seconds between UFOs (counted from when the last one left)
constexpr double kUfoDelayMax = 25.0;
constexpr std::size_t kUfoMinInvadersAlive = 8;  // No UFO when the formation is almost dead

// Bonus for shooting the UFO. One value is picked at random when the UFO appears.
constexpr std::array<int, 4> kUfoPoints{50, 100, 150, 300};

// --- Visual effects --------------------------------------------------------
constexpr double kExplosionFrameTime = 0.12;  // Seconds each explosion frame is shown
constexpr double kPopupDuration      = 0.8;   // Seconds a "+300" style label stays on screen

// --- HUD -------------------------------------------------------------------
constexpr float kHudMargin = 4.0f;
}  // namespace Config

