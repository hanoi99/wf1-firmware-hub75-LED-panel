#pragma once

#include "BaseScene.h"

// Original night scene: a deep blue sky full of twinkling stars, slowly drifting clouds and bushy
// hills that wave in the wind, with a small cottage with a lit window. Fully procedural.
class StarHillsScene : public BaseScene {
public:
    explicit StarHillsScene(DisplayDriver& display);
    const char* id() const override { return "hills"; }
    const char* title() const override { return "Starry hills"; }
    uint16_t frameIntervalMs() const override { return 60; }

    void begin() override {}

protected:
    void render(uint32_t now) override;

private:
    enum { O_WIND, O_CLOUDS, O_STARS, O_SHOOT };
};
