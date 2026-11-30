#pragma once

#include <optional>
#include <random>
#include <vector>

#include "Barrier.h"
#include "Bullet.h"
#include "Config.h"
#include "Explosion.h"
#include "Input.h"
#include "InvaderGrid.h"
#include "Player.h"
#include "Renderer.h"
#include "Texture.h"
#include "Ufo.h"
#include "Audio.h"

// What the game is doing right now.
enum class GameState {
    Playing,      // Normal gameplay
    WaveCleared,  // All invaders dead; waiting for Enter to start the next wave
    GameOver,     // Out of lives, or the invaders reached the player; Enter restarts
};

// A short-lived label showing the points just earned, like "300".
struct ScorePopup {
    float  x;         // Center of the label
    float  y;
    int    points;
    double timeLeft;  // Seconds until it disappears
};

// Owns every game object and runs the main loop.
class Game {
public:
    Game();

    // Runs until the player quits. Blocks.
    void run();

private:
    void processEvents();
    void update(double deltaTime);
    void render();

    void updatePlaying(double deltaTime);
    void updateInvaderShooting(double deltaTime);
    void updateUfo(double deltaTime);
    void updateEffects(double deltaTime);
    void spawnPlayerBullet();
    void spawnInvaderBullet();
    void spawnUfo();
    void createBarriers();
    void removeUfo();
    void handleCollisions();
    void updateGameState();

    void resetField();     // New invader grid, no bullets or effects left over
    void startNextWave();  // Keeps score and lives
    void restart();        // Back to the very beginning

    void renderHud();
    void renderOverlay();

    // Random number in [low, high].
    double randomInRange(double low, double high);

    // NOTE: member order matters. Members are destroyed in reverse order:
    // textures must die before the renderer, and SDL itself must die last.
    SdlContext  sdl_;
    Audio audio_;
    Renderer    renderer_;
    Texture     spriteSheet_;
    Texture     healthTexture_;
    BarrierSprite barrierSprite_;
    Input       input_;
    Player      player_;
    InvaderGrid invaderGrid_;

    std::vector<Barrier> barriers_;

    std::vector<Bullet> playerBullets_;
    std::vector<Bullet> invaderBullets_;

    // The UFO exists only while it is flying, hence std::optional.
    std::optional<Ufo> ufo_;
    double             ufoTimer_ = 0.0;  // Counts down while no UFO is flying

    std::vector<Explosion>  explosions_;
    std::vector<ScorePopup> popups_;

    std::mt19937 rng_{std::random_device{}()};
    double       invaderShotTimer_     = 0.0;
    double       nextInvaderShotDelay_ = Config::kInvaderShotDelayMax;

    unsigned stepSoundIndex_ = 0;

    GameState state_     = GameState::Playing;
    int       score_     = 0;
    int       lives_     = Config::kPlayerLives;
    int       waveIndex_ = 0;  // Zero-based; shown to the player as waveIndex_ + 1

    bool running_ = true;
};
