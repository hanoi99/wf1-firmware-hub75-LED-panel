#include "WorldClockScene.h"
#include "display/TextRenderer.h"

WorldClockScene::WorldClockScene(DisplayDriver& display, TimeService& time, HomeLocation& home)
    : BaseScene(display), time_(time), home_(home) {
    addSelect("view", "View", "Map with clock|Map only (large)", 1);
    addSelect("zone", "Main time (with clock)", "Local time|UTC", 0);
    addToggle("secs", "Seconds bar (with clock)", true);
    addToggle("night", "Day/night shading", true);
    addToggle("home", "Home marker", true);
    addSelect("style", "Style", "Minimal (coastlines)|Filled", 0);
}

void WorldClockScene::render(uint32_t now) {
    const time_t utc = time_.utcNow();
    if (lastShadeMs_ == 0 || now - lastShadeMs_ >= 30000UL) {   // sun moves ~0.25 deg/min
        map_.setTime(utc);
        lastShadeMs_ = now ? now : 1;
    }
    d_.clear();
    const bool mapOnly = val(O_VIEW) == 1;
    const bool minimal = val(O_STYLE) == 0;
    const uint8_t halves = 2;   // always the true proportions (no stretching), also in the filled style
    if (halves != lastSy_) { lastSy_ = halves; map_.setScale(halves); map_.setTime(utc); lastShadeMs_ = now ? now : 1; }
    if (minimal) map_.drawMinimal(d_, val(O_NIGHT), true);
    else map_.draw(d_, val(O_NIGHT), true, true);
    if (val(O_HOME) && ((now / 500) & 1)) {
        int x, y;
        if (MapView::project(home_.lat, home_.lon, x, y, halves))
            d_.px(x, y + map_.offsetY(), 255, minimal ? 70 : 40, minimal ? 200 : 40);
    }
    if (mapOnly) return;

    if (minimal) {            // true-proportion map in the middle, one clock line underneath (rows 54..60)
        struct tm lt{}, gm2{};
        if (utc == 0 || !time_.getLocalTime(lt)) {
            TextRenderer::drawString(d_, 0, 1, "Time unset", 2, 54, fm::to565({255, 120, 80}));
            return;
        }
        gmtime_r(&utc, &gm2);
        const struct tm& m = val(O_ZONE) == 1 ? gm2 : lt;
        const bool day = map_.isDay(home_.lat, home_.lon);       // DAY / NGT refers to your home position
        char tb[24];
        snprintf(tb, sizeof(tb), "%02d:%02d %s", m.tm_hour, m.tm_min, day ? "DAY" : "NGT");
        const fm::RGB c = day ? fm::RGB{255, 205, 60} : fm::RGB{70, 120, 255};
        TextRenderer::drawString(d_, 0, 1, tb, 2, 54, fm::to565(c));
        if (val(O_SECS)) {
            const int len = (m.tm_sec * 60) / 59;
            for (int x = 0; x < 60; ++x) {
                const fm::RGB b = x <= len ? fm::scale(c, 120) : fm::scale(c, 14);
                d_.px(2 + x, 62, b.r, b.g, b.b);
            }
        }
        return;
    }

    struct tm local{}, gm{};
    if (utc == 0 || !time_.getLocalTime(local)) {
        TextRenderer::drawString(d_, 0, 1, "Time unset", 2, 40, fm::to565({255, 120, 80}));
        return;
    }
    gmtime_r(&utc, &gm);
    const bool showUtc = val(O_ZONE) == 1;
    const struct tm& main = showUtc ? gm : local;
    const struct tm& sub = showUtc ? local : gm;

    char buf[32];
    snprintf(buf, sizeof(buf), "%02d:%02d", main.tm_hour, main.tm_min);
    const fm::RGB c = showUtc ? fm::RGB{255, 210, 120} : fm::RGB{90, 220, 255};
    TextRenderer::drawString(d_, 0, 2, buf, 2, 30, fm::to565(c));
    if (val(O_SECS)) {
        const int len = (main.tm_sec * 60) / 59;
        for (int x = 0; x < 60; ++x) {
            const fm::RGB b = x <= len ? fm::scale(c, 180) : fm::scale(c, 24);
            d_.px(2 + x, 46, b.r, b.g, b.b);
        }
    }
    snprintf(buf, sizeof(buf), "%04d-%02d-%02d", main.tm_year + 1900, main.tm_mon + 1, main.tm_mday);
    TextRenderer::drawString(d_, 0, 1, buf, 2, 49, fm::to565({190, 205, 220}));
    snprintf(buf, sizeof(buf), "%s %02d:%02d", showUtc ? "LOC" : "UTC", sub.tm_hour, sub.tm_min);
    TextRenderer::drawString(d_, 0, 1, buf, 2, 57, fm::to565({110, 125, 145}));
}
