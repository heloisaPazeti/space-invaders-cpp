#pragma once

#include <SDL.h>

class Renderer;
class Texture;

// The bonus ship that crosses the top of the screen now and then.
class Ufo {
public:
    // direction: +1 = enters from the left, -1 = enters from the right.
    // points: the bonus awarded if the player shoots it.
    Ufo(int direction, int points);

    void update(double deltaTime);
    void render(Renderer& renderer, const Texture& spriteSheet) const;

    // True once it has fully left the screen on the far side.
    bool isOffscreen() const;

    SDL_FRect hitbox() const;
    int points() const { return points_; }

private:
    float x_;
    float velocityX_;
    int   points_;
};
