#pragma once

#include <SDL.h>

class Renderer;
class Texture;

// A single invader. It only knows its own position and appearance;
// the formation behavior (moving together, speeding up) lives in InvaderGrid.
class Invader {
public:
    // (x, y) is the top-left corner of the invader's 16x16 sprite cell.
    // 'type' selects which row of the sprite sheet is used (0 to 4).
    Invader(float x, float y, int type);

    void move(float dx, float dy);
    void kill() { alive_ = false; }

    bool isAlive() const { return alive_; }
    int  type() const { return type_; }

    // Collision box in screen coordinates.
    SDL_FRect hitbox() const;

    // frame is 0 or 1 (animation frame). Dead invaders are not drawn.
    void render(Renderer& renderer, const Texture& spriteSheet, int frame) const;

    int  points() const;  // Score awarded for killing this invader

private:
    float x_;
    float y_;
    int   type_;
    bool  alive_ = true;
};
