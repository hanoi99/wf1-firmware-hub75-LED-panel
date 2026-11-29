#include "RainyStopScene.h"
#include "Poly.h"

namespace {
// Street lamp (left): post, arm and a hanging head; the light cone starts under the head.
constexpr int LAMP_X = 7, ARM_Y = 12, HEAD_X = 14, HEAD_Y = 14;
// Bus stop sign (round plate on a pole) and shelter (roof on two posts with a dark back panel).
constexpr int SIGN_X = 26;
constexpr int ROOF_L = 32, ROOF_R = 60, ROOF_Y = 30;
// Ground: objects stand at GROUND; pavement, curb, road.
constexpr int GROUND = 52, PAVE_TOP = 49, CURB = 57, FOREST_BASE = 46;
// Dog under the shelter.
constexpr int DOG_X = 37;
constexpr fm::RGB FUR{232, 190, 108}, FUR_DARK{196, 144, 72}, FUR_LIGHT{248, 222, 160}, NOSE{30, 24, 22};

inline uint8_t c8(int v) { return (uint8_t)(v < 0 ? 0 : (v > 255 ? 255 : v)); }

// Multiplicative lighting of an object: cool dark ambient, warm lamp light on top (L 0..255).
inline fm::RGB lit(fm::RGB c, int L, int flash, int ar = 96, int ag = 108, int ab = 142) {
    const int mr = ar + (255 - ar) * L / 255, mg = ag + (228 - ag) * L / 255, mb = ab + (165 - ab) * L / 255;
    return {c8(c.r * mr / 255 + flash), c8(c.g * mg / 255 + flash), c8(c.b * mb / 255 + flash * 6 / 5)};
}

// Top edge of the highest pine at column x (silhouette with serrated edges); trees every `spacing` px.
int pineTop(int x, int spacing, int seed, int base, int hmin, int hvar) {
    int best = 999;
    const int i0 = x / spacing;
    for (int i = i0 - 1; i <= i0 + 1; ++i) {
        const uint32_t h = poly::hash2(i, seed);
        const int c = i * spacing + (int)(h % (uint32_t)spacing);
        const int th = hmin + (int)((h >> 8) % (uint32_t)hvar);
        const int dx = abs(x - c);
        const int top = base - th + dx * 2 + ((dx & 1) ? 1 : 0);
        if (top < best) best = top;
    }
    return best;
}
}  // namespace

RainyStopScene::RainyStopScene(DisplayDriver& display) : BaseScene(display) {
    addRange("rain", "Rain", 1, 5, 3);
    addSelect("style", "Rain style", "Slow drops|Comic (hanging)", 0);
    addRange("speed", "Fall speed (slow drops)", 1, 10, 3);
    addToggle("flick", "Lamp flicker", true);
    addToggle("bolt", "Lightning", false);
}

// --- light -------------------------------------------------------------------------------------

int RainyStopScene::coneAt(int x, int y) const {
    const int dy = y - HEAD_Y;
    if (dy < 1) return 0;
    const int half = 2 + dy * 10 / 16;                    // cone opening: ~32 degrees
    const int dx = abs(x - HEAD_X);
    if (dx >= half) return 0;
    int edge = (255 - dx * 255 / half) * 4;               // plateau with a soft rim
    if (edge > 255) edge = 255;
    int fall = 255 - dy * 125 / (GROUND - HEAD_Y);        // dimmer further from the lamp
    if (fall < 90) fall = 90;
    return edge * fall / 255 * lamp_ / 255;
}

int RainyStopScene::lightAt(int x, int y) const {
    int L = coneAt(x, y);
    if (y >= PAVE_TOP) {                                  // elliptical pool of light on the ground
        const int nx = (x - HEAD_X) * 256 / 26, ny = (y - 55) * 256 / 7;
        const int r2 = (nx * nx + ny * ny) >> 8;
        if (r2 < 256) L = max(L, (255 - r2) * 150 / 255 * lamp_ / 255);
    }
    return L;
}

// --- backdrop ----------------------------------------------------------------------------------

