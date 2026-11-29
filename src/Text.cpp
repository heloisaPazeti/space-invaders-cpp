#include "Text.h"

#include <array>
#include <cstddef>

#include "Config.h"
#include "Renderer.h"

namespace Text {
namespace {

constexpr int kGlyphWidth  = 3;
constexpr int kGlyphHeight = 5;
constexpr int kSpacing     = 1;  // Empty columns between glyphs

// A glyph is 5 rows; in each row the 3 lowest bits say which pixels are lit
// (bit 2 = left pixel, bit 0 = right pixel). So 0b101 is "X.X".
using Glyph = std::array<std::uint8_t, kGlyphHeight>;

constexpr std::array<Glyph, 10> kDigits{{
    {0b111, 0b101, 0b101, 0b101, 0b111},  // 0
    {0b010, 0b110, 0b010, 0b010, 0b111},  // 1
    {0b111, 0b001, 0b111, 0b100, 0b111},  // 2
    {0b111, 0b001, 0b111, 0b001, 0b111},  // 3
    {0b101, 0b101, 0b111, 0b001, 0b001},  // 4
    {0b111, 0b100, 0b111, 0b001, 0b111},  // 5
    {0b111, 0b100, 0b111, 0b101, 0b111},  // 6
    {0b111, 0b001, 0b001, 0b010, 0b010},  // 7
    {0b111, 0b101, 0b111, 0b101, 0b111},  // 8
    {0b111, 0b101, 0b111, 0b001, 0b111},  // 9
}};

constexpr std::array<Glyph, 26> kLetters{{
    {0b010, 0b101, 0b111, 0b101, 0b101},  // A
    {0b110, 0b101, 0b110, 0b101, 0b110},  // B
    {0b011, 0b100, 0b100, 0b100, 0b011},  // C
    {0b110, 0b101, 0b101, 0b101, 0b110},  // D
    {0b111, 0b100, 0b110, 0b100, 0b111},  // E
    {0b111, 0b100, 0b110, 0b100, 0b100},  // F
    {0b011, 0b100, 0b101, 0b101, 0b011},  // G
    {0b101, 0b101, 0b111, 0b101, 0b101},  // H
    {0b111, 0b010, 0b010, 0b010, 0b111},  // I
    {0b001, 0b001, 0b001, 0b101, 0b010},  // J
    {0b101, 0b101, 0b110, 0b101, 0b101},  // K
    {0b100, 0b100, 0b100, 0b100, 0b111},  // L
    {0b101, 0b111, 0b111, 0b101, 0b101},  // M
    {0b110, 0b101, 0b101, 0b101, 0b101},  // N
    {0b010, 0b101, 0b101, 0b101, 0b010},  // O
    {0b110, 0b101, 0b110, 0b100, 0b100},  // P
    {0b010, 0b101, 0b101, 0b110, 0b011},  // Q
    {0b110, 0b101, 0b110, 0b101, 0b101},  // R
    {0b011, 0b100, 0b010, 0b001, 0b110},  // S
    {0b111, 0b010, 0b010, 0b010, 0b010},  // T
    {0b101, 0b101, 0b101, 0b101, 0b111},  // U
    {0b101, 0b101, 0b101, 0b101, 0b010},  // V
    {0b101, 0b101, 0b111, 0b111, 0b101},  // W
    {0b101, 0b101, 0b010, 0b101, 0b101},  // X
    {0b101, 0b101, 0b010, 0b010, 0b010},  // Y
    {0b111, 0b001, 0b010, 0b100, 0b111},  // Z
}};

// Returns the glyph for a character, or nullptr if the font has none.
const Glyph* findGlyph(char character) {
    if (character >= '0' && character <= '9') {
        return &kDigits[static_cast<std::size_t>(character - '0')];
    }
    if (character >= 'a' && character <= 'z') {
        character = static_cast<char>(character - 'a' + 'A');
    }
    if (character >= 'A' && character <= 'Z') {
        return &kLetters[static_cast<std::size_t>(character - 'A')];
    }
    return nullptr;
}

}  // namespace

int width(const std::string& text, int scale) {
    if (text.empty()) return 0;
    const int count = static_cast<int>(text.size());
    // Every character takes glyph + spacing, except the last one has no spacing.
    return (count * (kGlyphWidth + kSpacing) - kSpacing) * scale;
}

void draw(Renderer& renderer, const std::string& text, float x, float y, int scale, Color color) {
    const float pixelSize = static_cast<float>(scale);
    float cursorX = x;

    for (const char character : text) {
        if (const Glyph* glyph = findGlyph(character)) {
            for (int row = 0; row < kGlyphHeight; ++row) {
                const std::uint8_t bits = (*glyph)[static_cast<std::size_t>(row)];
                for (int column = 0; column < kGlyphWidth; ++column) {
                    const bool lit = (bits >> (kGlyphWidth - 1 - column)) & 1;
                    if (lit) {
                        renderer.fillRect(cursorX + static_cast<float>(column) * pixelSize,
                                          y + static_cast<float>(row) * pixelSize,
                                          pixelSize, pixelSize,
                                          color.r, color.g, color.b);
                    }
                }
            }
        }
        // Unknown characters (and spaces) just advance the cursor.
        cursorX += static_cast<float>((kGlyphWidth + kSpacing) * scale);
    }
}

void drawCentered(Renderer& renderer, const std::string& text, float y, int scale, Color color) {
    const float x = (static_cast<float>(Config::kLogicalWidth) - static_cast<float>(width(text, scale))) / 2.0f;
    draw(renderer, text, x, y, scale, color);
}

}  // namespace Text
