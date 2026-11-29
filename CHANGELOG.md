# Changelog

All notable changes to the WF1 LED matrix firmware. Older patch notes from the `0.1.x` series are kept in `docs/history/`.

## 0.2.38-dev
- Camphor tree: flute mode is calmer (3 notes, rising much slower, slower head bob and tail).
- Rainy bus stop: new option "Fall speed (slow drops)" (1-10); default is slower than before.
- Night drive (front view): lamps and road dashes now move from the front of the car towards the horizon (forward driving), tyres stick out less, the grille has a complete chrome frame, the small lights under the headlights are replaced by black/grey air intakes. Speed range is now 1-10 (both views).
- ISS: status line reads "ISS POS LIVE"; coordinates use the small font so three-digit longitudes fit.
- World map: the filled style is no longer stretched; it uses the same undistorted proportions as the minimal style.
- Night drive: the front view now shows the car straight from the front (symmetric, road runs to a central vanishing point) instead of the distorted diagonal view.
- World map / ISS: the day/night line is continuous (the curve box now reaches pole to pole, so it is no longer cut off at 70 degrees; also closed across the date line). ISS coordinates on the display have one decimal; "(simulated)" removed from the ISS scene.
- Web UI: scene emoji/symbol icons removed.
- Camphor tree: head always joined to the body; the flute is now a small beige/brown ocarina.
- New scene **Camphor tree** (`tree`): the blond dog sits on top of the round crown of a giant camphor tree (only the crown is visible, no branches) under a starry, cloudy night sky with moon, shooting stars and fireflies. Option "Dog": stargazing, or playing a little flute with musical notes floating up; plus clouds, wind and fireflies options.
- Rainy bus stop reworked: the blond dog from the dog scene waits under a bus shelter (sits, stands, looks left/right), the street lamp has a real cone of light with a light pool on the wet pavement, natural backdrop (cloudy sky with moon glow, layered pine forest, bushes, distant windows), slower rain. New option "Rain style": slow drops, or comic rain that hangs in the air as flickering streaks and bounces off roof and ground.
- New original night scenes: **Glowing forest** (mossy trunks, swaying ferns, fireflies, drifting wisps), **Starry hills** (twinkling stars, shooting stars, slow clouds, wind-swayed hills, cottage) and **Rainy bus stop** (heavy rain, lamp, puddle ripples, optional lightning). All procedural, no frame buffers.

## 0.2.37-dev
- World map (minimal style): the map now has the proportions of a normal world map (1:1, 64x26, centred). The day/night curve spans its own 40-row box (rows 12..51, 12 free rows above and below) and is slightly taller than the map. Coastlines are green by day and dark blue by night.
- Clock line: `HH:MM DAY` in yellow or `HH:MM NGT` in blue (day/night at your home position), text rows 54..60, seconds bar on row 62.
- New web UI card "Home position" (`POST /api/home`, stored in NVS), default Frankfurt am Main. Used for the home marker and the DAY/NGT label. `HOME_LAT/HOME_LON` were removed from `BoardConfig.h`.
- ISS tracker: same layout (true-proportion map in the middle, day/night curve), coordinates compact on top (`35N 60W`), LIVE/EST/OLD below. No more stretching.

## 0.2.36-dev
- Dog with ball: new option "Time of day" (Day / Night, default Night). Night: starry sky with moon, silhouetted hills and trees, dark meadow, fireflies, moonlit dog.
- ISS tracker: new option "Map style" (default: Minimal coastlines, same look as the world map; "Filled" is the old look).

## 0.2.35-dev
- Campfire: flames start lower so there is no gap above the wood (log pile and no wood: 2 rows lower, two logs: 1 row lower).

## 0.2.34-dev
- ISS tracker: status label instead of "SIM": `LIVE` (green) for the first 12 h after setting the position, `EST` (yellow) up to 48 h, `OLD` (orange) afterwards.

## 0.2.33-dev
- ISS tracker is back as a fully offline simulation (`iss`): a circular orbit model (51.64 deg inclination, 92.7 min, Earth rotation and orbit-plane drift) is seeded once from a real position (latitude, longitude, heading north/south) entered in the new web UI card "ISS position" (`POST /api/iss`; stored in NVS together with the UTC time). No HTTP requests, no tasks, almost no RAM. Shows ground track (past dim, future bright), marker, coordinates, land/sea and the age of the seed. The error grows by a few degrees per day: set the position again now and then.

## 0.2.32-dev
- Default clock phase is now "Inverted": on this panel it fixes the picture sitting one column too far left (and the odd rightmost column). The automatic fallback to defaults therefore keeps a correct picture. "Picture shift" stays available for other panels.

