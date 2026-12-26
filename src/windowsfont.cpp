#include "glyphs.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <algorithm>
#include <cmath>

namespace gameatlas {
bool build(const std::vector<uint8_t>&, const std::vector<uint8_t>&, float em, float, Atlas& out, std::string* why, const char* face) {
    const HDC dc = CreateCompatibleDC(nullptr);
    const auto make = [&](const char* name, int weight) {
        return CreateFontA(-int(std::lround(em)), 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_ONLY_PRECIS, 0, ANTIALIASED_QUALITY, 0, name);
    };
    HFONT font = make(face, FW_BOLD);
    HGDIOBJ old = SelectObject(dc, font);
    char got[LF_FACESIZE] = "";
    GetTextFaceA(dc, LF_FACESIZE, got);
    if (_strnicmp(got, "Bahnschrift", 11)) {  // Wine and old systems lack it: Arial Narrow's place is taken by what they have
        SelectObject(dc, old), DeleteObject(font);
        font = make("Arial Narrow", FW_BOLD), old = SelectObject(dc, font);
    }
    std::vector<uint8_t> bits;
    out = Atlas{};
    out.fonts.emplace_back();
    std::vector<std::pair<Place, std::vector<uint8_t>>> all;
    const MAT2 same{{0, 1}, {0, 0}, {0, 0}, {0, 1}};
    for (uint32_t c = 0x20; c <= 0x451; c = c == 0x17F ? 0x400 : c + 1) {
        WORD index = 0;
        const wchar_t text = wchar_t(c);
        if (GetGlyphIndicesW(dc, &text, 1, &index, GGI_MARK_NONEXISTING_GLYPHS) == GDI_ERROR || index == 0xFFFF) continue;
        GLYPHMETRICS m{};
        const DWORD n = GetGlyphOutlineW(dc, c, GGO_GRAY8_BITMAP, &m, 0, nullptr, &same);
        if (n == GDI_ERROR) continue;
        Place p;
        p.advance = float(m.gmCellIncX);
        if (n) {
            bits.assign(n, 0);
            if (GetGlyphOutlineW(dc, c, GGO_GRAY8_BITMAP, &m, n, bits.data(), &same) == GDI_ERROR) continue;
            p.w = int(m.gmBlackBoxX), p.h = int(m.gmBlackBoxY);
            p.originX = float(-m.gmptGlyphOrigin.x), p.originY = float(m.gmptGlyphOrigin.y);
            p.y = out.h;
            out.h += p.h, out.w = std::max(out.w, p.w);
        }
        all.emplace_back(p, bits);
        out.fonts[0].glyphs[c] = p;
    }
    SelectObject(dc, old);
    DeleteObject(font);
    DeleteDC(dc);
    out.px.assign(size_t(out.w) * out.h, 0);
    for (const auto& [p, b] : all)
        for (int y = 0; y < p.h; ++y)
            for (int x = 0; x < p.w; ++x) out.px[size_t(p.y + y) * out.w + x] = uint32_t(std::min(255, b[size_t(y) * ((p.w + 3) & ~3) + x] * 255 / 64)) * 0x01010101u;
    if (out.fonts[0].glyphs.size() < 60) return why && (*why = "Windows gave no letters", true), false;
    return true;
}
}  // namespace gameatlas
