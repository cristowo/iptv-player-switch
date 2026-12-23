#pragma once

#include <algorithm>
#include <cstdint>
#include <vector>

namespace tsvitch {

/// RGBA pixels with one transparent pixel around them (it smooths the edge of a scaled texture)
struct Picture {
    std::vector<uint8_t> pixels;
    int width = 0, height = 0;
};

/// Copies an RGBA picture into a Picture, reduced (area average) so that its longest side is at most maxSide;
/// 0 keeps its size. A 600x900 poster takes 2.1 MB of video memory, on a card it needs 0.3 MB.
inline Picture preparePicture(const uint8_t* source, int width, int height, int maxSide) {
    Picture out;
    if (!source || width <= 0 || height <= 0) return out;
    int longest = std::max(width, height), w = width, h = height;
    if (maxSide > 0 && longest > maxSide) {
        w = std::max<int>(1, static_cast<int64_t>(width) * maxSide / longest);
        h = std::max<int>(1, static_cast<int64_t>(height) * maxSide / longest);
    }
    out.width  = w + 2;
    out.height = h + 2;
    out.pixels.assign(static_cast<size_t>(out.width) * out.height * 4, 0);
    for (int y = 0; y < h; y++) {
        int y0       = static_cast<int64_t>(y) * height / h;
        int y1       = std::max<int>(y0 + 1, static_cast<int64_t>(y + 1) * height / h);
        uint8_t* dst = &out.pixels[(static_cast<size_t>(y + 1) * out.width + 1) * 4];
        if (w == width && h == height) {
            std::copy_n(source + static_cast<size_t>(y) * width * 4, static_cast<size_t>(width) * 4, dst);
            continue;
        }
        for (int x = 0; x < w; x++, dst += 4) {
            int x0 = static_cast<int64_t>(x) * width / w;
            int x1 = std::max<int>(x0 + 1, static_cast<int64_t>(x + 1) * width / w);
            // Weighted by alpha: the colour hidden in transparent pixels must not show around a logo
            uint32_t r = 0, g = 0, b = 0, a = 0, n = static_cast<uint32_t>((y1 - y0) * (x1 - x0));
            for (int sy = y0; sy < y1; sy++) {
                const uint8_t* p = source + (static_cast<size_t>(sy) * width + x0) * 4;
                for (int sx = x0; sx < x1; sx++, p += 4) {
                    r += p[0] * p[3];
                    g += p[1] * p[3];
                    b += p[2] * p[3];
                    a += p[3];
                }
            }
            if (!a) continue;
            dst[0] = static_cast<uint8_t>(r / a);
            dst[1] = static_cast<uint8_t>(g / a);
            dst[2] = static_cast<uint8_t>(b / a);
            dst[3] = static_cast<uint8_t>(a / n);
        }
    }
    return out;
}

}  // namespace tsvitch
