#pragma once
// Shared world-map renderer (64x26 equirectangular) with day/night shading and a
// terminator curve. Rows can be stretched (scale 2) to fill more of the 64x64 panel.
#include <math.h>
#include <time.h>
#include "data/WorldMap.h"
#include "display/DisplayDriver.h"
#include "display/FastMath.h"
#include "services/SolarCalc.h"

class MapView {
public:
    static constexpr int W = WorldMap::W;
    static constexpr int H = WorldMap::H;

    // Vertical stretch in halves: 2 = 1.0x (26 rows), 3 = 1.5x (39 rows), 4 = 2.0x (52 rows).
    // The shading is recomputed per output row, so the terminator stays smooth.
    void setScale(uint8_t halves) { sy_ = halves < 2 ? 2 : halves > 4 ? 4 : halves; }
    int rows() const { return H * sy_ / 2; }
    void setTop(int y) { top_ = y; }                      // fixed top row; default: centred on the panel
    int offsetY() const { return top_ >= 0 ? top_ : (64 - rows()) / 2; }

    // Recomputes the shading for the given UTC time (utc == 0: no shading).
    void setTime(time_t utc) {
        hasSun_ = utc != 0;
        if (!hasSun_) return;
        const SunPos sun = sunPosition(utc);
        subLon_ = (float)sun.subLonDeg;
        decl_ = (float)sun.declRad;
        const float sd = sinf(decl_), cd = cosf(decl_);
        sd_ = sd; cd_ = cd;
        float* cosH = cosH_;
        for (int x = 0; x < W; ++x) cosH[x] = cosf((lonOf(x) - subLon_) * 0.0174533f);
        for (int y = 0; y < rows(); ++y) {
            const float lat = latOf(y) * 0.0174533f;
            const float sp = sinf(lat) * sd, cp = cosf(lat) * cd;
            for (int x = 0; x < W; ++x) {
                const float s = sp + cp * cosH[x];
                sinEl_[y][x] = (int8_t)constrain((int)lroundf(s * 127.0f), -127, 127);
            }
        }
    }

    void draw(DisplayDriver& d, bool night, bool terminator, bool sun) const {
        static const fm::RGB DAY_SEA{18, 60, 150}, DAY_LAND{70, 170, 70};
        static const fm::RGB NIGHT_SEA{3, 6, 24}, NIGHT_LAND{16, 34, 20};
        const bool shade = night && hasSun_;
        const int oy = offsetY();
        for (int y = 0; y < rows(); ++y) {
            for (int x = 0; x < W; ++x) {
                const bool land = landPx(x, y);
                fm::RGB c = land ? DAY_LAND : DAY_SEA;
                if (shade) {
                    const int s = sinEl_[y][x];  // twilight ramp from sin(el) -0.11 .. +0.05
                    const uint8_t f = (uint8_t)constrain(((s + 14) * 255) / 20, 0, 255);
                    c = fm::mix(land ? NIGHT_LAND : NIGHT_SEA, c, f);
                }
                if (terminator && hasSun_ && onTerminator(x, y)) c = {255, 180, 50};
                d.px(x, y + oy, c.r, c.g, c.b);
            }
        }
        if (sun && hasSun_) {
            int sx, sy;
            if (project(decl_ / 0.0174533f, subLon_, sx, sy, sy_)) {
                sy += oy;
                d.px(sx, sy, 255, 240, 80);
                d.px(sx - 1, sy, 255, 200, 40); d.px(sx + 1, sy, 255, 200, 40);
                d.px(sx, sy - 1, 255, 200, 40); d.px(sx, sy + 1, 255, 200, 40);
            }
        }
    }

    // Minimal look: only coastlines (green by day, blue by night), orange terminator, small sun mark.
    void drawOutline(DisplayDriver& d, bool night, bool sun) const {
        static const fm::RGB DAY{70, 215, 110}, NIGHT{40, 100, 235}, TERM{255, 170, 40};
        const int oy = offsetY();
        for (int y = 0; y < rows(); ++y) {
            for (int x = 0; x < W; ++x) {
                const bool term = hasSun_ && night && onTerminator(x, y);
                const bool coast = landPx(x, y) && (!landPx(x - 1, y) || !landPx(x + 1, y) || !landPx(x, y - 1) || !landPx(x, y + 1));
                if (!coast && !term) continue;
                fm::RGB c = DAY;
                if (hasSun_ && night) {
                    const int sv = sinEl_[y][x];
                    c = fm::mix(NIGHT, DAY, (uint8_t)constrain(((sv + 14) * 255) / 20, 0, 255));
                }
                if (term) c = TERM;
                d.px(x, y + oy, c.r, c.g, c.b);
            }
        }
        if (sun && hasSun_ && night) {
            int sx, sy;
            if (project(decl_ / 0.0174533f, subLon_, sx, sy, sy_)) {
                sy += oy;
                d.px(sx, sy, 255, 230, 90);
                d.px(sx - 1, sy, 150, 110, 30); d.px(sx + 1, sy, 150, 110, 30);
                d.px(sx, sy - 1, 150, 110, 30); d.px(sx, sy + 1, 150, 110, 30);
            }
        }
    }

