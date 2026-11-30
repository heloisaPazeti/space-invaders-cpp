#include "InvaderGrid.h"

#include <algorithm>
#include <array>

#include "Config.h"

namespace {

// Which sprite sheet row (invader type) is used by each formation row,
// from the top row to the bottom row. Reorder these numbers to taste.
constexpr std::array<int, Config::kInvaderRows> kRowTypes{1, 0, 4, 2, 3};

}  // namespace

InvaderGrid::InvaderGrid(int waveIndex) {
    // Each wave starts a little lower (up to a cap) and steps a little faster.
    const int   offsets = std::min(waveIndex, Config::kMaxWaveStartOffsets);
    const float startY  = Config::kInvaderStartY + static_cast<float>(offsets) * Config::kWaveStartOffsetY;
    speedFactor_ = std::max(Config::kMinWaveSpeedFactor,
                            1.0 - static_cast<double>(waveIndex) * Config::kWaveSpeedupPerWave);

    invaders_.reserve(Config::kInvaderRows * Config::kInvaderColumns);

    for (int row = 0; row < Config::kInvaderRows; ++row) {
        for (int column = 0; column < Config::kInvaderColumns; ++column) {
            const float x = Config::kInvaderStartX + static_cast<float>(column) * Config::kInvaderSpacingX;
            const float y = startY + static_cast<float>(row) * Config::kInvaderSpacingY;
            invaders_.emplace_back(x, y, kRowTypes[static_cast<std::size_t>(row)]);
        }
    }
}

int InvaderGrid::update(double deltaTime) {
    stepTimer_ += deltaTime;

    // 'while' (not 'if'): on late waves the interval can be shorter than one
    // update, and the formation must still keep up.
    const double interval = currentStepInterval();
    int steps = 0;
    while (stepTimer_ >= interval) {
        stepTimer_ -= interval;
        step();
        ++steps;
    }
    return steps;
}

bool InvaderGrid::hasReachedY(float y) const {
    return std::any_of(invaders_.begin(), invaders_.end(), [y](const Invader& invader) {
        if (!invader.isAlive()) return false;
        const SDL_FRect box = invader.hitbox();
        return box.y + box.h >= y;
    });
}

double InvaderGrid::currentStepInterval() const {
    const double aliveRatio = static_cast<double>(aliveCount()) /
                              static_cast<double>(invaders_.size());
    const double baseInterval = Config::kStepIntervalFast +
                                (Config::kStepIntervalSlow - Config::kStepIntervalFast) * aliveRatio;
    return baseInterval * speedFactor_;
}

void InvaderGrid::render(Renderer& renderer, const Texture& spriteSheet) const {
    for (const Invader& invader : invaders_) {
        invader.render(renderer, spriteSheet, animationFrame_);
    }
}

std::size_t InvaderGrid::aliveCount() const {
    return static_cast<std::size_t>(
        std::count_if(invaders_.begin(), invaders_.end(),
                      [](const Invader& invader) { return invader.isAlive(); }));
}

std::vector<const Invader*> InvaderGrid::shooters() const {
    std::vector<const Invader*> result;

    for (int column = 0; column < Config::kInvaderColumns; ++column) {
        // Walk up the column starting from the bottom row; stop at the first living invader.
        for (int row = Config::kInvaderRows - 1; row >= 0; --row) {
            // The invaders are stored row by row, so this is the index of (row, column).
            const auto index = static_cast<std::size_t>(row * Config::kInvaderColumns + column);
            if (invaders_[index].isAlive()) {
                result.push_back(&invaders_[index]);
                break;
            }
        }
    }
    return result;
}

void InvaderGrid::step() {
    // The walking animation flips on every step, like in the arcade.
    animationFrame_ = 1 - animationFrame_;

    const float dx = static_cast<float>(direction_) * Config::kInvaderStepX;

    if (wouldHitEdge(dx)) {
        // Instead of going sideways, drop down and turn around.
        direction_ = -direction_;
        moveAll(0.0f, Config::kInvaderDropY);
    } else {
        moveAll(dx, 0.0f);
    }
}

bool InvaderGrid::wouldHitEdge(float dx) const {
    // Only living invaders count: when the outermost column dies,
    // the formation is allowed to travel further.
    for (const Invader& invader : invaders_) {
        if (!invader.isAlive()) continue;

        const SDL_FRect box = invader.hitbox();
        const float left  = box.x + dx;
        const float right = box.x + box.w + dx;

        if (left < Config::kFormationMargin ||
            right > static_cast<float>(Config::kLogicalWidth) - Config::kFormationMargin) {
            return true;
        }
    }
    return false;
}

void InvaderGrid::moveAll(float dx, float dy) {
    // Dead invaders move too, so every invader stays in its formation slot.
    for (Invader& invader : invaders_) {
        invader.move(dx, dy);
    }
}
