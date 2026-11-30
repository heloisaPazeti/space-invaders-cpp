#include "Game.h"

#include <algorithm>
#include <chrono>
#include <string>

#include "Collision.h"
#include "Config.h"
#include "Sprites.h"
#include "Text.h"

namespace {

// Builds the full path of an asset, relative to the executable.
std::string assetPath(const std::string& fileName) {
    char* basePath = SDL_GetBasePath();  // Ends with a path separator
    std::string result = (basePath != nullptr) ? basePath : "./";
    SDL_free(basePath);
    return result + "assets/" + fileName;
}

// 42 -> "00042"
std::string padScore(int score) {
    std::string digits = std::to_string(score);
    if (digits.size() < 5) {
        digits.insert(0, 5 - digits.size(), '0');
    }
    return digits;
}

struct Point {
    float x;
    float y;
};

Point centerOf(const SDL_FRect& box) {
    return Point{box.x + box.w / 2.0f, box.y + box.h / 2.0f};
}

}  // namespace

Game::Game()
    : renderer_("Space Invaders",
                Config::kLogicalWidth, Config::kLogicalHeight, Config::kWindowScale),
      spriteSheet_(renderer_.native(), assetPath("SpaceInvaders.png")),
      healthTexture_(renderer_.native(), assetPath("SpaceInvaders_Health.png")),
      barrierSprite_(BarrierSprite::loadFromSheet(assetPath("SpaceInvaders.png"), Sprites::kBarrier)) {
    createBarriers();
    ufoTimer_ = randomInRange(Config::kUfoDelayMin, Config::kUfoDelayMax);
}

