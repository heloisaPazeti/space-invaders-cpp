#include "Ufo.h"

#include "Config.h"
#include "Renderer.h"
#include "Sprites.h"
#include "Texture.h"

namespace {
constexpr float kWidth  = static_cast<float>(Sprites::kUfo.w);
constexpr float kHeight = static_cast<float>(Sprites::kUfo.h);
}  // namespace

Ufo::Ufo(int direction, int points)
    // Start just outside the screen, on the side it enters from.
    : x_(direction > 0 ? -kWidth : static_cast<float>(Config::kLogicalWidth)),
      velocityX_(static_cast<float>(direction) * Config::kUfoSpeed),
      points_(points) {}

void Ufo::update(double deltaTime) {
    x_ += velocityX_ * static_cast<float>(deltaTime);
}

void Ufo::render(Renderer& renderer, const Texture& spriteSheet) const {
    renderer.drawTexture(spriteSheet, Sprites::kUfo, x_, Config::kUfoY);
}

bool Ufo::isOffscreen() const {
    return x_ > static_cast<float>(Config::kLogicalWidth) || x_ + kWidth < 0.0f;
}

SDL_FRect Ufo::hitbox() const {
    return SDL_FRect{x_, Config::kUfoY, kWidth, kHeight};
}
