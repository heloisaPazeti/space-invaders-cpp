#pragma once

#include <vector>
#include <random>

#include "Bullet.h"
#include "Input.h"
#include "Player.h"
#include "Renderer.h"
#include "Texture.h"
#include "InvaderGrid.h"
#include "Config.h"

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

    void spawnPlayerBullet();

    void updateInvaderShooting(double deltaTime);
    void spawnInvaderBullet();
    void handleCollisions();

    // NOTE: member order matters. Members are destroyed in reverse order:
    // textures must die before the renderer, and SDL itself must die last.
    SdlContext sdl_;
    Renderer   renderer_;
    Texture    spriteSheet_;
    Input      input_;
    Player     player_;
    InvaderGrid invaderGrid_;

    std::vector<Bullet> playerBullets_;
    std::vector<Bullet> invaderBullets_;

    // Invader shooting: a random delay between shots.
    std::mt19937 rng_{std::random_device{}()};
    double       invaderShotTimer_     = 0.0;
    double       nextInvaderShotDelay_ = Config::kInvaderShotDelayMax;

    bool running_ = true;
};
