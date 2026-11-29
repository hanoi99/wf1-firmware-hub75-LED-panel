#include "StarHillsScene.h"
#include "Poly.h"

StarHillsScene::StarHillsScene(DisplayDriver& display) : BaseScene(display) {
    addRange("wind", "Wind", 1, 5, 2);
    addToggle("clouds", "Clouds", true);
    addToggle("stars", "Stars", true);
    addToggle("shoot", "Shooting stars", true);
}

void StarHillsScene::render(uint32_t now) {
    const int wind = val(O_WIND);
    // sky: navy at the top, teal towards the horizon
    for (int y = 0; y < 64; ++y) {
        const fm::RGB c = fm::mix(fm::RGB{3, 8, 32}, fm::RGB{14, 72, 96}, (uint8_t)(min(255, y * 255 / 48)));
        for (int x = 0; x < 64; ++x) d_.px(x, y, c.r, c.g, c.b);
    }
    if (val(O_STARS)) {
        for (int i = 0; i < 34; ++i) {
            const int sx = (int)(poly::hash2(i, 61) % 64), sy = (int)(poly::hash2(i, 62) % 34);
            const int v = 70 + (int)fm::sin8((uint8_t)(now / 17 + i * 43)) / 2;
            d_.px(sx, sy, v, v, min(255, v + 30));
            if (i % 5 == 0 && v > 190) {                                    // bright stars get a cross
                d_.px(sx - 1, sy, v / 2, v / 2, v / 2 + 20); d_.px(sx + 1, sy, v / 2, v / 2, v / 2 + 20);
                d_.px(sx, sy - 1, v / 2, v / 2, v / 2 + 20); d_.px(sx, sy + 1, v / 2, v / 2, v / 2 + 20);
            }
        }
    }
    if (val(O_SHOOT)) {                                                     // a shooting star every ~11 s
        const uint32_t cyc = now % 11000;
        if (cyc < 700) {
            const int p = (int)(cyc * 40 / 700);
            const int x = 50 - p, y = 4 + p * 2 / 3;
            for (int t = 0; t < 6; ++t) d_.px(x + t, y - t * 2 / 3, 220 - t * 30, 230 - t * 30, 255 - t * 20);
        }
    }
    // slow clouds: lit on top, bluish below; they pass behind the hills
    if (val(O_CLOUDS)) {
        for (int c = 0; c < 3; ++c) {
            const int cx = (int)((c * 41 + now / (900 + c * 400)) % 110) - 24, cy = 30 + c * 4 - (c == 1 ? 7 : 0), rw = 11 + c * 2;
            for (int dy = -5; dy <= 5; ++dy)
                for (int dx = -rw; dx <= rw; ++dx) {
                    if (dx * dx * 25 + dy * dy * rw * rw > 25 * rw * rw) continue;
                    const int px = cx + dx, py = cy + dy;
                    if (px < 0 || px > 63) continue;
                    const bool top = dy < -1;
                    d_.px(px, py, top ? 170 : 70, top ? 214 : 124, top ? 236 : 168);
                }
        }
    }
    // far ridge, then the bushy near hills: columns sway with the wind
    for (int x = 0; x < 64; ++x) {
        const int ridge = 42 + ((int)fm::sin8((uint8_t)(x * 3 + 10)) - 128) / 28;
        for (int y = ridge; y < 64; ++y) d_.px(x, y, 6, 30, 52);
    }
    for (int y = 46; y < 64; ++y) {
        const int sw = ((int)fm::sin8((uint8_t)(now / 150 + y * 9)) - 128) * wind / 70;
        for (int x = 0; x < 64; ++x) {
            const int top = 48 + ((int)fm::sin8((uint8_t)(x * 5)) - 128) / 20;
            if (y < top) continue;
            const uint32_t h = poly::hash2((x + sw + 64) / 3, y / 3);
            const int n = (int)(h & 7);
            const int depth = (y - 46) * 3;
            d_.px(x, y, max(4, 14 + n * 3 - depth / 3), max(12, 56 + n * 8 - depth / 2), max(30, 96 + n * 6 - depth / 2));
        }
    }
    // cottage on the far ridge with a glowing window
    const int hx = 44, hy = 41;
    poly::rect(d_, hx, hy, 8, 5, {10, 18, 34});
    for (int i = 0; i < 5; ++i) poly::rect(d_, hx - 1 + i, hy - 1 - i / 1 + 3 * 0 - 0, 10 - 2 * i, 1, {8, 14, 28});
    poly::rect(d_, hx + 5, hy - 5, 1, 2, {8, 14, 28});                       // chimney
    const int glow = 190 + (int)fm::sin8((uint8_t)(now / 40)) / 5;
    poly::rect(d_, hx + 2, hy + 1, 2, 2, {(uint8_t)glow, (uint8_t)(glow * 3 / 4), 70});
}