    // Minimal look with the proportions of a normal world map (scale 1.0, centred) inside a taller
    // day/night "curve box": 12 free rows above and below (BOX_TOP..BOX_TOP+BOX_ROWS-1), covering the
    // latitudes +-LAT_BOX (stretched taller than the map). The orange terminator is drawn over the whole box, the coastlines are
    // green by day and dark blue by night (smooth twilight), shaded with the same box geometry.
    static constexpr int BOX_TOP = 12, BOX_ROWS = 40;
    static constexpr float LAT_BOX = 90.0f;   // pole to pole: the terminator (max latitude 90-|declination|) always stays inside the box, so the line is never cut off
    void drawMinimal(DisplayDriver& d, bool night, bool sun) const {
        static const fm::RGB DAY{70, 215, 110}, NIGHTC{18, 52, 175}, TERM{255, 170, 40};
        const bool shade = night && hasSun_;
        const int oy = offsetY();
        float sp[BOX_ROWS], cp[BOX_ROWS];
        if (shade)
            for (int r = 0; r < BOX_ROWS; ++r) {
                const float lat = (LAT_BOX - (r + 0.5f) * 2.0f * LAT_BOX / BOX_ROWS) * 0.0174533f;
                sp[r] = sinf(lat) * sd_; cp[r] = cosf(lat) * cd_;
            }
        // coastlines
        for (int y = 0; y < rows(); ++y) {
            const int r = oy + y - BOX_TOP;
            for (int x = 0; x < W; ++x) {
                if (!(landPx(x, y) && (!landPx(x - 1, y) || !landPx(x + 1, y) || !landPx(x, y - 1) || !landPx(x, y + 1)))) continue;
                fm::RGB c = DAY;
                if (shade && r >= 0 && r < BOX_ROWS) {
                    const int s = (int)lroundf((sp[r] + cp[r] * cosH_[x]) * 127.0f);
                    c = fm::mix(NIGHTC, DAY, (uint8_t)constrain(((s + 14) * 255) / 20, 0, 255));
                }
                d.px(x, y + oy, c.r, c.g, c.b);
            }
        }
        // terminator over the whole box: a pixel is marked where day/night differs from its right or lower neighbour
        if (shade) {
            int8_t rowA[W], rowB[W];
            int8_t* cur = rowA; int8_t* nxt = rowB;
            for (int x = 0; x < W; ++x) cur[x] = (sp[0] + cp[0] * cosH_[x]) < 0 ? 1 : 0;
            for (int r = 0; r < BOX_ROWS; ++r) {
                const bool last = r + 1 >= BOX_ROWS;
                if (!last) for (int x = 0; x < W; ++x) nxt[x] = (sp[r + 1] + cp[r + 1] * cosH_[x]) < 0 ? 1 : 0;
                for (int x = 0; x < W; ++x)
                    if (cur[x] != cur[(x + 1) % W] || (!last && cur[x] != nxt[x]))
                        d.px(x, BOX_TOP + r, TERM.r, TERM.g, TERM.b);
                int8_t* t = cur; cur = nxt; nxt = t;
            }
        }
        if (sun && hasSun_) {
            int sx, sy;
            if (project(decl_ / 0.0174533f, subLon_, sx, sy)) {
                sy += oy;
                d.px(sx, sy, 255, 230, 90);
                d.px(sx - 1, sy, 150, 110, 30); d.px(sx + 1, sy, 150, 110, 30);
                d.px(sx, sy - 1, 150, 110, 30); d.px(sx, sy + 1, 150, 110, 30);
            }
        }
    }

    // True if the sun is above the horizon at the given position (always true without a time).
    bool isDay(float latDeg, float lonDeg) const {
        if (!hasSun_) return true;
        const float lat = latDeg * 0.0174533f;
        return sinf(lat) * sd_ + cosf(lat) * cd_ * cosf((lonDeg - subLon_) * 0.0174533f) > 0;
    }

    // Map pixel for a position (y without the vertical centring offset). halves: see setScale().
    static bool project(float lat, float lon, int& x, int& y, int halves = 2) {
        x = (int)floorf((lon + 180.0f) * W / 360.0f);
        y = (int)floorf((WorldMap::LAT_TOP - lat) * H * halves / 2 / (WorldMap::LAT_TOP - WorldMap::LAT_BOT));
        if (x < 0) x += W;
        if (x >= W) x -= W;
        return y >= 0 && y < H * halves / 2;
    }
    static bool landAt(float lat, float lon) {
        int x, y;
        return project(lat, lon, x, y) && WorldMap::isLand(x, y);
    }
    bool hasSun() const { return hasSun_; }

private:
    bool landPx(int x, int y) const {
        if (x < 0 || x >= W || y < 0 || y >= rows()) return false;
        return WorldMap::isLand(x, y * 2 / sy_);
    }
    static float lonOf(int x) { return -180.0f + (x + 0.5f) * 360.0f / W; }
    float latOf(int y) const { return WorldMap::LAT_TOP - (y + 0.5f) * (WorldMap::LAT_TOP - WorldMap::LAT_BOT) / rows(); }
    bool onTerminator(int x, int y) const {
        const bool a = sinEl_[y][x] < 0;
        if (x + 1 < W && a != (sinEl_[y][x + 1] < 0)) return true;
        if (y + 1 < rows() && a != (sinEl_[y + 1][x] < 0)) return true;
        return false;
    }
    int8_t sinEl_[H * 2][W]{};
    uint8_t sy_ = 2;
    int top_ = -1;
    float subLon_ = 0, decl_ = 0, sd_ = 0, cd_ = 1;
    float cosH_[W]{};
    bool hasSun_ = false;
};
