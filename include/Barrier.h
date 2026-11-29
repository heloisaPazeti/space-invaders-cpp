#pragma once

#include <SDL.h>

#include <cstdint>
#include <optional>
#include <random>
#include <string>
#include <vector>

class Bullet;
class Renderer;

// One pixel of a barrier: its color, and whether it is still standing.
struct BarrierPixel {
    std::uint8_t r;
    std::uint8_t g;
    std::uint8_t b;
    bool         solid;
};

// The pixels of an INTACT barrier, read once from the sprite sheet.
// Every Barrier starts as a copy of this shape.
class BarrierSprite {
public:
    BarrierSprite(int width, int height, std::vector<BarrierPixel> pixels);

    // Reads the pixels of 'region' from an image file.
    // Pixels with alpha > 0 become solid. Throws std::runtime_error on failure.
    static BarrierSprite loadFromSheet(const std::string& path, const SDL_Rect& region);

    int width() const { return width_; }
    int height() const { return height_; }
    const std::vector<BarrierPixel>& pixels() const { return pixels_; }

private:
    int                       width_;
    int                       height_;
    std::vector<BarrierPixel> pixels_;
};

// A destructible shield. Damage is tracked per pixel.
class Barrier {
public:
    Barrier(float x, float y, const BarrierSprite& shape);

    void render(Renderer& renderer) const;

    // If the bullet touches a solid pixel, bites a chunk out of the barrier
    // and returns true (the caller must then destroy the bullet).
    bool hitByBullet(const Bullet& bullet, std::mt19937& rng);

    // Erases every pixel inside the box (used for invaders walking through).
    void eraseInside(const SDL_FRect& box);

    std::size_t solidPixelCount() const;

private:
    // Inclusive pixel coordinates, relative to the barrier's top-left corner.
    struct PixelRange {
        int left;
        int top;
        int right;
        int bottom;
    };

    // Which pixels of this barrier a box (in screen coordinates) overlaps, if any.
    std::optional<PixelRange> overlap(const SDL_FRect& box) const;

    void erodeAround(int centerX, int centerY, std::mt19937& rng);

    BarrierPixel&       pixelAt(int x, int y)       { return pixels_[static_cast<std::size_t>(y * width_ + x)]; }
    const BarrierPixel& pixelAt(int x, int y) const { return pixels_[static_cast<std::size_t>(y * width_ + x)]; }

    float                     x_;
    float                     y_;
    int                       width_;
    int                       height_;
    std::vector<BarrierPixel> pixels_;
};
