#include "IssTrackerScene.h"
#include "display/TextRenderer.h"

IssTrackerScene::IssTrackerScene(DisplayDriver& display, IssOrbit& orbit, TimeService& time)
    : BaseScene(display), orbit_(orbit), time_(time) {
    addToggle("track", "Show ground track", true);
    addToggle("night", "Day/night shading", true);
    addToggle("info", "Show coordinates", true);
    addSelect("style", "Map style", "Minimal (coastlines)|Filled", 0);
}

String IssTrackerScene::info() const {
    char buf[48];
    snprintf(buf, sizeof(buf), "%.1f / %.1f", lat_, lon_);
    return String(buf);
}

void IssTrackerScene::render(uint32_t now) {
    const time_t utc = time_.utcNow();
    if (lastShadeMs_ == 0 || now - lastShadeMs_ >= 30000UL) {
        map_.setTime(utc);
        lastShadeMs_ = now ? now : 1;
    }
    d_.clear();
    if (val(O_STYLE) == 0) map_.drawMinimal(d_, val(O_NIGHT), false);   // true proportions, centred, like the world map
    else map_.draw(d_, val(O_NIGHT), true, false);
    const int oy = map_.offsetY();
    if (!orbit_.valid() || utc == 0) {
        TextRenderer::drawString(d_, 0, 1, "Set ISS pos.", 2, 54, fm::to565({255, 200, 80}));
        TextRenderer::drawString(d_, 0, 1, "in web UI", 2, 3, fm::to565({170, 180, 190}));
        return;
    }
    orbit_.positionAt(utc, lat_, lon_);

    if (val(O_TRACK)) {                  // past (dim, dotted) and future (bright) ground track
        for (int i = -PAST_PTS; i < FUTURE_PTS; ++i) {
            float la, lo; int x, y;
            orbit_.positionAt(utc + i * TRACK_STEP_S, la, lo);
            if (!MapView::project(la, lo, x, y)) continue;
            if (i >= 0) d_.px(x, y + oy, 0, 210, 230);
            else if ((i & 1) == 0) d_.px(x, y + oy, 0, 90, 110);
        }
    }
    int x, y;
    if (MapView::project(lat_, lon_, x, y)) {
        y += oy;
        const bool on = (now / 400) & 1;
        for (int dx = -1; dx <= 1; ++dx)
            for (int dy = -1; dy <= 1; ++dy) d_.px(x + dx, y + dy, on ? 255 : 160, on ? 40 : 20, on ? 40 : 20);
        d_.px(x, y, 255, 255, 255);
    }

    // status line below the map (rows 54..60): LIVE (green) / EST (yellow) / OLD (orange) by age of the seed
    const long ageH = (long)((utc - orbit_.seedTime()) / 3600);
    const char* label = ageH < 12 ? "LIVE" : (ageH < 48 ? "EST" : "OLD");
    const fm::RGB labelColor = ageH < 12 ? fm::RGB{80, 255, 120} : (ageH < 48 ? fm::RGB{255, 210, 60} : fm::RGB{255, 130, 40});
    char buf[24];
    if (val(O_INFO)) {                   // coordinates on top, one decimal: 35.0N 60.0W (mini font so that 3-digit longitudes still fit)
        snprintf(buf, sizeof(buf), "%.1f%c %.1f%c", fabsf(lat_), lat_ >= 0 ? 'N' : 'S', fabsf(lon_), lon_ >= 0 ? 'E' : 'W');
        TextRenderer::drawString(d_, TextRenderer::FONT_MINI, 1, buf, 2, 4, fm::to565({190, 205, 225}));
    }
    TextRenderer::drawString(d_, TextRenderer::FONT_MINI, 1, "ISS POS", 2, 55, fm::to565({150, 165, 185}));
    TextRenderer::drawString(d_, 0, 1, label, 2 + TextRenderer::width(TextRenderer::FONT_MINI, 1, "ISS POS") + 3, 54, fm::to565(labelColor));
}