// Backdrop colour (sky, clouds, moon glow, forest layers, bushes) incl. lamp haze and lightning.
fm::RGB RainyStopScene::backdrop(int x, int y, uint32_t now) const {
    int r, g, b;
    // per-column silhouettes: hazy ridge, middle pines, dark near pines, bushes
    const int ridge = 24 + ((int)fm::sin8((uint8_t)(x * 4 + 40)) - 128) / 20 - (int)(poly::hash2(x / 2, 5) & 3) + ((x & 1) ? 1 : 0);
    const int mid = pineTop(x, 8, 3, FOREST_BASE, 14, 8);
    const int nearT = pineTop(x, 14, 9, FOREST_BASE, 22, 9);
    const int bush = FOREST_BASE - 1 - (int)(poly::hash2(x / 3, 11) % 4) - (((x + 1) / 3) % 2);
    if (y < ridge) {
        const fm::RGB base = fm::mix(fm::RGB{7, 12, 30}, fm::RGB{52, 68, 98}, (uint8_t)(y * 255 / FOREST_BASE));
        // slow drifting cloud rolls (stretched sideways)
        const int n = ((int)fm::sin8((uint8_t)(x * 2 + y * 12 + now / 700)) + (int)fm::sin8((uint8_t)(x * 3 - y * 9 - now / 1000)) +
                       (int)fm::sin8((uint8_t)(x + y * 5 + now / 1600))) / 3;
        const int cl = n > 105 ? n - 105 : 0;
        r = base.r + cl / 7; g = base.g + cl / 6; b = base.b + cl / 5;
        // moon behind the clouds: a soft glow and a pale disc that shows through thin spots
        const int mx = x - 47, my = y - 10, d2 = mx * mx + my * my;
        if (d2 < 256) {
            const int gl = (256 - d2) * (256 - d2) / 256;
            r += gl * 34 / 256; g += gl * 40 / 256; b += gl * 54 / 256;
            if (d2 <= 10) { const int thin = 255 - n; r += thin / 6; g += thin / 6; b += thin / 7; }
        }
    } else {
        fm::RGB c = fm::mix(fm::RGB{30, 46, 72}, fm::RGB{48, 64, 92}, (uint8_t)((y - ridge) * 255 / (FOREST_BASE + 3 - ridge)));   // ridge fades into the mist
        if (y >= mid) c = fm::mix(fm::RGB{15, 27, 46}, fm::RGB{28, 44, 66}, (uint8_t)((y - mid) * 255 / (FOREST_BASE + 3 - mid + 1)));
        if (y >= nearT) c = fm::RGB{7, 14, 24};
        if (y >= bush) { const int n = (int)(poly::hash2(x, y) & 3); c = {(uint8_t)(5 + n), (uint8_t)(15 + n * 2), (uint8_t)(14 + n)}; }
        r = c.r; g = c.g; b = c.b;
        // lit windows of a hamlet far away between the trees (only where the far layers are open)
        if (y < mid && y < nearT && y < bush) {
            if ((y == 41 && (x == 10 || x == 21)) || (y == 42 && x == 3)) {
                if ((int)fm::sin8((uint8_t)(now / 90 + x * 13)) >= 12) { r = 150; g = 110; b = 52; }   // flickers through the rain
            }
        }
    }
    const int k = coneAt(x, y);                                  // haze of the lamp cone
    if (k) { r += k * 28 / 255; g += k * 20 / 255; b += k * 3 / 255; }
    return {c8(r + flash_), c8(g + flash_), c8(b + flash_ * 6 / 5)};
}

void RainyStopScene::drawBackdrop(uint32_t now) {
    for (int y = 0; y < PAVE_TOP; ++y)
        for (int x = 0; x < 64; ++x) { const fm::RGB c = backdrop(x, y, now); d_.px(x, y, c.r, c.g, c.b); }
}

