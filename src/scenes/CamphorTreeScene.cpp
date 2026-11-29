#include "CamphorTreeScene.h"
#include "Poly.h"

namespace {
constexpr int MOON_X = 50, MOON_Y = 9;
constexpr int DOG_X = 24;                       // sprite origin; the dog faces right
constexpr int DOG_Y = 41;                       // sitting pose: paws reach DOG_Y + 2, sunk into the leaves of the crown top
constexpr fm::RGB FUR{232, 190, 108}, FUR_DARK{196, 144, 72}, FUR_LIGHT{248, 222, 160}, NOSE{30, 24, 22};

inline uint8_t c8(int v) { return (uint8_t)(v < 0 ? 0 : (v > 255 ? 255 : v)); }
inline int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

}

CamphorTreeScene::CamphorTreeScene(DisplayDriver& display) : BaseScene(display) {
    addSelect("mode", "Dog", "Stargazing|Flute", 0);
    addToggle("clouds", "Clouds", true);
    addRange("wind", "Wind", 1, 3, 2);
    addToggle("fly", "Fireflies", true);
}

// --- sky ---------------------------------------------------------------------------------------

int CamphorTreeScene::cloudAt(int x, int y, uint32_t now) const {
    if (!val(O_CLOUDS)) return 0;
    const int n = ((int)fm::sin8((uint8_t)(x * 2 + y * 11 + now / 900)) + (int)fm::sin8((uint8_t)(x * 3 - y * 8 - now / 1300)) +
                   (int)fm::sin8((uint8_t)(x + y * 4 + now / 2100))) / 3;
    return n > 148 ? min(100, (n - 148) * 3) : 0;
}

fm::RGB CamphorTreeScene::skyAt(int x, int y, uint32_t now) const {
    const fm::RGB base = fm::mix(fm::RGB{3, 6, 22}, fm::RGB{26, 40, 78}, (uint8_t)clampi(y * 255 / 44, 0, 255));
    const int cl = cloudAt(x, y, now);
    const int mx = x - MOON_X, my = y - MOON_Y, d2 = mx * mx + my * my;
    int glow = d2 < 225 ? (225 - d2) * (225 - d2) / 225 : 0;                // soft halo
    int r = base.r + glow * 30 / 225, g = base.g + glow * 36 / 225, b = base.b + glow * 48 / 225;
    r += cl * 3 / 8 + cl * glow / 1500; g += cl * 3 / 8 + cl * glow / 1300; b += cl * 1 / 2 + cl * glow / 1200;   // clouds: lighter, brighter near the moon
    if (d2 <= 10) {                                                        // moon disc, dimmed by clouds
        const int k = clampi(255 - cl, 170, 255);
        int mr = 255, mg = 252, mb = 224;
        if ((mx == -1 && my == 0) || (mx == 1 && my == 1)) { mr = 218; mg = 216; mb = 190; }   // craters
        r = mr * k / 255; g = mg * k / 255; b = mb * k / 255;
    }
    return {c8(r), c8(g), c8(b)};
}

// --- foliage -----------------------------------------------------------------------------------

// Glossy camphor leaves: small 3x2 cells with their own brightness, lit from the moon (upper right),
// brighter along the upper edge of every layer; a few leaves glint.
fm::RGB CamphorTreeScene::leafAt(int x, int y, int layer, int top, int sway, uint32_t now) const {
    const int sx = x + sway;
    const int cx = sx >= 0 ? sx / 3 : -((2 - sx) / 3);
    const uint32_t h = poly::hash2(cx * 7 + layer * 131, y / 2 + layer * 17);
    const int b = (int)(h & 15);
    const int mdx = x - MOON_X, mdy = y - MOON_Y;
    const int mf = max(0, 255 - (mdx * mdx + mdy * mdy) / 12);
    const int rim = (y - top) < 5 ? (5 - (y - top)) * 24 : 0;
    int t = b * 9 + mf / (layer == 0 ? 6 : 3) + rim - (y > 46 && layer == 1 ? (y - 46) * 4 : 0);
    t = clampi(t, 0, 255);
    static const fm::RGB LO[3] = {{3, 10, 14}, {5, 18, 20}, {8, 26, 24}}, HI[3] = {{14, 36, 34}, {30, 76, 62}, {54, 112, 86}};
    fm::RGB c = fm::mix(LO[layer], HI[layer], (uint8_t)t);
    if (b == 15 && mf > 60 && (int)fm::sin8((uint8_t)(now / 180 + cx * 37 + y * 11)) > 235) c = {104, 160, 134};   // glint
    return c;
}

