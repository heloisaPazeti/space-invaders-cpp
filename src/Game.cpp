
#include "Game.h"
#include "Config.h"
#include "Sprites.h"
#include "Collision.h"

#include <algorithm>
#include <chrono>
#include <string>


namespace {

// Builds the full path of an asset. The path is relative to the executable
// (not to the current working directory), so the game works no matter where
// you launch it from.
std::string assetPath(const std::string& fileName) {
    char* basePath = SDL_GetBasePath();  // Ends with a path separator
    std::string result = (basePath != nullptr) ? basePath : "./";
    SDL_free(basePath);
    return result + "assets/" + fileName;
}

}  // namespace

Game::Game()
    : renderer_("Space Invaders",
                Config::kLogicalWidth, Config::kLogicalHeight, Config::kWindowScale),
      spriteSheet_(renderer_.native(), assetPath("SpaceInvaders.png")) {}

void Game::run() {
    using Clock = std::chrono::steady_clock;

    // Fixed timestep loop ("Fix Your Timestep" pattern):
    // logic always advances in identical 1/60 s steps, while rendering happens
    // as often as the display allows. This keeps the game deterministic.
    auto previousTime = Clock::now();
    double accumulator = 0.0;

    while (running_) {
        const auto currentTime = Clock::now();
        double frameTime = std::chrono::duration<double>(currentTime - previousTime).count();
        previousTime = currentTime;

        // If the game stalled (window drag, breakpoint...), don't try to catch up forever.
        frameTime = std::min(frameTime, Config::kMaxFrameTime);
        accumulator += frameTime;

        processEvents();

        // Run as many fixed steps as the elapsed time requires (possibly zero).
        while (accumulator >= Config::kFixedTimeStep) {
            update(Config::kFixedTimeStep);

            // A "just pressed" key must be seen by exactly one update, so we
            // clear it after each step. If this frame ran zero updates, the
            // press stays pending until the next update runs.
            input_.clearPressed();

            accumulator -= Config::kFixedTimeStep;
        }

        render();
    }
}

void Game::processEvents() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        input_.handleEvent(event);
    }

    if (input_.quitRequested() || input_.wasPressed(SDL_SCANCODE_ESCAPE)) {
        running_ = false;
    }
}

void Game::spawnPlayerBullet() {
    const SDL_Rect& sprite = Sprites::kPlayerBullet;

    // Center the bullet horizontally on the cannon, and place it just above it.
    const float x = player_.centerX() - static_cast<float>(sprite.w) / 2.0f;
    const float y = player_.top() - static_cast<float>(sprite.h);

    // Negative velocity = moving up the screen.
    playerBullets_.emplace_back(x, y, -Config::kPlayerBulletSpeed, sprite);
}

void Game::update(double deltaTime) {
    player_.update(deltaTime, input_);
    invaderGrid_.update(deltaTime);

    // Space fires, but only if the player has not used up all its bullets.
    if (input_.wasPressed(SDL_SCANCODE_SPACE) &&
        playerBullets_.size() < Config::kMaxPlayerBullets) {
        spawnPlayerBullet();
    }

    updateInvaderShooting(deltaTime);

    for (Bullet& bullet : playerBullets_) {
        bullet.update(deltaTime);
    }
    for (Bullet& bullet : invaderBullets_) {
        bullet.update(deltaTime);
    }

    handleCollisions();

    // Remove bullets that left the screen or hit something. We do this last,
    // after every loop above: erasing while iterating invalidates iterators.
    const auto isSpent = [](const Bullet& bullet) {
        return bullet.isOffscreen() || bullet.isDestroyed();
    };
    std::erase_if(playerBullets_, isSpent);
    std::erase_if(invaderBullets_, isSpent);
}

void Game::updateInvaderShooting(double deltaTime) {
    invaderShotTimer_ += deltaTime;
    if (invaderShotTimer_ < nextInvaderShotDelay_) return;

    // Time to shoot: restart the timer and pick a new random delay.
    invaderShotTimer_ = 0.0;
    nextInvaderShotDelay_ = std::uniform_real_distribution<double>(
        Config::kInvaderShotDelayMin, Config::kInvaderShotDelayMax)(rng_);

    if (invaderBullets_.size() < Config::kMaxInvaderBullets) {
        spawnInvaderBullet();
    }
}

void Game::spawnInvaderBullet() {
    const std::vector<const Invader*> shooters = invaderGrid_.shooters();
    if (shooters.empty()) return;

    // Pick one of the allowed shooters at random.
    std::uniform_int_distribution<std::size_t> pick(0, shooters.size() - 1);
    const SDL_FRect box = shooters[pick(rng_)]->hitbox();

    const SDL_Rect& sprite = Sprites::kInvaderBullet;

    // Start centered under the invader's body.
    const float x = box.x + box.w / 2.0f - static_cast<float>(sprite.w) / 2.0f;
    const float y = box.y + box.h;

    // Positive velocity = moving down the screen.
    invaderBullets_.emplace_back(x, y, Config::kInvaderBulletSpeed, sprite);
}

void Game::handleCollisions() {
    // Player bullets vs invaders.
    for (Bullet& bullet : playerBullets_) {
        for (Invader& invader : invaderGrid_.invaders()) {
            if (!invader.isAlive()) continue;

            if (Collision::intersects(bullet.hitbox(), invader.hitbox())) {
                invader.kill();
                bullet.destroy();
                break;  // One bullet kills at most one invader
            }
        }
    }

    // Invader bullets vs player.
    const SDL_FRect playerBox = player_.hitbox();
    for (Bullet& bullet : invaderBullets_) {
        if (Collision::intersects(bullet.hitbox(), playerBox)) {
            bullet.destroy();
            // TODO (next part): the player loses a life here.
        }
    }
}

void Game::render() {
    renderer_.clear();

    invaderGrid_.render(renderer_, spriteSheet_);
    player_.render(renderer_, spriteSheet_);

    for (const Bullet& bullet : playerBullets_) {
        bullet.render(renderer_, spriteSheet_);
    }
    for (const Bullet& bullet : invaderBullets_) {
        bullet.render(renderer_, spriteSheet_);
    }

    renderer_.present();
}
