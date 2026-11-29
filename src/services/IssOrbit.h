#pragma once
#include <Arduino.h>
#include <math.h>
#include <time.h>
#include "storage/SettingsStore.h"

// Offline ISS model: a circular orbit (inclination 51.64 deg, period ~92.7 min) that is seeded ONCE
// with a real position (latitude, longitude, heading north/south) and the UTC time of that
// observation. From then on the position is calculated; no network access and almost no RAM.
// The error grows slowly (a few degrees per day), so re-seed it from time to time.
class IssOrbit {
public:
    static constexpr double INC = 51.64 * M_PI / 180.0;
    static constexpr double PERIOD_S = 5560.0;           // period of the argument of latitude
    static constexpr double OMEGA_E = 7.2921159e-5;      // Earth rotation [rad/s]
    static constexpr double NODE_REGRESSION = -1.01e-6;  // orbit plane drift [rad/s] (~ -5 deg/day)

    bool valid() const { return valid_; }
    time_t seedTime() const { return t0_; }

    // Seed from an observed position; ascending = moving north.
    void seed(float latDeg, float lonDeg, bool ascending, time_t utc) {
        double s = sin(latDeg * M_PI / 180.0) / sin(INC);
        s = s > 1.0 ? 1.0 : (s < -1.0 ? -1.0 : s);
        u0_ = asin(s);
        if (!ascending) u0_ = M_PI - u0_;
        // Earth-fixed longitude of the ascending node at t0
        node0_ = lonDeg * M_PI / 180.0 - atan2(cos(INC) * sin(u0_), cos(u0_));
        t0_ = utc;
        lat0_ = latDeg; lon0_ = lonDeg; asc_ = ascending;
        valid_ = utc > 1000000000;
    }
    void clear() { valid_ = false; }
    float seedLat() const { return lat0_; }
    float seedLon() const { return lon0_; }
    bool seedAscending() const { return asc_; }

    // Position at the given UTC time.
    void positionAt(time_t utc, float& latDeg, float& lonDeg) const {
        if (!valid_) { latDeg = lonDeg = 0; return; }
        const double dt = (double)(utc - t0_);
        const double u = u0_ + 2.0 * M_PI / PERIOD_S * dt;
        latDeg = (float)(asin(sin(INC) * sin(u)) * 180.0 / M_PI);
        double lon = node0_ + (NODE_REGRESSION - OMEGA_E) * dt + atan2(cos(INC) * sin(u), cos(u));
        lon = fmod(lon + M_PI, 2.0 * M_PI);
        if (lon < 0) lon += 2.0 * M_PI;
        lonDeg = (float)((lon - M_PI) * 180.0 / M_PI);
    }

    // Persistence (NVS keys <= 15 chars). Latitude/longitude stored in 1/100 degree.
    void load(SettingsStore& s) {
        const int32_t t = s.getInt("iss.t", 0);
        if (t <= 0) return;
        seed(s.getInt("iss.lat", 0) / 100.0f, s.getInt("iss.lon", 0) / 100.0f, s.getInt("iss.asc", 1) != 0, (time_t)t);
    }
    void save(SettingsStore& s) const {
        s.putInt("iss.lat", (int32_t)lroundf(lat0_ * 100.0f));
        s.putInt("iss.lon", (int32_t)lroundf(lon0_ * 100.0f));
        s.putInt("iss.asc", asc_ ? 1 : 0);
        s.putInt("iss.t", (int32_t)t0_);
    }

private:
    bool valid_ = false, asc_ = true;
    double u0_ = 0, node0_ = 0;
    time_t t0_ = 0;
    float lat0_ = 0, lon0_ = 0;
};