void RainyStopScene::drawGround(uint32_t now) {
    for (int y = PAVE_TOP; y < 64; ++y) {
        for (int x = 0; x < 64; ++x) {
            fm::RGB alb;
            const int n = (int)(poly::hash2(x, y) & 3) - 1;
            if (y == PAVE_TOP) alb = {104, 112, 128};
            else if (y < CURB) alb = {(uint8_t)(76 + n), (uint8_t)(82 + n), (uint8_t)(96 + n)};            // wet pavement
            else if (y == CURB) alb = {120, 126, 142};                                                      // curb edge
            else if (y == CURB + 1) alb = {34, 38, 48};
            else alb = {(uint8_t)(40 + n), (uint8_t)(44 + n), (uint8_t)(56 + n)};                           // road
            const int L = lightAt(x, y);
            fm::RGB c = lit(alb, L, flash_, 26, 34, 58);
            d_.px(x, y, c.r, c.g, c.b);
        }
    }
    // puddles: dark water that mirrors the lamp
    static const int8_t PUD[][3] = {{20, 54, 9}, {45, 61, 11}, {9, 61, 7}};          // x, y, rx (ry = 2 or 1)
    for (int p = 0; p < 3; ++p) {
        const int cx = PUD[p][0], cy = PUD[p][1], rx = PUD[p][2], ry = p == 0 ? 2 : 1;
        for (int y = cy - ry; y <= cy + ry; ++y)
            for (int x = cx - rx; x <= cx + rx; ++x) {
                const int q = (x - cx) * (x - cx) * 256 / (rx * rx) + (y - cy) * (y - cy) * 256 / (ry * ry + 1);
                if (q > 256) continue;
                const int L = lightAt(x, y);
                const int sh = (int)fm::sin8((uint8_t)(now / 60 + x * 11 + y * 23)) > 190 ? 12 : 0;      // glitter
                d_.px(x, y, c8(9 + L * 62 / 255 + sh + flash_), c8(15 + L * 52 / 255 + sh + flash_), c8(28 + L * 26 / 255 + sh + flash_ * 6 / 5));
            }
    }
    // reflection of the lamp on the wet ground: a wobbling streak
    for (int y = GROUND + 2; y < 64; ++y) {
        const int wob = ((int)fm::sin8((uint8_t)(now / 70 + y * 29)) - 128) / 100;
        const int w = (y - GROUND) / 6, v = (72 - (y - GROUND) * 3) * lamp_ / 255 + (((int)fm::sin8((uint8_t)(now / 50 + y * 61)) > 150) ? 14 : 0);
        for (int x = HEAD_X - w + wob; x <= HEAD_X + w + wob; ++x) d_.px(x, y, c8(v + 8), c8(v * 80 / 100 + 10), c8(v * 40 / 100 + 18));
    }
    // ring ripples in the puddles
    for (int j = 0; j < 6; ++j) {
        const uint32_t t = now / 90 + (uint32_t)j * 11;
        const int ph = (int)(t % 18);
        if (ph > 6) continue;
        const uint32_t h = poly::hash2(j, (int)(t / 18));
        const int p = (int)(h % 3), rx = PUD[p][2];
        const int cx = PUD[p][0] - rx / 2 + (int)((h >> 4) % (uint32_t)(rx + 1)), cy = PUD[p][1];
        const int r = ph + 1, v = 120 - ph * 15;
        for (int dx = -r; dx <= r; ++dx) {
            const int dy = (int)fm::isqrt((uint32_t)((r * r - dx * dx) * 100)) / 30;
            d_.px(cx + dx, cy + dy, c8(v * 7 / 10), c8(v * 8 / 10), c8(v + 40));
            if (dy) d_.px(cx + dx, cy - dy, c8(v / 2), c8(v * 6 / 10), c8(v));
        }
    }
}

// --- objects -----------------------------------------------------------------------------------

