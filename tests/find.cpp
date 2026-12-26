// The game's prompts found in a picture of the screen: findtest WIDTH HEIGHT PICTURE.raw (BGRA of the whole window)
#include "../src/landing.h"
#include <cstdio>
int main(int, char** v) {
    const int W = atoi(v[1]), H = atoi(v[2]), x0 = W * 3 / 10, y0 = H * 21 / 25, w = W - x0, h = H - y0;
    std::vector<uint32_t> all(size_t(W) * H), px; FILE* f = fopen(v[3], "rb"); fread(all.data(), 4, all.size(), f); fclose(f);
    for (int y = y0; y < H; ++y) px.insert(px.end(), all.begin() + size_t(y) * W + x0, all.begin() + size_t(y + 1) * W);
    const landing::Row r = landing::find(px, w, h, H);
    printf("%d %d %d %d %d\n", r.found, r.left + x0, r.right + x0, r.disc, r.middle + y0);
}
