#include "Barrier.h"

#include <SDL_image.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>

#include "Bullet.h"
#include "Config.h"
#include "Renderer.h"

// --- BarrierSprite -----------------------------------------------------------

BarrierSprite::BarrierSprite(int width, int height, std::vector<BarrierPixel> pixels)
    : width_(width), height_(height), pixels_(std::move(pixels)) {}

BarrierSprite BarrierSprite::loadFromSheet(const std::string& path, const SDL_Rect& region) {
    // unique_ptr with a custom deleter: the surface is freed on every path out
    // of this function, including when we throw.
    using SurfacePtr = std::unique_ptr<SDL_Surface, decltype(&SDL_FreeSurface)>;

    SurfacePtr loaded(IMG_Load(path.c_str()), SDL_FreeSurface);
    if (!loaded) {
        throw std::runtime_error("Could not load '" + path + "': " + IMG_GetError());
    }

    // Convert to a layout we know: 4 bytes per pixel, in the order R, G, B, A.
    SurfacePtr rgba(SDL_ConvertSurfaceFormat(loaded.get(), SDL_PIXELFORMAT_RGBA32, 0),
                    SDL_FreeSurface);
    if (!rgba) {
        throw std::runtime_error(std::string("Could not convert image format: ") + SDL_GetError());
    }

    if (region.x < 0 || region.y < 0 ||
        region.x + region.w > rgba->w || region.y + region.h > rgba->h) {
        throw std::runtime_error("Barrier region is outside the image '" + path + "'");
    }

    const auto* bytes = static_cast<const std::uint8_t*>(rgba->pixels);
    std::vector<BarrierPixel> pixels;
    pixels.reserve(static_cast<std::size_t>(region.w * region.h));

    for (int y = 0; y < region.h; ++y) {
        // 'pitch' is the length of one image row in bytes (it can include padding).
        const std::uint8_t* row = bytes + (region.y + y) * rgba->pitch + region.x * 4;
        for (int x = 0; x < region.w; ++x) {
            const std::uint8_t* pixel = row + x * 4;
            pixels.push_back(BarrierPixel{pixel[0], pixel[1], pixel[2], pixel[3] > 0});
        }
    }

    return BarrierSprite(region.w, region.h, std::move(pixels));
}

// --- Barrier -----------------------------------------------------------------

Barrier::Barrier(float x, float y, const BarrierSprite& shape)
    : x_(x), y_(y), width_(shape.width()), height_(shape.height()), pixels_(shape.pixels()) {}

void Barrier::render(Renderer& renderer) const {
    // Draw each row as horizontal runs of same-colored pixels: one rectangle per
    // run instead of one per pixel keeps the number of draw calls low.
    for (int row = 0; row < height_; ++row) {
        int column = 0;
        while (column < width_) {
            const BarrierPixel& first = pixelAt(column, row);
            if (!first.solid) {
                ++column;
                continue;
            }

            int end = column + 1;
            while (end < width_) {
                const BarrierPixel& next = pixelAt(end, row);
                if (!next.solid || next.r != first.r || next.g != first.g || next.b != first.b) break;
                ++end;
            }

            renderer.fillRect(x_ + static_cast<float>(column), y_ + static_cast<float>(row),
                              static_cast<float>(end - column), 1.0f,
                              first.r, first.g, first.b);
            column = end;
        }
    }
}

std::optional<Barrier::PixelRange> Barrier::overlap(const SDL_FRect& box) const {
    // floor/ceil: a pixel counts as overlapped even if the box covers only part of it.
    const int left   = std::max(0, static_cast<int>(std::floor(box.x - x_)));
    const int top    = std::max(0, static_cast<int>(std::floor(box.y - y_)));
    const int right  = std::min(width_ - 1,  static_cast<int>(std::ceil(box.x + box.w - x_)) - 1);
    const int bottom = std::min(height_ - 1, static_cast<int>(std::ceil(box.y + box.h - y_)) - 1);

    if (left > right || top > bottom) return std::nullopt;
    return PixelRange{left, top, right, bottom};
}

bool Barrier::hitByBullet(const Bullet& bullet, std::mt19937& rng) {
    const std::optional<PixelRange> range = overlap(bullet.hitbox());
    if (!range) return false;

    // Scan starting from the side the bullet arrives from, so we find the
    // pixel it touches FIRST: a bullet going down meets the top of the barrier,
    // a bullet going up meets its bottom.
    const int rows = range->bottom - range->top + 1;
    for (int i = 0; i < rows; ++i) {
        const int row = bullet.movesDown() ? range->top + i : range->bottom - i;

        for (int column = range->left; column <= range->right; ++column) {
            if (pixelAt(column, row).solid) {
                erodeAround(column, row, rng);
                return true;
            }
        }
    }
    return false;  // The bullet is over empty pixels only (e.g. the notch)
}

void Barrier::eraseInside(const SDL_FRect& box) {
    const std::optional<PixelRange> range = overlap(box);
    if (!range) return;

    for (int row = range->top; row <= range->bottom; ++row) {
        for (int column = range->left; column <= range->right; ++column) {
            pixelAt(column, row).solid = false;
        }
    }
}

void Barrier::erodeAround(int centerX, int centerY, std::mt19937& rng) {
    const int radius       = Config::kBarrierBlastRadius;
    const int innerSquared = (radius - 1) * (radius - 1);
    const int outerSquared = radius * radius;
    std::bernoulli_distribution coinFlip(0.5);

    for (int y = centerY - radius; y <= centerY + radius; ++y) {
        for (int x = centerX - radius; x <= centerX + radius; ++x) {
            if (x < 0 || x >= width_ || y < 0 || y >= height_) continue;

            const int dx = x - centerX;
            const int dy = y - centerY;
            const int distanceSquared = dx * dx + dy * dy;

            // Inside the core of the circle: always erased.
            // On the rim: erased half of the time, which gives a ragged, bitten edge.
            if (distanceSquared <= innerSquared ||
                (distanceSquared <= outerSquared && coinFlip(rng))) {
                pixelAt(x, y).solid = false;
            }
        }
    }
}

std::size_t Barrier::solidPixelCount() const {
    return static_cast<std::size_t>(
        std::count_if(pixels_.begin(), pixels_.end(),
                      [](const BarrierPixel& pixel) { return pixel.solid; }));
}