## 0.2.31-dev
- New "Picture shift" option in the panel timing card (-3..+3 columns, wraps around, `xo` in `/api/display`). For panels that show the picture one column off: content starts one LED column too far left and the rightmost column shows wrapped/odd data. Needs a small patch in the vendored HUB75 library (`col_offset`, applied in `updateMatrixDMABuffer`).

## 0.2.30-dev
- Everything is English now: web UI, scene titles and option labels, code comments, tools and documentation. Stored settings are unaffected (options are stored by index).
- Housekeeping: `CHANGELOG.md` replaces the per-version update notes (old notes moved to `docs/history/`), obsolete migration/diagnostic scripts removed.

## 0.2.29-dev
- World map: new option "Style" (default: Minimal). Minimal draws only coastlines (green by day, blue by night, smooth twilight blend), an orange day/night line and a small sun mark. With the clock the map is stretched 1.5x and a single `HH:MM ZONE` line with a seconds bar sits underneath. "Filled" is the previous look.

## 0.2.28-dev
- Campfire: the area below the wood is cleared every frame (no leftovers of the previous scene).
- Panel timing protection: every change made in the web UI is a trial (`dsp.try`). If the board does not run stably for 30 s afterwards (crash, hang, power loss) the defaults (8 MHz, latch 12, ...) are restored on the next boot. No flash erase needed any more.
- Latch 0 together with 16/20 MHz is rejected by the API and corrected to the default when loaded.

## 0.2.21 - 0.2.27-dev - new scenes
- "Dog with ball" (`dog`): a small blond dog with pointy ears fetches a ball on a meadow, brings it back and the ball is thrown again (endless loop). Options: clouds, speed.
- "Night drive" (`drive`): a dark green saloon (no brand emblem) on a moving road with street lamps. Options: view (side / front), speed, street lamps. Side view: wheels spin in sync with the road, skyline and hedge scroll with parallax.

## 0.2.20-dev - scenes and cleanup
- Removed the ISS tracker and the ASCII art scene.
- World map: view "Map only (large)" (default), stretched to 52 rows, smooth terminator, sun and home marker.
- Campfire: flames start on top of the wood. New wood option "Log pile".
- New scenes "Autumn tree by the lake" (moods: sunset / morning / sunny day) and "Moon island".
- Both new scenes need almost no RAM (shared 5 KB scratch block / fully procedural).

## 0.2.18 - 0.2.19-dev - memory
- Root cause of an unreachable setup AP: the display driver left only ~6 KB of heap. WiFi/lwIP could not accept clients.
- Display init checks the remaining heap (>= 80 KB) and otherwise falls back: single buffer, then 5 and 4 bit.
- Big scene buffers (fire, plasma, starfield, Mandelbrot) share one 5 KB block.
- New option "min. refresh rate" (default 100 Hz): fewer DMA descriptors, less RAM.
- LittleFS is no longer mounted (the web UI is embedded).
- Defaults are the values that worked on the real panel: 8 MHz pixel clock, latch 12, 8 bit, double buffer.

## 0.2.10 - 0.2.17-dev - WiFi
- Several experiments with the setup AP; in the end `NetworkService` is the unmodified code of 0.2.3 (AP+STA mode) plus: placeholder SSID `your-ssid` is ignored, AP password printed in the log, and a "Forget WiFi & restart" button (`POST /api/wifi/forget`).
- New on-panel "System info" scene shown after every boot: version, reset reason, unstable boots, uptime, WiFi state, AP clients, free heap. Never part of the demo.

## 0.2.6 - 0.2.9-dev - flicker tuning
- Web UI card "Panel timing (flicker)": pixel clock (8/16/20 MHz), latch blanking, clock phase, colour depth, double buffer. Stored in NVS (`dsp.*`), applied at boot, the board restarts after saving (`POST /api/display`).
- Status and serial log show whether double buffering is really active and the refresh rate.
- Boot fallback chain: requested settings -> single buffer -> conservative defaults.

## 0.2.0 - 0.2.5-dev
- Generic scene options (persisted in NVS), text renderer with 10 fonts/umlauts/scroll directions, world clock, campfire, digital rain, starry sky, hyperspace, plasma, Mandelbrot, demo mode, WiFi setup with AP fallback, optional web password, boot-loop protection, double buffering.
- Web UI embedded in the firmware (gzip, `scripts/embed_ui.py`), LittleFS optional.
- Host tooling: simulator, include check, web UI contract test.
