// The letters the start screen's prompt is drawn with. They come from Bahnschrift, a font Windows has, close to
// the game's: no file of the game is read.
#pragma once
#include <cstdint>

#include <map>
#include <string>
#include <vector>
namespace gameatlas {
struct Place { int x = 0, y = 0, w = 0, h = 0; float originX = 0, originY = 0, advance = 0; };
struct Font { std::map<uint32_t, Place> glyphs; };
struct Atlas { int w = 0, h = 0; std::vector<uint32_t> px; std::vector<Font> fonts; };
// The letters of the Latin and Cyrillic alphabets at EM pixels, one above the other. The unnamed
// arguments aren't used.
bool build(const std::vector<uint8_t>&, const std::vector<uint8_t>&, float em, float, Atlas& out, std::string* why, const char* face);
}  // namespace gameatlas
