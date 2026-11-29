#pragma once

class Renderer;
class Texture;

// A short, purely visual animation (no collision, no gameplay effect).
// It plays the explosion frames once and then reports that it is finished.
class Explosion {
public:
    // The explosion is centered on (centerX, centerY).
    Explosion(float centerX, float centerY);

    void update(double deltaTime);
    void render(Renderer& renderer, const Texture& spriteSheet) const;

    bool isFinished() const;

private:
    float  x_;  // Top-left corner of the 16x16 frame
    float  y_;
    double elapsed_ = 0.0;
};