// --- dog ---------------------------------------------------------------------------------------

void CamphorTreeScene::drawDog(uint32_t now) {
    const bool flute = val(O_MODE) == 1;
    const int ox = DOG_X;
    const int y = DOG_Y;
    const int by = y - 5;
    // the dog is lit by the moon: cooler, a little darker
    auto tint = [&](fm::RGB c) { return fm::RGB{(uint8_t)(c.r * 168 / 256), (uint8_t)(c.g * 178 / 256), (uint8_t)(c.b * 208 / 256)}; };
    auto P = [&](int dx, int dy, fm::RGB c) { const fm::RGB t = tint(c); d_.px(ox + dx, dy, t.r, t.g, t.b); };
    auto R = [&](int dx, int dy, int w, int h, fm::RGB c) { for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) P(dx + i, dy + j, c); };

    const bool blink = (now % 4700) < 150;
    const bool twitch = (now % 8300) < 220;
    const int wag = flute ? (int)((now / 700) & 1) : ((now / 900) % 4 == 0 ? (int)((now / 140) & 1) : 0);
    // tail hangs down into the leaves
    R(-1 + wag, by + 4, 2, 1, FUR); R(-2 + wag, by + 3, 1, 2, FUR);
    // body (sitting)
    R(1, by + 1, 6, 5, FUR);
    R(5, by - 2, 4, 8, FUR);
    R(6, by + 4, 3, 2, FUR_LIGHT);
    R(5, by + 6, 2, 2, FUR);
    R(8, by + 6, 2, 2, FUR_DARK);
    R(1, by + 5, 4, 2, FUR_DARK);
    // head: stargazing = looks up, slowly alternating between "up" and "a bit higher"; flute = bobs with the beat
    int hy, hx = 8, up = 0;
    if (flute) { hy = by - 5 + (int)((now / 900) & 1); }
    else { up = ((now / 3500) & 1) ? 1 : 0; hy = by - 6 - up; }
    R(hx, hy, 4, 4, FUR);
    if (flute) {
        R(hx + 3, hy + 2, 3, 2, FUR_LIGHT); P(hx + 5, hy + 2, NOSE);
    } else {
        R(hx + 3, hy + 1, 3, 2, FUR_LIGHT); P(hx + 5, hy + 1, NOSE);              // snout points up
    }
    P(hx + 2, hy + 1, (blink || flute) ? (flute && !blink ? FUR_DARK : FUR) : NOSE);   // eye (closed while playing: content)
    P(hx, hy - 1, FUR_DARK); P(hx + 1, hy - 1, FUR_DARK); P(hx + 1, hy - 2, FUR_DARK); P(hx + (twitch ? 0 : 1), hy - 3, FUR_DARK);
    P(hx + 3, hy - 1, FUR_DARK); P(hx + 2, hy - 1, FUR_DARK); P(hx + 2, hy - 2, FUR_DARK);
    // neck: keeps the head joined to the chest whenever it is raised
    for (int yy = hy + 4; yy < by - 2; ++yy) R(hx - 1, yy, 3, 1, FUR);
    if (flute) {
        // a small oval ocarina (beige with brown shading and finger holes) held at the mouth, raised arm and paw beneath it
        const fm::RGB BEIGE{222, 192, 140}, BROWN{150, 108, 66}, HOLE{74, 48, 28};
        auto Q = [&](int dx, int dy, fm::RGB c) { d_.px(ox + dx, dy, c.r, c.g, c.b); };
        const int fx = hx + 6, fy = hy + 3;
        for (int i = 1; i <= 3; ++i) Q(fx + i, fy, BEIGE);                              // top
        for (int i = 0; i <= 4; ++i) Q(fx + i, fy + 1, (i == 1 || i == 3) ? HOLE : BEIGE);   // middle with holes
        for (int i = 1; i <= 3; ++i) Q(fx + i, fy + 2, BROWN);                          // shaded bottom
        Q(fx, fy, BROWN);                                                               // mouthpiece
        R(hx + 1, hy + 6, 5, 1, FUR);                                                   // raised arm
        R(hx + 6, hy + 6, 3, 1, FUR_LIGHT);                                             // paw
        drawNotes(now, ox + fx + 3, fy);
    }
}

