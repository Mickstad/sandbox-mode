// One prompt of the game's start screen, "LABEL (button)", drawn as the game draws its own: its condensed font in white
// with a dark edge, then a white disc with the button's shape. Measured on "SÉLECTEUR DE PROFIL (triangle)".
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace row {
constexpr const char* kFont = "Bahnschrift SemiBold Condensed";
struct Picture {
    int w = 0, h = 0;
    int left = 0, right = 0;        // the ink, from the first letter to the disc's edge
    float middle = 0;               // the disc's centre, from the top
    std::vector<uint32_t> px;       // premultiplied BGRA
};
enum class Shape { Square, Triangle, LetterX, LetterB, LetterY, KeyB };  // KeyB: the B key's cap, for a keyboard
// DISC is the disc's diameter in pixels: the letters and the gaps follow from it. FONTS is the game's font movie.
// FALSE for a text with letters the font lacks (it has the Latin ones).
bool has(const std::vector<uint8_t>& fonts, const char* font, const std::wstring& text);
bool draw(const std::vector<uint8_t>& fonts, const char* font, const std::wstring& text, Shape shape, float disc, Picture& out, std::string* why);
}  // namespace row
