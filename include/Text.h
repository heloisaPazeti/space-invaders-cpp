#pragma once

#include <cstdint>
#include <string>

class Renderer;

// Tiny built-in bitmap font (3x5 pixels per glyph) so we need no font library.
// Supports digits and letters A-Z (lowercase is drawn as uppercase).
// Any other character is drawn as an empty space.
namespace Text {

struct Color {
    std::uint8_t r;
    std::uint8_t g;
    std::uint8_t b;
};

// Colors taken from the sprite sheet palette.
constexpr Color kCream{244, 255, 191};
constexpr Color kGreen{154, 217, 65};

// 'scale' is the size of one font pixel, in logical pixels.
int  width(const std::string& text, int scale);
void draw(Renderer& renderer, const std::string& text, float x, float y, int scale, Color color);
void drawCentered(Renderer& renderer, const std::string& text, float y, int scale, Color color);

}  // namespace Text