void CamphorTreeScene::drawNotes(uint32_t now, int fx, int fy) {
    // musical notes drift up and to the right, wobble, and fade out
    static const fm::RGB COL[4] = {{255, 224, 120}, {255, 150, 190}, {130, 226, 255}, {190, 255, 150}};
    constexpr int LIFE = 7000;
    for (int j = 0; j < 3; ++j) {
        const int age = (int)((now + (uint32_t)j * (LIFE / 3)) % LIFE);
        const int cyc = (int)((now + (uint32_t)j * (LIFE / 3)) / LIFE);
        const int dir = (poly::hash2(j, cyc) & 1) ? 1 : 0;
        const int x = fx + age * 2 / 1000 + dir * age * 2 / 1000 + ((int)fm::sin8((uint8_t)(age / 22 + j * 40)) - 128) / 30;
        const int y = fy - 3 - age * 6 / 1000;
        const int a = age < 700 ? age * 255 / 700 : (age > LIFE - 1800 ? (LIFE - age) * 255 / 1800 : 255);
        if (a < 40) continue;
        const fm::RGB c = COL[(j + cyc) & 3];
        const int r = c.r * a / 255, g = c.g * a / 255, b = c.b * a / 255;
        // eighth note: head, stem, flag
        d_.px(x, y + 3, r, g, b); d_.px(x + 1, y + 3, r, g, b); d_.px(x, y + 4, r, g, b); d_.px(x + 1, y + 4, r, g, b);
        for (int k = 0; k < 3; ++k) d_.px(x + 1, y + k, r, g, b);
        d_.px(x + 2, y, r * 3 / 4, g * 3 / 4, b * 3 / 4); d_.px(x + 2, y + 1, r * 3 / 4, g * 3 / 4, b * 3 / 4);
    }
}

// --- sky extras and fireflies ----------------------------------------------------------------

void CamphorTreeScene::drawStars(uint32_t now, const int* topMid) {
    for (int i = 0; i < 46; ++i) {
        const int sx = (int)(poly::hash2(i, 21) % 64), sy = (int)(poly::hash2(i, 22) % 46);
        if (sy >= topMid[sx] - 1) continue;                                      // hidden behind the crown
        const int mdx = sx - MOON_X, mdy = sy - MOON_Y;
        if (mdx * mdx + mdy * mdy < 36) continue;                                // not on the moon
        const int cl = cloudAt(sx, sy, now);
        const int tw = 100 + (int)fm::sin8((uint8_t)(now / 18 + i * 41)) * 3 / 5;
        const int v = clampi(tw * (255 - cl * 3) / 255, 0, 255);
        if (v < 30) continue;
        const bool warm = (i % 5) == 0;
        d_.px(sx, sy, c8(v + (warm ? 30 : 0)), c8(v + (warm ? 10 : 0)), c8(v + (warm ? -20 : 40)));
        if (i % 9 == 0 && v > 150) {                                            // a few brighter stars get a cross
            d_.px(sx - 1, sy, v / 3, v / 3, v / 2); d_.px(sx + 1, sy, v / 3, v / 3, v / 2);
            d_.px(sx, sy - 1, v / 3, v / 3, v / 2); d_.px(sx, sy + 1, v / 3, v / 3, v / 2);
        }
    }
    // shooting star every ~13 s
    const uint32_t c = now % 13000;
    if (c < 800) {
        const int p = (int)c * 100 / 800;
        const int hx = 4 + p * 38 / 100, hy = 3 + p * 15 / 100;
        for (int k = 0; k < 7; ++k) {
            const int x = hx - k, y = hy - k * 15 / 38 - (k > 3 ? 0 : 0);
            if (x < 0 || y >= topMid[clampi(x, 0, 63)] - 1) continue;
            const int v = 255 - k * 34;
            d_.px(x, y, v, v, c8(v + 20));
        }
    }
}

