# WF1 LED Matrix Firmware

Custom firmware for the **Huidu HD-WF1 (ESP32-S2)** driving a **64×64 HUB75 LED panel**. It is developed locally with PlatformIO. Exactly one scene runs at a time; the selection and all settings are stored in NVS and survive reboots. Everything is controlled from a small web UI.

> Status `0.2.x-dev`: runs on real hardware (WF1 + 64×64 panel). Not every change is verified with a real PlatformIO build before delivery; the host tools in `tools/` catch most mistakes (see "Checks without hardware").

## Features

**Scenes** (one active at a time):

| ID | Scene | Options |
|---|---|---|
| `text` | Text | 10 fonts (incl. umlauts), size, direction (left/right/up/down/static/bounce), speed, effect (blink, pulse, rainbow, gradient), colour, background, multi-line |
| `clock` | Clock | digital or analog, 12/24 h, seconds, colour |
| `world` | World map | day/night terminator, sun position, home marker; minimal coastline style or filled map; optional clock line (local time / UTC) |
| `fire` | Campfire | palette, flame height, wood (none / two logs / log pile), sparks |
| `autumn` | Autumn tree by the lake | mood (sunset / morning / sunny), falling leaves, ripples |
| `island` | Moon island | waves, stars, clouds |
| `dog` | Dog with ball | a dog fetches a ball on a meadow (loop); clouds, speed, day or night |
| `glow` | Glowing forest | mossy night forest with fireflies, drifting wisps and swaying ferns; wind, fireflies, wisps |
| `hills` | Starry hills | twinkling and shooting stars, slow clouds, wind-swayed hills, cottage; wind, clouds, stars, shooting stars |
| `stop` | Rainy bus stop | blond dog waiting in a bus shelter, street lamp with a cone of light, pine forest and clouds, puddles; rain amount, rain style (slow drops / comic hanging rain), lamp flicker, lightning |
| `tree` | Camphor tree | the dog sits on top of the round crown of a giant camphor tree at night; mode stargazing or playing a flute with floating notes; clouds, wind, fireflies |
| `drive` | Night drive | dark green saloon on a moving road with street lamps; side or front view, speed, lamps |
| `iss` | ISS tracker | offline orbit model seeded once from a real position in the web UI; ground track, coordinates, minimal or filled map |
| `rain` | Digital rain | colour, speed, density |
| `stars` | Starry sky | twinkling stars, Milky Way, shooting stars |
| `warp` | Hyperspace | speed, trail, colour |
| `plasma` | Plasma | palette, speed, pattern size |
| `mandel` | Mandelbrot | zoom flight to 4 targets, palette |
| `sysinfo` | System info | on-panel diagnostics (version, reset reason, WiFi state, free heap); shown after boot, never part of the demo |

**Demo mode:** cycles through freely selectable scenes (adjustable interval). Scenes without data (clock / world map without time) are skipped. Picking a scene manually ends the demo.

**Also:**
- Web UI embedded in the firmware (gzip, no filesystem upload needed)
- WiFi setup through the web UI, with the fallback access point `LED-Matrix-Setup` and a "Forget WiFi & restart" button
- Optional password for the web UI/API (HTTP Basic, user `admin`)
- Panel timing card in the UI (pixel clock, latch blanking, clock phase, colour depth, refresh rate, double buffer). A change is a *trial*: if the board does not run stably for 30 s afterwards, the defaults are restored automatically
- Boot-loop protection: after 3 unstable boots in a row a safe scene is started
- BM8563 RTC + NTP time

## Requirements

- VS Code with the PlatformIO extension (or the PlatformIO CLI)
- Huidu HD-WF1 (ESP32-S2)
- 64×64 HUB75 panel with a separate 5 V supply sized for the panel

## Quick start

1. Copy `src/secrets.h.example` to `src/secrets.h` and adjust it (all values are optional):

   ```cpp
   #define WIFI_SSID "your-wifi"       // can also be entered in the web UI
   #define WIFI_PASS "your-password"
   // #define AP_PASS  "ledmatrix"     // password of the setup access point (min. 8 characters)
   // #define WEB_PASS "change-me"     // protects the web UI/API (user "admin")
   ```

   `src/secrets.h` is git-ignored and never committed. Without credentials the board opens the setup access point `LED-Matrix-Setup` (192.168.4.1).
2. Build and flash: `pio run -e huidu_hd_wf1 -t upload`
3. Open `http://ledmatrix.local/` (mDNS, depends on your OS/network) or `http://<ip-of-the-board>/`.

The web UI is compiled into the firmware (`scripts/embed_ui.py` runs on every build), so `uploadfs` is not needed. To serve the UI from LittleFS while developing it, add `-DWEB_UI_FROM_FS` to `build_flags` and run `pio run -t uploadfs`.

**First flash:** this overwrites the original Huidu firmware. Make a backup first (adjust the port):

```bash
esptool.py --chip esp32s2 --port COMx flash_id
esptool.py --chip esp32s2 --port COMx read_flash 0 0x400000 wf1-backup.bin
```

Home location (marker and DAY/NGT label on the world map): set it in the web UI card "Home position" (default: Frankfurt am Main).