void Game::run() {
    using Clock = std::chrono::steady_clock;

    auto previousTime = Clock::now();
    double accumulator = 0.0;

    while (running_) {
        const auto currentTime = Clock::now();
        double frameTime = std::chrono::duration<double>(currentTime - previousTime).count();
        previousTime = currentTime;

        frameTime = std::min(frameTime, Config::kMaxFrameTime);
        accumulator += frameTime;

        processEvents();

        while (accumulator >= Config::kFixedTimeStep) {
            update(Config::kFixedTimeStep);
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

void Game::update(double deltaTime) {
    if (input_.wasPressed(SDL_SCANCODE_M)) {
        audio_.toggleMute();
    }

    // Effects keep animating in every state, so the last explosion
    // is not frozen when the wave ends.
    updateEffects(deltaTime);

    switch (state_) {
        case GameState::Playing:
            updatePlaying(deltaTime);
            break;
        case GameState::WaveCleared:
            if (input_.wasPressed(SDL_SCANCODE_RETURN)) startNextWave();
            break;
        case GameState::GameOver:
            if (input_.wasPressed(SDL_SCANCODE_RETURN)) restart();
            break;
    }
}

void Game::updatePlaying(double deltaTime) {
    player_.update(deltaTime, input_);

    if (invaderGrid_.update(deltaTime) > 0) {
        // The marching beat: four notes in a repeating cycle, one per formation step.
        audio_.play(Audio::stepSound(stepSoundIndex_++));
    }

    updateUfo(deltaTime);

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

    const auto isSpent = [](const Bullet& bullet) {
        return bullet.isOffscreen() || bullet.isDestroyed();
    };
    std::erase_if(playerBullets_, isSpent);
    std::erase_if(invaderBullets_, isSpent);

    updateGameState();
}

void Game::updateInvaderShooting(double deltaTime) {
    invaderShotTimer_ += deltaTime;
    if (invaderShotTimer_ < nextInvaderShotDelay_) return;

    invaderShotTimer_ = 0.0;
    nextInvaderShotDelay_ = randomInRange(Config::kInvaderShotDelayMin,
                                          Config::kInvaderShotDelayMax);

    if (invaderBullets_.size() < Config::kMaxInvaderBullets) {
        spawnInvaderBullet();
    }
}

void Game::updateUfo(double deltaTime) {
    if (ufo_) {
        ufo_->update(deltaTime);
        if (ufo_->isOffscreen()) {
            removeUfo();
        }
        return;  // Only one UFO at a time; the timer waits until it is gone
    }

    ufoTimer_ -= deltaTime;
    if (ufoTimer_ > 0.0) return;

    ufoTimer_ = randomInRange(Config::kUfoDelayMin, Config::kUfoDelayMax);
    if (invaderGrid_.aliveCount() >= Config::kUfoMinInvadersAlive) {
        spawnUfo();
    }
}

void Game::updateEffects(double deltaTime) {
    for (Explosion& explosion : explosions_) {
        explosion.update(deltaTime);
    }
    std::erase_if(explosions_, [](const Explosion& explosion) {
        return explosion.isFinished();
    });

    for (ScorePopup& popup : popups_) {
        popup.timeLeft -= deltaTime;
    }
    std::erase_if(popups_, [](const ScorePopup& popup) {
        return popup.timeLeft <= 0.0;
    });
}

void Game::spawnPlayerBullet() {
    const SDL_Rect& sprite = Sprites::kPlayerBullet;

    const float x = player_.centerX() - static_cast<float>(sprite.w) / 2.0f;
    const float y = player_.top() - static_cast<float>(sprite.h);

    playerBullets_.emplace_back(x, y, -Config::kPlayerBulletSpeed, sprite);
    audio_.play(Sound::PlayerShoot);
}

void Game::spawnInvaderBullet() {
    const std::vector<const Invader*> shooters = invaderGrid_.shooters();
    if (shooters.empty()) return;

    std::uniform_int_distribution<std::size_t> pick(0, shooters.size() - 1);
    const SDL_FRect box = shooters[pick(rng_)]->hitbox();

    const SDL_Rect& sprite = Sprites::kInvaderBullet;

    const float x = box.x + box.w / 2.0f - static_cast<float>(sprite.w) / 2.0f;
    const float y = box.y + box.h;

    invaderBullets_.emplace_back(x, y, Config::kInvaderBulletSpeed, sprite);
}

void Game::spawnUfo() {
    const int direction = (rng_() % 2 == 0) ? 1 : -1;

    std::uniform_int_distribution<std::size_t> pick(0, Config::kUfoPoints.size() - 1);
    const int points = Config::kUfoPoints[pick(rng_)];

    ufo_.emplace(direction, points);
    audio_.startLoop(Sound::UfoFlying);
}

void Game::createBarriers() {
    barriers_.clear();

    // Spread the barriers evenly: equal gaps between them and at both screen edges.
    const float barrierWidth = static_cast<float>(barrierSprite_.width());
    const float totalWidth   = static_cast<float>(Config::kBarrierCount) * barrierWidth;
    const float gap = (static_cast<float>(Config::kLogicalWidth) - totalWidth) /
                      static_cast<float>(Config::kBarrierCount + 1);

    for (int i = 0; i < Config::kBarrierCount; ++i) {
        const float x = gap + static_cast<float>(i) * (barrierWidth + gap);
        barriers_.emplace_back(x, Config::kBarrierY, barrierSprite_);
    }
}

void Game::handleCollisions() {
    // Invaders crush any barrier pixel they walk over.
    for (const Invader& invader : invaderGrid_.invaders()) {
        if (!invader.isAlive()) continue;
        for (Barrier& barrier : barriers_) {
            barrier.eraseInside(invader.hitbox());
        }
    }

    // Bullets from both sides bite chunks out of the barriers. This runs first:
    // a barrier is always between a bullet and its target, so it absorbs the
    // bullet before the checks below can see it.
    for (std::vector<Bullet>* bullets : {&playerBullets_, &invaderBullets_}) {
        for (Bullet& bullet : *bullets) {
            for (Barrier& barrier : barriers_) {
                if (barrier.hitByBullet(bullet, rng_)) {
                    bullet.destroy();
                    break;
                }
            }
        }
    }

    // Player bullets vs invaders and the UFO.
    for (Bullet& bullet : playerBullets_) {
        if (bullet.isDestroyed()) continue;  // Already absorbed by a barrier

        for (Invader& invader : invaderGrid_.invaders()) {
            if (!invader.isAlive()) continue;

            if (Collision::intersects(bullet.hitbox(), invader.hitbox())) {
                const Point center = centerOf(invader.hitbox());
                explosions_.emplace_back(center.x, center.y);

                audio_.play(Sound::InvaderKilled);                 // NEW
                score_ += invader.points();
                invader.kill();
                bullet.destroy();
                break;  // One bullet kills at most one invader
            }
        }
        if (bullet.isDestroyed()) continue;  // Already used on an invader

        if (ufo_ && Collision::intersects(bullet.hitbox(), ufo_->hitbox())) {
            const Point center = centerOf(ufo_->hitbox());
            explosions_.emplace_back(center.x, center.y);
            popups_.push_back(ScorePopup{center.x, center.y, ufo_->points(), Config::kPopupDuration});

            score_ += ufo_->points();
            audio_.play(Sound::UfoKilled);                         // NEW
            removeUfo();  // The UFO is gone: read what we need from it BEFORE this line
            bullet.destroy();
        }
    }

    // Invader bullets vs player.
    const SDL_FRect playerBox = player_.hitbox();
    for (Bullet& bullet : invaderBullets_) {
        if (bullet.isDestroyed()) continue;  // Already absorbed by a barrier

        if (Collision::intersects(bullet.hitbox(), playerBox)) {
            bullet.destroy();  // The bullet is always spent, even if the player is protected

            if (!player_.isInvulnerable()) {
                const Point center = centerOf(playerBox);
                explosions_.emplace_back(center.x, center.y);

                audio_.play(Sound::PlayerHit);                     // NEW
                --lives_;
                player_.hit();
            }
        }
    }
}

void Game::updateGameState() {
    // Defeat is checked first: if the last invader dies on the same frame
    // the player does, the player still loses.
    if (lives_ <= 0 || invaderGrid_.hasReachedY(player_.top())) {
        state_ = GameState::GameOver;
        removeUfo();  // Do not leave the siren running over the game over screen
        audio_.play(Sound::GameOver);
    } else if (invaderGrid_.aliveCount() == 0) {
        state_ = GameState::WaveCleared;
        removeUfo();
        audio_.play(Sound::WaveCleared);
    }
}

void Game::resetField() {
    // Assigning a fresh object replaces the old grid completely.
    invaderGrid_ = InvaderGrid(waveIndex_);
    createBarriers();  // Barriers are rebuilt on every new wave and on restart
    playerBullets_.clear();
    invaderBullets_.clear();
    explosions_.clear();
    popups_.clear();
    removeUfo();
    stepSoundIndex_       = 0;
    ufoTimer_             = randomInRange(Config::kUfoDelayMin, Config::kUfoDelayMax);
    invaderShotTimer_     = 0.0;
    nextInvaderShotDelay_ = Config::kInvaderShotDelayMax;
    state_ = GameState::Playing;
}

void Game::startNextWave() {
    ++waveIndex_;
    resetField();  // Score and lives are kept
}

void Game::restart() {
    score_     = 0;
    lives_     = Config::kPlayerLives;
    waveIndex_ = 0;
    player_    = Player();
    resetField();
}

void Game::removeUfo() {
    ufo_.reset();
    audio_.stopLoop(Sound::UfoFlying);  // Harmless if the siren was not playing
}

double Game::randomInRange(double low, double high) {
    return std::uniform_real_distribution<double>(low, high)(rng_);
}

void Game::render() {
    renderer_.clear();

    if (ufo_) {
        ufo_->render(renderer_, spriteSheet_);
    }
    for (const Barrier& barrier : barriers_) {
        barrier.render(renderer_);
    }
    invaderGrid_.render(renderer_, spriteSheet_);
    player_.render(renderer_, spriteSheet_);

    for (const Bullet& bullet : playerBullets_) {
        bullet.render(renderer_, spriteSheet_);
    }
    for (const Bullet& bullet : invaderBullets_) {
        bullet.render(renderer_, spriteSheet_);
    }

    for (const Explosion& explosion : explosions_) {
        explosion.render(renderer_, spriteSheet_);
    }

    // Score labels such as "300", centered where the UFO died.
    constexpr int kPopupScale = 1;
    for (const ScorePopup& popup : popups_) {
        const std::string text = std::to_string(popup.points);
        const float width = static_cast<float>(Text::width(text, kPopupScale));
        Text::draw(renderer_, text, popup.x - width / 2.0f, popup.y - 2.5f,
                   kPopupScale, Text::kCream);
    }

    renderHud();
    renderOverlay();

    renderer_.present();
}

void Game::renderHud() {
    constexpr int kTextScale = 2;

    // Score, top left.
    Text::draw(renderer_, "SCORE " + padScore(score_),
               Config::kHudMargin, 3.0f, kTextScale, Text::kCream);

    // Lives, top right, as the health bar sprite. Frame 0 is full, frame 5 is empty.
    const int frame = Config::kPlayerLives - std::clamp(lives_, 0, Config::kPlayerLives);
    const float barX = static_cast<float>(Config::kLogicalWidth - Sprites::kHealthFrameWidth) - Config::kHudMargin;
    renderer_.drawTexture(healthTexture_, Sprites::healthFrame(frame), barX, 0.0f);

    // Wave number, bottom left.
    const float waveY = static_cast<float>(Config::kLogicalHeight) - 5.0f * kTextScale - Config::kHudMargin;
    Text::draw(renderer_, "WAVE " + std::to_string(waveIndex_ + 1),
               Config::kHudMargin, waveY, kTextScale, Text::kGreen);
}

void Game::renderOverlay() {
    constexpr int kTextScale = 2;

    switch (state_) {
        case GameState::Playing:
            break;
        case GameState::WaveCleared:
            Text::drawCentered(renderer_, "WAVE CLEARED", 100.0f, kTextScale, Text::kGreen);
            Text::drawCentered(renderer_, "PRESS ENTER", 120.0f, kTextScale, Text::kCream);
            break;
        case GameState::GameOver:
            Text::drawCentered(renderer_, "GAME OVER", 100.0f, kTextScale, Text::kGreen);
            Text::drawCentered(renderer_, "PRESS ENTER", 120.0f, kTextScale, Text::kCream);
            break;
    }
}