void CamphorTreeScene::drawFireflies(uint32_t now) {
    if (!val(O_FLY)) return;
    const int n = val(O_MODE) == 1 ? 11 : 7;
    for (int i = 0; i < n; ++i) {
        const int phase = (int)fm::sin8((uint8_t)(now / 15 + i * 53));
        if (phase < 140) continue;
        const int fx = clampi(4 + (int)(poly::hash2(i, 5) % 56) + ((int)fm::sin8((uint8_t)(now / 38 + i * 29)) - 128) / 12, 0, 63);
        const int fy = clampi(14 + (int)(poly::hash2(i, 6) % 40) + ((int)fm::sin8((uint8_t)(now / 31 + i * 17)) - 128) / 16, 0, 63);
        const int k = (phase - 140) * 255 / 115;
        d_.px(fx, fy, 130 + k / 3, 200 + k / 5, 70);
        d_.px(fx + 1, fy, 38, 62, 20); d_.px(fx - 1, fy, 38, 62, 20); d_.px(fx, fy + 1, 30, 50, 16); d_.px(fx, fy - 1, 30, 50, 16);
    }
}

// --- frame -------------------------------------------------------------------------------------

void CamphorTreeScene::render(uint32_t now) {
    const int wind = val(O_WIND);
    int tb[64], tm[64], tf[64];
    for (int x = 0; x < 64; ++x) {
        const int sway = ((int)fm::sin8((uint8_t)(now * wind / 420 + x * 11)) - 128) / 70;
        // a big round dome (circle of radius 44 around (32, 84)) with billowy lobes
        const int dx = x - 32;
        const int dome = 84 - (int)fm::isqrt((uint32_t)(44 * 44 - dx * dx));
        auto lobe = [&](int ph) { return ((int)fm::sin8((uint8_t)(x * 6 + ph)) - 128) / 30 + ((int)fm::sin8((uint8_t)(x * 11 + ph * 3)) - 128) / 64; };
        const int n1 = (int)(poly::hash2(x / 2, 61) & 1), n2 = (int)(poly::hash2(x / 2, 62) & 1);
        tm[x] = dome + lobe(10) + n1 + sway;                                      // front crown layer
        tb[x] = dome + 3 + lobe(90) + n2 + sway;                                  // darker layer, only a little lower: gives the rim depth
        tf[x] = 60 - (int)(poly::hash2(x / 3, 63) & 3) + sway;                    // leaf clumps in the foreground
    }
    for (int x = 0; x < 64; ++x) {
        const int sway = ((int)fm::sin8((uint8_t)(now * wind / 500 + x * 7)) - 128) / 60;
        for (int y = 0; y < 64; ++y) {
            fm::RGB c;
            const int s = ((int)fm::sin8((uint8_t)(now * wind / 450 + y * 9 + x * 3)) - 128) / (wind == 1 ? 140 : (wind == 2 ? 90 : 60));
            if (y >= tf[x]) c = leafAt(x, y, 2, tf[x], s, now);
            else if (y >= tm[x]) c = leafAt(x, y, 1, tm[x], s, now);
            else if (y >= tb[x]) c = leafAt(x, y, 0, tb[x], s, now);
            else c = skyAt(x, y, now);
            d_.px(x, y, c.r, c.g, c.b);
        }
        (void)sway;
    }
    drawStars(now, tm);
    drawDog(now);
    // leaf clumps in front of the dog's tail / paws: he really sits in the crown
    for (int x = 0; x < 64; ++x) {
        const int s = ((int)fm::sin8((uint8_t)(now * wind / 450 + x * 3)) - 128) / (wind == 1 ? 140 : (wind == 2 ? 90 : 60));
        static const int8_t CL[][3] = {{20, 41, 5}, {42, 41, 4}, {14, 46, 5}, {50, 47, 5}};    // x, top, half width
        for (const auto& k : CL) {
            const int dx = abs(x - k[0]);
            if (dx > k[2]) continue;
            const int top = k[1] + dx * 2 / 2 - (dx == 0 ? 1 : 0) + (int)(poly::hash2(x, k[0]) & 1);
            for (int y = top; y < top + 6; ++y) {
                if (y >= tf[x]) break;
                const fm::RGB c = leafAt(x, y, 2, top, s, now);
                d_.px(x, y, c.r, c.g, c.b);
            }
        }
    }
    drawFireflies(now);
}
