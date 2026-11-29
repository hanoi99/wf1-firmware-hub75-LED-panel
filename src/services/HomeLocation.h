#pragma once
#include <Arduino.h>
#include "storage/SettingsStore.h"

// The user's own position (home marker and DAY/NGT label on the world map).
// Default: Frankfurt am Main. Editable in the web UI and stored in NVS (1/100 degree).
class HomeLocation {
public:
    static constexpr float DEFAULT_LAT = 50.11f, DEFAULT_LON = 8.68f;
    float lat = DEFAULT_LAT, lon = DEFAULT_LON;

    void load(SettingsStore& s) {
        if (s.getInt("home.set", 0) == 0) return;
        lat = s.getInt("home.lat", (int32_t)(DEFAULT_LAT * 100)) / 100.0f;
        lon = s.getInt("home.lon", (int32_t)(DEFAULT_LON * 100)) / 100.0f;
    }
    void set(float newLat, float newLon, SettingsStore& s) {
        lat = newLat; lon = newLon;
        s.putInt("home.lat", (int32_t)lroundf(lat * 100.0f));
        s.putInt("home.lon", (int32_t)lroundf(lon * 100.0f));
        s.putInt("home.set", 1);
    }
};
