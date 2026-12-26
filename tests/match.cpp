// A prompt drawn by row.cpp with Windows' font on the start screen's colour: match OUT.bmp TEXT SHAPE DISC
#include "../src/landing.h"
#include "../src/row.h"
#include <cstdio>
int wmain(int n, wchar_t** v) {
    std::string why; row::Picture p;
    if (n < 5 || !row::draw({}, row::kFont, v[2], row::Shape(_wtoi(v[3])), float(_wtof(v[4])), p, &why)) return printf("%s\n", why.c_str()), 1;
    std::vector<uint32_t> o(p.px); for (auto& c : o) { const uint32_t a = 255 - (c >> 24); uint32_t q = 0xFF000000; const int bg[3] = {44, 32, 32}; for (int k = 0; k < 3; ++k) q |= ((c >> 8 * k & 255) + bg[k] * a / 255) << 8 * k; c = q; }
    BITMAPFILEHEADER f{0x4D42, 0, 0, 0, 54}; BITMAPINFOHEADER b{40, p.w, -p.h, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
    FILE* h = _wfopen(v[1], L"wb"); fwrite(&f, 14, 1, h); fwrite(&b, 40, 1, h); fwrite(o.data(), 4, o.size(), h); fclose(h); return 0;
}
