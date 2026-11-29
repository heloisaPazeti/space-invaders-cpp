#include <cstddef>

#include "Invader.h"

#include "Config.h"
#include "Renderer.h"
#include "Sprites.h"
#include "Texture.h"

Invader::Invader(float x, float y, int type)
    : x_(x), y_(y), type_(type) {}

void Invader::move(float dx, float dy) {
    x_ += dx;
    y_ += dy;
}

SDL_FRect Invader::hitbox() const {
    return SDL_FRect{x_ + Config::kInvaderHitboxOffsetX,
                     y_ + Config::kInvaderHitboxOffsetY,
                     Config::kInvaderHitboxWidth,
                     Config::kInvaderHitboxHeight};
}

void Invader::render(Renderer& renderer, const Texture& spriteSheet, int frame) const {
    if (!alive_) return;
    renderer.drawTexture(spriteSheet, Sprites::invaderFrame(type_, frame), x_, y_);
}

// Fails to compile if we add an invader type to the sprite sheet but forget its points.
static_assert(Config::kInvaderPoints.size() == static_cast<std::size_t>(Sprites::kInvaderTypes),
              "Config::kInvaderPoints needs one entry per invader type");

int Invader::points() const {
    return Config::kInvaderPoints[static_cast<std::size_t>(type_)];
}
