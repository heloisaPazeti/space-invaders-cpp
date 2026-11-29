#include "Explosion.h"

#include <algorithm>

#include "Config.h"
#include "Renderer.h"
#include "Sprites.h"
#include "Texture.h"

Explosion::Explosion(float centerX, float centerY)
    : x_(centerX - static_cast<float>(Sprites::kExplosionCellSize) / 2.0f),
      y_(centerY - static_cast<float>(Sprites::kExplosionCellSize) / 2.0f) {}

void Explosion::update(double deltaTime) {
    elapsed_ += deltaTime;
}

void Explosion::render(Renderer& renderer, const Texture& spriteSheet) const {
    // Which frame is visible depends only on how much time has passed.
    const int frame = std::min(static_cast<int>(elapsed_ / Config::kExplosionFrameTime),
                               Sprites::kExplosionFrameCount - 1);
    renderer.drawTexture(spriteSheet, Sprites::explosionFrame(frame), x_, y_);
}

bool Explosion::isFinished() const {
    return elapsed_ >= Config::kExplosionFrameTime * Sprites::kExplosionFrameCount;
}
