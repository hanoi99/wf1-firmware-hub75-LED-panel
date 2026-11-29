#pragma once

#include "BaseScene.h"

// Original night scene: a rainy bus stop. A blond dog waits under the roof of a small shelter while rain
// falls on a pine forest backdrop under a cloudy sky. A street lamp throws a cone of light; wet pavement,
// puddles with ripples, optional lightning and lamp flicker.
// Two rain looks (option "Rain style"): slow falling drops, or "comic" rain that hangs in the air as
// flickering streaks and bounces off the roof and the ground.
// Everything is derived from the time (no per-drop state), so the scene needs almost no RAM.
class RainyStopScene : public BaseScene {
public:
    explicit RainyStopScene(DisplayDriver& display);
    const char* id() const override { return "stop"; }
    const char* title() const override { return "Rainy bus stop"; }
    uint16_t frameIntervalMs() const override { return 40; }

    void begin() override {}

protected:
    void render(uint32_t now) override;

private:
    enum { O_RAIN, O_STYLE, O_SPEED, O_FLICKER, O_THUNDER };

    int coneAt(int x, int y) const;                    // 0..255 light of the lamp cone (air and objects)
    int lightAt(int x, int y) const;                   // cone + light pool on the ground
    fm::RGB backdrop(int x, int y, uint32_t now) const;     // sky, clouds, forest, bushes
    void drawBackdrop(uint32_t now);
    void drawGround(uint32_t now);
    void drawLamp();
    void drawSign();
    void drawShelter(uint32_t now);
    void drawShelterFront();
    void drawDog(uint32_t now);
    void drawSplash(int x, int y, int frame, int amp);
    void drawSlowRain(uint32_t now, int rain);
    void drawComicRain(uint32_t now, int rain);
    void drawDrips(uint32_t now);

    int lamp_ = 255;     // lamp brightness (flicker)
    int flash_ = 0;      // lightning
};
