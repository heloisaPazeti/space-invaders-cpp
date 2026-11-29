#include "Player.h"

#include <algorithm>

#include "Config.h"
#include "Input.h"
#include "Renderer.h"
#include "Sprites.h"
#include "Texture.h"

namespace {
constexpr float kWidth  = static_cast<float>(Sprites::kPlayer.w);
constexpr float kHeight = static_cast<float>(Sprites::kPlayer.h);
}  // namespace

Player::Player()
    : x_((Config::kLogicalWidth - kWidth) / 2.0f),
      y_(Config::kPlayerStartY) {}

void Player::update(double deltaTime, const Input& input) {
    float direction = 0.0f;
    if (input.isHeld(SDL_SCANCODE_LEFT)  || input.isHeld(SDL_SCANCODE_A)) direction -= 1.0f;
    if (input.isHeld(SDL_SCANCODE_RIGHT) || input.isHeld(SDL_SCANCODE_D)) direction += 1.0f;

    x_ += direction * Config::kPlayerSpeed * static_cast<float>(deltaTime);
    x_ = std::clamp(x_, 0.0f, Config::kLogicalWidth - kWidth);

    if (invulnerableTimer_ > 0.0) {
        invulnerableTimer_ -= deltaTime;
    }
}

void Player::render(Renderer& renderer, const Texture& spriteSheet) const {
    // While protected, blink: hide the sprite every other "blink interval".
    if (isInvulnerable()) {
        const int blinkPhase = static_cast<int>(invulnerableTimer_ / Config::kPlayerBlinkInterval);
        if (blinkPhase % 2 == 0) return;
    }
    renderer.drawTexture(spriteSheet, Sprites::kPlayer, x_, y_);
}

void Player::hit() {
    invulnerableTimer_ = Config::kPlayerInvulnerableTime;
}

float Player::centerX() const {
    return x_ + kWidth / 2.0f;
}

float Player::top() const {
    return y_;
}

SDL_FRect Player::hitbox() const {
    return SDL_FRect{x_, y_, kWidth, kHeight};
}