void RainyStopScene::drawLamp() {
    auto put = [&](int x, int y, fm::RGB c) { const fm::RGB l = lit(c, 0, flash_); d_.px(x, y, l.r, l.g, l.b); };
    for (int y = ARM_Y + 1; y < GROUND; ++y) { put(LAMP_X, y, {110, 120, 140}); put(LAMP_X + 1, y, {60, 66, 80}); }
    put(LAMP_X - 1, GROUND - 1, {90, 98, 114}); put(LAMP_X + 2, GROUND - 1, {60, 66, 80});          // foot
    for (int x = LAMP_X; x <= HEAD_X + 1; ++x) put(x, ARM_Y, {110, 120, 140});                      // arm
    put(LAMP_X, ARM_Y - 1, {110, 120, 140});
    poly::rect(d_, HEAD_X - 3, HEAD_Y - 1, 7, 2, lit({120, 130, 150}, 0, flash_));                  // housing
    const int v = lamp_;
    poly::rect(d_, HEAD_X - 2, HEAD_Y + 1, 5, 1, {c8(255 * v / 255), c8(236 * v / 255), c8(150 * v / 255)});   // bulb
}

void RainyStopScene::drawSign() {
    auto put = [&](int x, int y, fm::RGB c) { const fm::RGB l = lit(c, lightAt(x, y), flash_); d_.px(x, y, l.r, l.g, l.b); };
    for (int y = 24; y < GROUND; ++y) { put(SIGN_X, y, {150, 156, 172}); put(SIGN_X + 1, y, {80, 86, 100}); }
    for (int y = -5; y <= 5; ++y)
        for (int x = -5; x <= 5; ++x) {
            const int r2 = x * x + y * y;
            if (r2 > 25) continue;
            put(SIGN_X + x, 19 + y, r2 > 12 ? fm::RGB{200, 204, 240} : fm::RGB{120, 130, 210});
        }
    poly::rect(d_, SIGN_X - 1, 18, 3, 3, lit({250, 250, 255}, lightAt(SIGN_X, 19), flash_));
    for (int y = 28; y < 34; ++y)
        for (int x = SIGN_X - 3; x <= SIGN_X + 3; ++x)
            put(x, y, (x == SIGN_X - 3 || x == SIGN_X + 3 || y == 28 || y == 33) ? fm::RGB{150, 156, 172} : fm::RGB{235, 240, 250});
}

void RainyStopScene::drawShelter(uint32_t now) {
    auto put = [&](int x, int y, fm::RGB c) { const fm::RGB l = lit(c, lightAt(x, y), flash_); d_.px(x, y, l.r, l.g, l.b); };
    // back panel: smoked glass - the forest shows through, darkened and bluish, with faint reflections
    for (int y = ROOF_Y + 3; y < GROUND; ++y)
        for (int x = ROOF_L + 3; x < ROOF_R - 2; ++x) {
            const fm::RGB bg = backdrop(x, y, now);
            int r = bg.r * 6 / 10 + 4, g = bg.g * 6 / 10 + 7, b = bg.b * 7 / 10 + 14;
            if (((x - y) & 15) == 0 && y > 36) { r += 16; g += 20; b += 28; }                    // glass reflection
            if (x == ROOF_L + 14 || x == ROOF_L + 25) { r += 22; g += 26; b += 34; }              // panel divider
            d_.px(x, y, c8(r), c8(g), c8(b));
        }
    // lit timetable box on the back wall and a bench in front of it
    poly::rect(d_, 51, 35, 7, 9, {52, 60, 78});
    poly::rect(d_, 52, 36, 5, 7, {178, 198, 226});
    for (int x = 53; x < 56; ++x) { d_.px(x, 38, 120, 140, 176); d_.px(x, 40, 120, 140, 176); }
    for (int x = 51; x <= 57; ++x) { put(x, 46, {170, 120, 70}); put(x, 47, {120, 80, 44}); }
    put(52, 48, {70, 70, 84}); put(52, 49, {70, 70, 84}); put(56, 48, {70, 70, 84}); put(56, 49, {70, 70, 84});
}

