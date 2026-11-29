#pragma once

#include "BaseScene.h"
#include "MapView.h"
#include "services/IssOrbit.h"
#include "services/TimeService.h"

// ISS on the world map with its ground track. Fully offline: the position is calculated by IssOrbit
// from a one-time seed that is entered in the web UI (card "ISS position").
class IssTrackerScene : public BaseScene {
public:
    IssTrackerScene(DisplayDriver& display, IssOrbit& orbit, TimeService& time);
    const char* id() const override { return "iss"; }
    const char* title() const override { return "ISS tracker"; }
    const char* category() const override { return "info"; }
    bool available() const override { return time_.isValid() && orbit_.valid(); }
    uint16_t frameIntervalMs() const override { return 100; }
    void begin() override { lastShadeMs_ = 0; }
    String info() const override;

protected:
    void render(uint32_t now) override;

private:
    enum { O_TRACK, O_NIGHT, O_INFO, O_STYLE };
    static constexpr int PAST_PTS = 30, FUTURE_PTS = 60, TRACK_STEP_S = 90;

    IssOrbit& orbit_;
    TimeService& time_;
    MapView map_;
    uint32_t lastShadeMs_ = 0;
    float lat_ = 0, lon_ = 0;
};
