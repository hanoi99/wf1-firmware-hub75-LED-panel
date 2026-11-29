#include "GlowForestScene.h"
#include "Poly.h"

namespace {
constexpr int N_FLIES = 14, N_WISPS = 5;
}

GlowForestScene::GlowForestScene(DisplayDriver& display) : BaseScene(display) {
    addRange("wind", "Wind", 1, 5, 2);
    addToggle("fly", "Fireflies", true);
    addToggle("wisp", "Glowing wisps", true);
}

// A mossy trunk: dark bark with a lighter mossy left edge and sparse highlights.
void GlowForestScene::trunk(int x0, int w, int lean, int sway, fm::RGB dark, fm::RGB moss, uint32_t seed) {
    for (int y = 0; y < 64; ++y) {
        const int x = x0 + (y * lean) / 64 + (sway * (64 - y)) / 400;
        for (int i = 0; i < w; ++i) {
            fm::RGB c = dark;
            const int n = (int)(poly::hash2(i + (int)seed, y / 2) & 7);
            if (i == 0 || (i == 1 && n > 2)) c = moss;
            else if (n == 0) c = fm::RGB{(uint8_t)(dark.r + 6), (uint8_t)(dark.g + 14), (uint8_t)(dark.b + 8)};
            d_.px(x + i, y, c.r, c.g, c.b);
        }
    }
}

// A fern: five arching fronds with leaflets; the tips move with the wind.
void GlowForestScene::fern(int cx, int base, int sway, uint32_t seed) {
    for (int f = 0; f < 5; ++f) {
        const int dir = f - 2;                                  // -2..2
        const int len = 9 + (int)(poly::hash2((int)seed, f) % 4);
        for (int i = 1; i <= len; ++i) {
            const int fx = cx + dir * i / 2 + (sway * i * i) / (len * len * 3);
            const int fy = base - i + (i * i * (abs(dir) + 1)) / (len * 4);
            const uint8_t g = (uint8_t)(70 + i * 6);
            d_.px(fx, fy, 14, g, 38);
            if (i > 2 && (i & 1)) { d_.px(fx - 1, fy + 1, 10, g - 24, 30); d_.px(fx + 1, fy + 1, 10, g - 24, 30); }
        }
    }
}

void GlowForestScene::render(uint32_t now) {
    const int wind = val(O_WIND);
    // damp dark teal background
    for (int y = 0; y < 64; ++y) {
        const fm::RGB c = fm::mix(fm::RGB{3, 12, 18}, fm::RGB{9, 38, 30}, (uint8_t)(y * 255 / 63));
        for (int x = 0; x < 64; ++x) d_.px(x, y, c.r, c.g, c.b);
    }
    // far foliage: mossy patches that sway horizontally with the wind
    for (int y = 0; y < 46; ++y) {
        const int sw = ((int)fm::sin8((uint8_t)(now / 90 + y * 5)) - 128) * wind / 90;
        for (int x = 0; x < 64; ++x) {
            const uint32_t h = poly::hash2((x + sw + 64) / 3, y / 3);
            const int n = (int)(h & 15);
            if (n < 7) continue;
            const int lift = (y < 20 ? 6 : 0);
            d_.px(x, y, 4 + n / 2, 20 + n * 2 + lift / 2, 20 + n);
        }
    }
    // trunks (far, then near) and a few branches
    const int tsway = ((int)fm::sin8((uint8_t)(now / 400)) - 128) * wind / 40;
    trunk(5, 4, 3, tsway, {12, 30, 28}, {40, 96, 60}, 3);
    trunk(30, 5, -4, tsway, {10, 26, 26}, {36, 88, 58}, 11);
    trunk(50, 6, 2, tsway, {14, 34, 30}, {46, 108, 68}, 7);
    for (int b = 0; b < 3; ++b) {                              // branches
        const int bx = 8 + b * 22, by = 14 + b * 9;
        for (int i = 0; i < 12; ++i) {
            const int x = bx + i + (tsway * i) / 40, y = by - i / 2 + (i * i) / 36;
            d_.px(x, y, 12, 34, 30); d_.px(x, y + 1, 8, 24, 24);
        }
    }
    // glowing wisps: soft pulsing orbs, floating slowly
    if (val(O_WISPS)) {
        for (int i = 0; i < N_WISPS; ++i) {
            const int bx = 6 + (int)(poly::hash2(i, 31) % 52), by = 10 + (int)(poly::hash2(i, 32) % 32);
            const int x = bx + ((int)fm::sin8((uint8_t)(now / 60 + i * 47)) - 128) / 16;
            const int y = by + ((int)fm::sin8((uint8_t)(now / 75 + i * 91)) - 128) / 22;
            const int pulse = 120 + (int)fm::sin8((uint8_t)(now / 18 + i * 53)) / 2;
            for (int dy = -3; dy <= 3; ++dy)
                for (int dx = -3; dx <= 3; ++dx) {
                    const int r2 = dx * dx + dy * dy;
                    if (r2 > 9) continue;
                    const int k = (r2 == 0 ? 255 : r2 <= 1 ? 190 : r2 <= 4 ? 80 : 32) * pulse / 255;
                    d_.px(x + dx, y + dy, constrain(10 + k * 6 / 10, 0, 255), constrain(30 + k, 0, 255), constrain(40 + k * 9 / 10, 0, 255));
                }
        }
    }
    // ferns in the foreground
    const int fsway = ((int)fm::sin8((uint8_t)(now / 120)) - 128) * wind / 25;
    for (int j = 0; j < 8; ++j) fern(4 + j * 8 + (int)(poly::hash2(j, 5) % 4), 63, fsway + (j & 1 ? 2 : -2), (uint32_t)(j * 7));
    // fireflies
    if (val(O_FLIES)) {
        for (int i = 0; i < N_FLIES; ++i) {
            const int phase = (int)fm::sin8((uint8_t)(now / 11 + i * 61));
            if (phase < 120) continue;                          // blink
            const int x = ((int)(poly::hash2(i, 41) % 64) + ((int)fm::sin8((uint8_t)(now / 45 + i * 29)) - 128) / 8 + 64) % 64;
            const int y = 12 + (int)(poly::hash2(i, 42) % 46) + ((int)fm::sin8((uint8_t)(now / 38 + i * 17)) - 128) / 14;
            d_.px(x, y, 210, 255, 100);
            d_.px(x + 1, y, 44, 70, 20); d_.px(x - 1, y, 44, 70, 20); d_.px(x, y + 1, 44, 70, 20); d_.px(x, y - 1, 44, 70, 20);
        }
    }
}