void RainyStopScene::drawDog(uint32_t now) {
    // behaviour loop: sits looking right, stands up, looks left, sits, stands, looks right again
    struct Seg { uint16_t until; int8_t dir; bool stand; };
    static const Seg SEG[] = {{9000, 1, false}, {10300, 1, true}, {11300, -1, true}, {22000, -1, false},
                              {23200, -1, true}, {24200, 1, true}, {26000, 1, false}};
    const uint32_t t = now % 26000;
    Seg s = SEG[6];
    for (const Seg& g : SEG) if (t < g.until) { s = g; break; }
    const int dir = s.dir;
    const bool stand = s.stand;
    const int ox = DOG_X;
    const int y = stand ? 51 : 49;                          // paw line of the sprite (sit pose reaches 2 rows lower)
    const bool blink = (now % 4300) < 140;
    const bool twitch = (now % 7000) < 220;
    const bool wag = stand || ((now / 2400) % 5) < 2;
    const int wagPh = (int)((now / 130) & 1);

    auto P = [&](int dx, int dy, fm::RGB c) {
        const int sx = dir > 0 ? ox + dx : ox + 14 - dx;
        const fm::RGB l = lit(c, lightAt(sx, dy), flash_, 150, 154, 176);
        d_.px(sx, dy, l.r, l.g, l.b);
    };
    auto R = [&](int dx, int dy, int w, int h, fm::RGB c) { for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) P(dx + i, dy + j, c); };

    for (int i = -2; i < 17; ++i) { const int sx = ox + i; const fm::RGB l = lit({90, 90, 100}, lightAt(sx, GROUND), 0, 18, 22, 34); d_.px(sx, GROUND, l.r, l.g, l.b); }   // shadow on the pavement

    const int by = stand ? y - 7 : y - 5;
    // tail
    if (stand) { P(0, by + 1, FUR); P(-1, by, FUR); P(-1 - (wag ? wagPh : 0), by - 1, FUR); P(-1, by - 2, FUR_LIGHT); }
    else { R(-1 + (wag ? wagPh : 0), by + 4, 2, 1, FUR); R(-2 + (wag ? wagPh : 0), by + 3, 1, 2, FUR); }
    // body
    if (!stand) {
        R(1, by + 1, 6, 5, FUR);
        R(5, by - 2, 4, 8, FUR);
        R(6, by + 4, 3, 2, FUR_LIGHT);
        R(5, by + 6, 2, 2, FUR);
        R(8, by + 6, 2, 2, FUR_DARK);
        R(1, by + 5, 4, 2, FUR_DARK);
    } else {
        R(1, by, 9, 4, FUR);
        R(2, by + 3, 7, 1, FUR_LIGHT);
        R(7, by - 1, 3, 3, FUR);
        for (int lx = 1; lx <= 9; lx += lx == 2 ? 6 : 1) {                    // legs at x = 1,2,8,9
            const fm::RGB c = (lx == 2 || lx == 9) ? FUR_DARK : FUR;
            for (int k = 4; k <= 7; ++k) P(lx, by + k, c);
        }
    }
    // head
    const int hy = stand ? by - 4 : by - 5, hx = stand ? 9 : 8;
    R(hx, hy, 4, 4, FUR);
    R(hx + 3, hy + 2, 3, 2, FUR_LIGHT);
    P(hx + 5, hy + 2, NOSE);
    P(hx + 2, hy + 1, blink ? FUR : NOSE);
    P(hx, hy - 1, FUR_DARK); P(hx + 1, hy - 1, FUR_DARK); P(hx + 1, hy - 2, FUR_DARK); P(hx + (twitch ? 0 : 1), hy - 3, FUR_DARK);
    P(hx + 3, hy - 1, FUR_DARK); P(hx + 2, hy - 1, FUR_DARK); P(hx + 2, hy - 2, FUR_DARK);
}

void RainyStopScene::drawShelterFront() {
    auto put = [&](int x, int y, fm::RGB c) { const fm::RGB l = lit(c, lightAt(x, y), flash_); d_.px(x, y, l.r, l.g, l.b); };
    for (int y = ROOF_Y + 3; y < GROUND; ++y) {                                                      // posts
        put(ROOF_L + 1, y, {130, 140, 158}); put(ROOF_L + 2, y, {70, 76, 92});
        put(ROOF_R - 2, y, {130, 140, 158}); put(ROOF_R - 1, y, {70, 76, 92});
    }
    for (int x = ROOF_L; x <= ROOF_R; ++x) {                                                         // roof
        put(x, ROOF_Y, {170, 184, 212});                                                             // wet top edge catches light
        put(x, ROOF_Y + 1, {96, 106, 128});
        put(x, ROOF_Y + 2, {34, 40, 52});
    }
}

