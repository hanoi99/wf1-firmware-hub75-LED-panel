#pragma once

#include "BaseScene.h"

// Original night scene: the blond dog sits on top of the round crown of a giant camphor tree
// (only the crown is in the picture, no branches). Glossy leaves sway in the wind and catch the moonlight,
// stars twinkle between drifting clouds, fireflies glow, now and then a shooting star.
// Mode "Stargazing": the dog looks up at the sky. Mode "Flute": he plays a little flute and
// musical notes float up into the night. Fully procedural, no frame buffers.
class CamphorTreeScene : public BaseScene {
public:
    explicit CamphorTreeScene(DisplayDriver& display);
    const char* id() const override { return "tree"; }
    const char* title() const override { return "Camphor tree"; }
    uint16_t frameIntervalMs() const override { return 40; }
    void begin() override {}

protected:
    void render(uint32_t now) override;

private:
    enum { O_MODE, O_CLOUDS, O_WIND, O_FLY };
    int cloudAt(int x, int y, uint32_t now) const;          // 0..~110 cloud density
    fm::RGB skyAt(int x, int y, uint32_t now) const;
    fm::RGB leafAt(int x, int y, int layer, int top, int sway, uint32_t now) const;
    void drawDog(uint32_t now);
    void drawNotes(uint32_t now, int fx, int fy);
    void drawStars(uint32_t now, const int* topMid);
    void drawFireflies(uint32_t now);
};
