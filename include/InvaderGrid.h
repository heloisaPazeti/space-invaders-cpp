#pragma once

#include <cstddef>
#include <vector>

#include "Invader.h"

class Renderer;
class Texture;

// The whole invader formation. In the original game the invaders do not move
// smoothly: the whole group moves in small jumps, all at once, and the jumps
// get more frequent as invaders die. That is what this class implements.
class InvaderGrid {
public:
    // waveIndex is zero-based: 0 is the first wave. Later waves start lower
    // and move faster.
    explicit InvaderGrid(int waveIndex = 0);

    void update(double deltaTime);
    void render(Renderer& renderer, const Texture& spriteSheet) const;

    std::size_t aliveCount() const;

    // Access to the invaders (needed for collisions in the next part).
    std::vector<Invader>& invaders() { return invaders_; }
    const std::vector<Invader>& invaders() const { return invaders_; }

    // The invaders allowed to shoot: the lowest living invader of each column.
    // Like in the arcade, an invader never shoots through another one.
    // The pointers are only valid for as long as the grid exists and is not rebuilt.
    std::vector<const Invader*> shooters() const;

    // True if any living invader's bottom edge is at or below the given y.
    bool hasReachedY(float y) const;

private:
    void   step();                       // One jump of the whole formation
    bool   wouldHitEdge(float dx) const; // Would moving by dx leave the playfield?
    void   moveAll(float dx, float dy);
    double currentStepInterval() const;  // Seconds between steps right now


    std::vector<Invader> invaders_;
    int    direction_      = 1;    // +1 = moving right, -1 = moving left
    int    animationFrame_ = 0;    // 0 or 1, flips on every step
    double stepTimer_      = 0.0;  // Time accumulated since the last step
    double speedFactor_    = 1.0;  // Multiplies the step interval (smaller = faster)
};