// --- rain --------------------------------------------------------------------------------------

// Droplets that jump up from a surface and fall back; frame 0..7, amp 1 = small, 2 = bouncy.
void RainyStopScene::drawSplash(int x, int y, int frame, int amp) {
    if (frame < 0 || frame > 7) return;
    const int fade = 255 - frame * 28;
    const int h = frame * (8 - frame) * amp / 14;
    const int L = coneAt(x, y);
    const int r = c8((120 + L / 2) * fade / 255 + flash_), g = c8((150 + L / 3) * fade / 255 + flash_), b = c8((205 + L / 6) * fade / 255 + flash_);
    for (int s = -1; s <= 1; s += 2) d_.px(x + s * (1 + frame / 2), y - h, r, g, b);
    if (amp >= 2) { d_.px(x, y - h * 3 / 2, r, g, b); d_.px(x + (frame & 1 ? 1 : -1), y - h - 1, r * 3 / 4, g * 3 / 4, b * 3 / 4); }
    if (frame >= 2) { d_.px(x - frame / 2 - 1, y, r / 2, g / 2, b / 2); d_.px(x + frame / 2 + 1, y, r / 2, g / 2, b / 2); }
}

void RainyStopScene::drawSlowRain(uint32_t now, int rain) {
    constexpr int PERIOD = 84, TOP = -8;                       // length of one drop cycle in px (starts above the panel)
    const int n = 26 + rain * 10;
    for (int i = 0; i < n; ++i) {
        const int vel = 4 + val(O_SPEED) * 3 + (int)(poly::hash2(i, 1) % 4);             // px / s: 8..35, default 13 (the old look had ~34-70)
        const uint64_t s = (uint64_t)now * (uint32_t)vel / 1000 + poly::hash2(i, 2) % PERIOD;
        const int pos = (int)(s % PERIOD), cyc = (int)(s / PERIOD);
        const uint32_t h = poly::hash2(i, cyc + 100);
        const int x0 = (int)(h % 76) - 6;
        const bool onRoof = x0 + ROOF_Y / 10 >= ROOF_L && x0 + ROOF_Y / 10 <= ROOF_R;
        const int yl = onRoof ? ROOF_Y - 1 : 50 + (int)((h >> 12) % 13);              // where the drop lands
        const int y = pos + TOP;
        auto sheltered = [&](int x, int yy) { return !onRoof && x > ROOF_L && x < ROOF_R && yy > ROOF_Y + 1; };
        if (y < yl) {
            for (int k = 0; k < 3; ++k) {
                const int yy = y - k, xx = x0 + yy / 10;
                if (yy < 0 || sheltered(xx, yy)) continue;
                const int L = coneAt(xx, yy), a = 255 - k * 85;
                d_.px(xx, yy, c8(((104 + L * 4 / 5) * a >> 8) + flash_), c8(((134 + L * 3 / 5) * a >> 8) + flash_), c8(((196 + L / 3) * a >> 8) + flash_ * 6 / 5));
            }
        } else if (y < yl + 8) {
            const int xl = x0 + yl / 10;
            if (!sheltered(xl, yl)) drawSplash(xl, yl, y - yl, 1);
        }
    }
}

