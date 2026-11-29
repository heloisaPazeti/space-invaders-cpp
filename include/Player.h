#pragma once

#include <SDL.h>

class Input;
class Renderer;
class Texture;

class Player {
public:
    Player();

    void update(double deltaTime, const Input& input);
    void render(Renderer& renderer, const Texture& spriteSheet) const;

    // Called when the player is hit: starts a short period of protection.
    void hit();
    bool isInvulnerable() const { return invulnerableTimer_ > 0.0; }

    float centerX() const;
    float top() const;
    SDL_FRect hitbox() const;

private:
    float  x_;
    float  y_;
    double invulnerableTimer_ = 0.0;  // Seconds of protection left
};
