#include "row.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <mutex>

#include "glyphs.h"

namespace row {
namespace {
// At the size measured: letters 18 pixels high, a disc of 26.6, 13 pixels between them.
constexpr float kTrackPixels = 1.3f;
constexpr float kCap = 17.6f / 26.6f, kGap = 13.f / 26.6f, kEdge = 1.7f / 26.6f, kTrack = kTrackPixels / 26.6f, kLift = -0.1f / 26.6f;

float inPolygon(float x, float y, const float (*p)[2], int n) {
    bool in = false;
    for (int i = 0, j = n - 1; i < n; j = i++)
        if ((p[i][1] > y) != (p[j][1] > y) && x < (p[j][0] - p[i][0]) * (y - p[i][1]) / (p[j][1] - p[i][1]) + p[i][0]) in = !in;
    return in ? 1.f : 0.f;
}

// The button's black shape at X, Y from the disc's centre, in discs.
bool inked(Shape s, float x, float y) {
    if (s == Shape::Square) {
        const float a = std::max(std::fabs(x), std::fabs(y));
        return a < 0.25f && a > 0.15f;
    }
    if (s == Shape::Triangle) {
        static const float out[3][2] = {{0, -0.40f}, {0.36f, 0.215f}, {-0.36f, 0.215f}}, in[3][2] = {{0, -0.17f}, {0.185f, 0.12f}, {-0.185f, 0.12f}};
        return inPolygon(x, y, out, 3) > 0 && inPolygon(x, y, in, 3) == 0;
    }
    return false;
}

// A key's cap, a square with round corners: how far X, Y is from the middle, R on its rim.
float capDistance(float x, float y, float r) {
    const float corner = r * 0.36f, a = std::fabs(x) - (r * 0.94f - corner), b = std::fabs(y) - (r * 0.94f - corner);
    return r - corner + std::hypot(std::max(a, 0.f), std::max(b, 0.f)) + std::min(std::max(a, b), 0.f) ;
}

const gameatlas::Atlas* atlas(const std::vector<uint8_t>& fonts, const char* font, float em, std::string* why) {
    static std::map<std::pair<std::string, int>, gameatlas::Atlas> made;
    const auto key = std::make_pair(std::string(font), int(em * 16));
    auto it = made.find(key);
    if (it == made.end()) {
        gameatlas::Atlas a;
        if (!gameatlas::build(fonts, {}, em, 1, a, why, font)) return nullptr;
        it = made.emplace(key, std::move(a)).first;
    }
    return &it->second;
}

// TEXT's coverage at X (its pen) and BASE (its baseline) onto COVER; returns the pen's end. The letters are drawn FINE
// times larger and averaged down, so they stand between pixels with the soft edges the game's have.
constexpr int kFine = 5;
float letters(const gameatlas::Atlas& a, const std::wstring& text, float x, float base, float track, int w, int h, std::vector<float>& cover) {
    const auto& glyphs = a.fonts[0].glyphs;
    std::vector<uint8_t> big(size_t(w) * h * kFine * kFine, 0);
    const int W = w * kFine, H = h * kFine;
    for (wchar_t c : text) {
        const auto g = glyphs.find(c);
        if (g == glyphs.end()) continue;
        const auto& p = g->second;
        const int ix = int(std::lround(x * kFine - p.originX)), iy = int(std::lround(base * kFine - p.originY));
        for (int j = 0; j < p.h; ++j)
            for (int i = 0; i < p.w; ++i) {
                const int X = ix + i, Y = iy + j;
                if (X < 0 || X >= W || Y < 0 || Y >= H) continue;
                uint8_t& o = big[size_t(Y) * W + X];
                o = std::max(o, uint8_t(a.px[size_t(p.y + j) * a.w + p.x + i] >> 24));
            }
        x += p.advance / kFine + track;
    }
    // Bahnschrift's strokes are thinner than the game's: each is made wider by FAT of these small pixels
    const int fat = std::max(1, int(std::lround(float(h) / 56 * 5.f))), tall = std::max(0, int(std::lround(float(h) / 56 * 2.f)));
    std::vector<uint8_t> wide(big);
    for (int y = 0; y < H; ++y)
        for (int i = 0; i < W; ++i)
            for (int k = 1; k <= fat && i + k < W; ++k) wide[size_t(y) * W + i] = std::max(wide[size_t(y) * W + i], big[size_t(y) * W + i + k]);
    big = wide;
    for (int y = 0; y < H; ++y)
        for (int k = 1; k <= tall && y + k < H; ++k)
            for (int i = 0; i < W; ++i) big[size_t(y) * W + i] = std::max(big[size_t(y) * W + i], wide[size_t(y + k) * W + i]);
    for (int y = 0; y < h; ++y)
        for (int i = 0; i < w; ++i) {
            int sum = 0;
            for (int j = 0; j < kFine; ++j)
                for (int k = 0; k < kFine; ++k) sum += big[size_t(y * kFine + j) * W + i * kFine + k];
            cover[size_t(y) * w + i] = std::max(cover[size_t(y) * w + i], float(sum) / (255.f * kFine * kFine));
        }
    return x;
}
}  // namespace

bool has(const std::vector<uint8_t>& fonts, const char* font, const std::wstring& text) {
    const gameatlas::Atlas* a = atlas(fonts, font, 64, nullptr);
    if (!a) return false;
    for (wchar_t c : text)
        if (!a->fonts[0].glyphs.count(c)) return false;
    return true;
}

bool draw(const std::vector<uint8_t>& fonts, const char* font, const std::wstring& text, Shape shape, float disc, Picture& out, std::string* why) {
    const gameatlas::Atlas* probe = atlas(fonts, font, 64, why);
    if (!probe) return false;
    const auto capital = probe->fonts[0].glyphs.find(L'E');
    if (capital == probe->fonts[0].glyphs.end()) return why && (*why = "the font has no E", true), false;
    // The E's own height, off its ink, gives the size at which capitals are as high as the game's
    const auto& e = capital->second;
    int top = e.h, bottom = 0;
    for (int j = 0; j < e.h; ++j)
        for (int i = 0; i < e.w; ++i)
            if ((probe->px[size_t(e.y + j) * probe->w + e.x + i] >> 24) > 127) top = std::min(top, j), bottom = std::max(bottom, j + 1);
    const float cap = disc * kCap, em = 64 * cap / float(bottom - top);
    const gameatlas::Atlas* a = atlas(fonts, font, std::clamp(em * kFine, 8.f, 500.f), why);
    if (!a) return false;

    float wide = 0;
    for (wchar_t c : text)
        if (const auto g = a->fonts[0].glyphs.find(c); g != a->fonts[0].glyphs.end()) wide += g->second.advance / kFine + disc * kTrack;
    const int pad = int(std::ceil(disc * 0.2f)) + 2;
    out.h = int(std::ceil(disc * 1.5f)) + 2 * pad, out.w = int(std::ceil(wide + disc * (1 + kGap))) + 2 * pad;
    out.middle = out.h / 2.f;
    std::vector<float> cover(size_t(out.w) * out.h, 0.f), dark(cover.size(), 0.f);
    const float end = letters(*a, text, float(pad), out.middle + disc * kLift + cap / 2, disc * kTrack, out.w, out.h, cover);
    out.left = out.w;
    int last = 0;
    for (int i = 0; i < out.w; ++i)
        for (int j = 0; j < out.h; ++j)
            if (cover[size_t(j) * out.w + i] > 0.5f) out.left = std::min(out.left, i), last = std::max(last, i);
    (void)end;

    // The dark edge: every pixel within EDGE of the ink
    const float edge = std::max(1.f, disc * kEdge);
    const int reach = int(std::ceil(edge)) + 1;
    for (int j = 0; j < out.h; ++j)
        for (int i = 0; i < out.w; ++i) {
            float v = 0;
            for (int y = std::max(0, j - reach); y <= std::min(out.h - 1, j + reach); ++y)
                for (int x = std::max(0, i - reach); x <= std::min(out.w - 1, i + reach); ++x) {
                    const float c = cover[size_t(y) * out.w + x];
                    if (c > v) v = std::max(v, c * std::clamp(edge + 0.5f - std::hypot(float(x - i), float(y - j)), 0.f, 1.f));
                }
            dark[size_t(j) * out.w + i] = v;
        }

    out.px.assign(cover.size(), 0);
    const float cx = last + 1 + disc * kGap + disc / 2, cy = out.middle, r = disc / 2;
    out.right = int(std::ceil(cx + r));
    for (int j = 0; j < out.h; ++j)
        for (int i = 0; i < out.w; ++i) {
            const size_t at = size_t(j) * out.w + i;
            float white = cover[at], black = dark[at];
            if (std::max(std::fabs(i + 0.5f - cx), std::fabs(j + 0.5f - cy)) < r + edge + 2) {  // the button, 16 looks a pixel
                float w = 0, b = 0;
                for (int k = 0; k < 16; ++k) {
                    const float x = i + (k % 4 + 0.5f) / 4 - cx, y = j + (k / 4 + 0.5f) / 4 - cy, d = shape == Shape::KeyB ? capDistance(x, y, r) : std::hypot(x, y);
                    if (d < r) (inked(shape, x / disc, y / disc) ? b : w) += 1 / 16.f;
                    else if (d < r + edge * 0.6f) b += 1 / 16.f;
                }
                white = std::max(white, w), black = std::max(black, w + b);
            }
            const float alpha = std::min(1.f, std::max(black, white));
            const uint32_t v = uint32_t(249 * white * 1.f + 0.5f), A = uint32_t(255 * alpha + 0.5f);
            out.px[at] = A << 24 | std::min(v, A) * 0x010101u;
        }
    // An Xbox pad's letter, or a key's, in the same font, black in the disc
    if (shape != Shape::Square && shape != Shape::Triangle) {
        const std::wstring s = shape == Shape::LetterX ? L"X" : shape == Shape::LetterY ? L"Y" : L"B";
        const auto g = a->fonts[0].glyphs.find(s[0]);
        std::vector<float> ink(cover.size(), 0.f);
        if (g != a->fonts[0].glyphs.end()) letters(*a, s, cx - g->second.advance / kFine / 2, cy + cap / 2, 0, out.w, out.h, ink);
        for (size_t at = 0; at < ink.size(); ++at)
            if (ink[at] > 0) {
                const uint32_t v = uint32_t((out.px[at] & 255) * (1 - ink[at]));
                out.px[at] = (out.px[at] & 0xFF000000u) | v * 0x010101u;
            }
    }
    return true;
}
}  // namespace row