void RainyStopScene::drawComicRain(uint32_t now, int rain) {
    // streaks that hang in the air: each one fades in and out in place, then reappears elsewhere
    const int n = 26 + rain * 9;
    for (int i = 0; i < n; ++i) {
        const uint32_t hp = poly::hash2(i, 5);
        const int life = 700 + (int)(hp % 700);
        const uint32_t t = now + (hp >> 8) % 1400;
        const int ph = (int)(t % (uint32_t)life), cyc = (int)(t / (uint32_t)life);
        const uint32_t h = poly::hash2(i, cyc + 300);
        const int x0 = (int)(h % 72) - 4, y0 = (int)((h >> 8) % 62) - 2, len = 4 + (int)((h >> 16) % 3);
        const int a = min(ph, life - ph) * 255 / (life / 2);                           // 0..255..0
        if (a < 70) continue;
        for (int k = 0; k < len; ++k) {
            const int x = x0 + k / 3, y = y0 + k;
            if (y < 0 || y > 63) continue;
            if (x > ROOF_L && x < ROOF_R && y >= ROOF_Y - 1) continue;                // stops at the roof
            const int L = coneAt(x, y), v = a * (k == len - 1 ? 255 : 150 + k * 12) / 255;
            d_.px(x, y, c8(((112 + L * 4 / 5) * v >> 8) + flash_), c8(((142 + L * 3 / 5) * v >> 8) + flash_), c8(((205 + L / 3) * v >> 8) + flash_ * 6 / 5));
        }
    }
    // splashes: the rain bounces off the ground
    const int ng = 9 + rain * 3;
    for (int i = 0; i < ng; ++i) {
        const uint32_t hp = poly::hash2(i, 6);
        const int tp = 600 + (int)(hp % 400);
        const uint32_t t = now + (hp >> 8) % 1000;
        const int local = (int)(t % (uint32_t)tp);
        if (local >= 8 * 55) continue;
        const uint32_t h = poly::hash2(i, (int)(t / (uint32_t)tp) + 500);
        const int x = (int)(h % 64), y = 50 + (int)((h >> 8) % 13);
        if (x > ROOF_L && x < ROOF_R && y <= 56) continue;                             // dry under the shelter
        drawSplash(x, y, local / 55, 2);
    }
    // ... and off the roof
    const int nr = 3 + rain * 2;
    for (int i = 0; i < nr; ++i) {
        const uint32_t hp = poly::hash2(i, 7);
        const int tp = 500 + (int)(hp % 400);
        const uint32_t t = now + (hp >> 8) % 1000;
        const int local = (int)(t % (uint32_t)tp);
        if (local >= 8 * 55) continue;
        const uint32_t h = poly::hash2(i, (int)(t / (uint32_t)tp) + 700);
        drawSplash(ROOF_L + (int)(h % (ROOF_R - ROOF_L + 1)), ROOF_Y - 1, local / 55, 2);
    }
}

void RainyStopScene::drawDrips(uint32_t now) {
    // water running off both ends of the roof: a drop gathers, falls and splashes on the pavement
    for (int i = 0; i < 4; ++i) {
        const int x = (i & 1) ? ROOF_R + 1 : ROOF_L - 1;
        const int period = 1700 + i * 430;
        const int t = (int)((now + (uint32_t)i * 700) % (uint32_t)period);
        if (t < 700) {
            const int y = ROOF_Y + 3 + t * t * (GROUND - ROOF_Y - 3) / (700 * 700);
            d_.px(x, y, 150, 180, 224);
            if (y > ROOF_Y + 4) d_.px(x, y - 1, 70, 90, 128);
        } else if (t < 700 + 8 * 50) {
            drawSplash(x, GROUND + 1, (t - 700) / 50, 1);
        } else if (t < 1100) {
            d_.px(x, ROOF_Y + 3, 90, 112, 156);                                    // next drop gathers on the edge
        }
    }
}

// --- frame -------------------------------------------------------------------------------------

void RainyStopScene::render(uint32_t now) {
    const int rain = val(O_RAIN);
    // lightning: a short flash every ~14 s
    flash_ = 0;
    if (val(O_THUNDER)) {
        const uint32_t c = now % 14000;
        if (c < 90) flash_ = 60; else if (c > 220 && c < 300) flash_ = 40;
    }
    // lamp flicker
    lamp_ = 255;
    if (val(O_FLICKER)) {
        const uint32_t c = now % 9000;
        if (c > 6000 && c < 6060) lamp_ = 90; else if (c > 6120 && c < 6160) lamp_ = 170;
    }
    drawBackdrop(now);
    drawGround(now);
    drawLamp();
    drawSign();
    drawShelter(now);
    drawDog(now);
    drawShelterFront();
    if (val(O_STYLE) == 1) drawComicRain(now, rain); else drawSlowRain(now, rain);
    drawDrips(now);
}
