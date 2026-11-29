#pragma once

#include "BaseScene.h"

// Original night scene: an old mossy forest with glowing wisps, fireflies and ferns swaying in the wind.
// Fully procedural, no frame buffers.
class GlowForestScene : public BaseScene {
public:
    explicit GlowForestScene(DisplayDriver& display);
    const char* id() const override { return "glow"; }
    const char* title() const override { return "Glowing forest"; }
    uint16_t frameIntervalMs() const override { return 50; }

    void begin() override {}

protected:
    void render(uint32_t now) override;

private:
    enum { O_WIND, O_FLIES, O_WISPS };
    void trunk(int x0, int w, int lean, int sway, fm::RGB dark, fm::RGB moss, uint32_t seed);
    void fern(int cx, int base, int sway, uint32_t seed);
};