**Troubleshooting**
- Old WiFi settings survive flashing (they live in NVS). For a completely clean state run `pio run -t erase` before uploading.
- Panel timing: defaults are 8 MHz, latch 12, inverted clock phase, 8 bit, double buffer, min. 100 Hz. If the picture sits one column off or the rightmost column looks odd, check "Clock phase" first, then "Picture shift". Free heap is shown in the UI and on the System info scene; WiFi needs a healthy amount of free RAM.

## HTTP API

Form data (`application/x-www-form-urlencoded`):

| Endpoint | Purpose |
|---|---|
| `GET /api/status` | everything: `scene`, `brightness`, `text`, `demo{on,sec,ids}`, `sys{ip,heap,rssi,up,...}`, `disp{...}`, `scenes[]` with `opts[]` |
| `GET /api/state` | lightweight polling: `scene`, `demo`, `note`, `heap`, `rssi`, `up` |
| `POST /api/scene` | `id=<scene>` |
| `POST /api/option` | `scene`, `key`, `value` |
| `POST /api/text` | `text` (max. 240 bytes, UTF-8) |
| `POST /api/brightness` | `value` 1–180 |
| `POST /api/demo` | `on`, `sec`, `ids` (comma separated, empty = all) |
| `GET/POST /api/wifi`, `POST /api/wifi/scan`, `POST /api/wifi/forget` | WiFi setup |
| `POST /api/home` | home position: `lat`, `lon` |
| `POST /api/iss` | seed the ISS model: `lat`, `lon`, `dir=n|s` (heading); uses the current UTC time as seed time |
| `POST /api/display` | panel timing: `spd`, `lat`, `clk`, `bits`, `hz`, `db`, `reset=1`; restarts the board |

## Project layout

```text
src/
├── main.cpp          # wiring and start-up
├── app/              # SceneManager
├── board/            # WF1 pins and display parameters
├── display/          # HUB75 DMA driver wrapper, text renderer, fast math
├── network/          # WiFi (NetworkService) and HTTP server (WebController)
├── scenes/           # all scenes (IScene / BaseScene, shared scratch buffer, helpers)
├── services/         # time, sun position
├── storage/          # persistent settings (NVS)
└── data/             # world map bitmap, generated embedded web UI
data/                 # web UI sources (index.html, style.css, app.js)
scripts/              # PlatformIO pre-script that embeds the UI
tools/                # optional host tooling (see below)
lib/                  # vendored third-party libraries
docs/history/         # old patch notes
```

A scene implements `begin()`, `render(now)` and `present()` (via `BaseScene`) and declares its options with `addSelect` / `addRange` / `addToggle`. The web UI and the persistence pick the options up automatically. Register a new scene in `src/main.cpp` (and in `tools/sim/sim_main.cpp` / `tools/sim/webtest/web_contract.cpp` if you want it covered by the host checks).

## Checks without hardware (optional)

`tools/` is **not needed to build or flash** the firmware. It lets you test scenes and the web UI on a PC without a board. Needs `g++`, Python 3 with Pillow (`pip install pillow`) and Node.js.

```bash
bash tools/sim/build.sh && ./build/sim selftest                  # compile real scenes on the host and run them
python3 tools/sim/render_sheet.py out.png work "Fire|fire|6000|3000"   # render a contact sheet: label|scene|durationMs|everyMs|key=value ...
bash tools/fwcheck.sh                                            # type-check WiFi/web/task code against stubs
bash tools/sim/webtest/build.sh && node tools/sim/webtest/ui_test.js    # web UI (app.js) against the real WebController
python3 tools/gen_worldmap.py ne_110m_land.geojson src/data/WorldMap.h   # regenerate the map bitmap
```

The simulator compiles the real scene sources, but it does not replace a PlatformIO build: flash size, RAM use and timing on the ESP32-S2 are only verified on the device. After editing files in `data/`, run `python3 scripts/embed_ui.py` (or just build) to refresh `src/data/WebUiData.h`.

## Vendored libraries

The Arduino libraries live in `lib/` (HUB75 DMA, BM8563 RTC, Adafruit GFX, Adafruit BusIO) and are not downloaded on every build. `scripts/vendor-dependencies.sh` re-copies them from the PlatformIO cache after a build with temporary `lib_deps`; it is only needed when you want to update a library. The ESP32 platform commit is pinned in `platformio.ini`.

## Notes

- The project explicitly targets the WF1. The WF2 pin file stays as a reference only.
- Brightness is capped at 180/255. Raise it only after validating the real power supply.
- Scenes must be time driven and must not block with `delay()` loops.
- Time is kept as UTC internally; CET/CEST is applied for display only.
- The web UI has no login unless `WEB_PASS` is set. Use it only in a trusted local network and never expose it to the internet.
- OTA updates are not enabled.

## Credits

The WF1 pin mapping, the original HUB75 DMA integration and parts of the device integration were inspired by [HD-WF1-WF2-LED-MatrixPanel-DMA](https://github.com/mrcodetastic/HD-WF1-WF2-LED-MatrixPanel-DMA). Thanks to MrCodetastic and the maintainers of the open-source libraries used. Full third-party notices, versions and licenses: `third_party/THIRD_PARTY_NOTICES.md`.
