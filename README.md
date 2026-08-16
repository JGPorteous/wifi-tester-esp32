# WiFi Tester (E32R28T)

Touchscreen WiFi tester for the **E32R28T** board — an ESP32-WROOM-32 with a
2.8" ILI9341 TFT and resistive touch (XPT2046-compatible), commonly sold as
**ESP32-2432S028R** / "Cheap Yellow Display" (CYD).

<p align="center">
  <img src="docs/Picture.png" alt="WiFi Tester running on the device" width="480">
</p>

## Features

- **Home screen** with a touch button per mode:
  - **Scan Networks** — lists all visible SSIDs sorted by signal strength
    (RSSI, channel, encryption type), paged 8 at a time with Prev/Next, plus
    a Refresh button to rescan. Scanning is async and cancellable — tap
    Cancel mid-scan to return to the list immediately.
    - Tap any network row to open its **detail view**: SSID, BSSID,
      channel, security, and a big color-coded RSSI readout that
      auto-refreshes every 3 seconds (matched by BSSID, so it tracks the
      right AP even if the SSID isn't unique). Shows "out of range" if the
      AP drops off air between refreshes.
  - **Connect `<SSID>`** — one button per network defined in
    `include/secrets.h`. Joins that network, immediately shows its
    RSSI/IP/gateway/DNS, then runs a network test suite one test at a time
    (each result appears on screen as soon as it completes, rather than all
    at once at the end):
    - Ping the gateway
    - Ping `8.8.8.8`
    - Resolve `google.com` via DNS
    - HTTP GET `http://example.com/`
    - **Retest** button reruns the whole suite against the still-connected
      network without reconnecting.
- Onboard RGB status LED: blue while scanning, yellow while connecting,
  green when all tests pass, red on failure/error.
- Header on every screen shows a small logo (`images/zs6jgp.jpeg`) and
  callsign `ZS6JGP`.

## Screen mockups

The photo above is the real device; these are rendered illustrations of
each screen, built from the exact coordinates/colors used in `src/ui.cpp`
(see `tools/gen_mockups.py`) rather than camera captures.

| Home | Scan Results |
|:---:|:---:|
| ![Home screen](docs/screenshots/home.png) | ![Scan results](docs/screenshots/scan_results.png) |

| Network Detail | Test Results |
|:---:|:---:|
| ![Network detail](docs/screenshots/network_detail.png) | ![Test results](docs/screenshots/test_results.png) |

## Build & flash

Requires [PlatformIO](https://platformio.org/) (CLI or VS Code extension).

```bash
cp include/secrets.h.example include/secrets.h   # then edit with real Wi-Fi credentials
pio run                 # build
pio run -t upload       # flash over USB
pio device monitor      # serial log at 115200 baud
```

Or in one go: `pio run -t upload -t monitor`.

If the board isn't auto-detected, check `pio device list` and add
`upload_port = /dev/ttyUSB0` (or similar) to `platformio.ini`.

## Touch calibration

On first boot (and any time the stored calibration is missing), the screen
will prompt you to tap two crosshair targets (top-left, then bottom-right).
This is a one-time step — the result is saved to NVS (`Preferences`) and
reused on every subsequent boot. To force recalibration, erase flash:
`pio run -t erase`.

## Credentials (secrets.h)

Wi-Fi credentials live in `include/secrets.h`, which is **gitignored** and
never committed — only the template `include/secrets.h.example` is tracked.
On a fresh checkout:

```bash
cp include/secrets.h.example include/secrets.h
```

then edit `include/secrets.h`:

```c
constexpr WifiNetwork WIFI_NETWORKS[] = {
    {"YourSSID", "YourPassword"},
    {"AnotherSSID", "AnotherPassword"},
};
```

Add or remove entries to change which "Connect" buttons appear on the Home
screen — one button is generated per entry. Since the password ends up
embedded in the compiled `.bin`, don't share the firmware binary either if
that matters to you.

The ping targets, DNS test hostname, and HTTP test URL used by the test
suite are non-secret and stay in `include/config.h`.

## Board pinout used

Configured via `build_flags` in `platformio.ini` (no library source edits
needed):

| Signal      | GPIO |
|-------------|------|
| TFT MISO    | 12   |
| TFT MOSI    | 13   |
| TFT SCLK    | 14   |
| TFT CS      | 15   |
| TFT DC      | 2    |
| TFT BL      | 21   |
| Touch CLK   | 25   |
| Touch MISO  | 39   |
| Touch MOSI  | 32   |
| Touch CS    | 33   |
| Touch IRQ   | 36   |
| LED Red     | 4    |
| LED Green   | 16   |
| LED Blue    | 17   |

The touch controller (XPT2046) is on its **own** SPI bus, separate from the
TFT — the TFT runs on HSPI (`USE_HSPI_PORT`) and touch uses the default
VSPI bus via the `XPT2046_Touchscreen` library (`src/touch.cpp`).

## Project layout

```
include/config.h          Non-secret test targets/timeouts
include/secrets.h          Wi-Fi credentials (gitignored, not committed)
include/secrets.h.example Template for secrets.h
include/pins.h             Display/touch/LED pin definitions
src/main.cpp               App state machine
src/ui.h / ui.cpp           Display init, screen drawing, button layout
src/touch.h / touch.cpp     Touch controller driver + calibration
src/wifi_scan.h/.cpp        Async network scanning
src/net_actions.h/.cpp      Connect + individual network tests
src/icon_zs6jgp.h           Auto-generated header logo (RGB565 raw array)
images/zs6jgp.jpeg          Source image for the header logo
tools/gen_icon.py           Regenerates icon_zs6jgp.h from images/zs6jgp.jpeg
tools/gen_mockups.py        Regenerates docs/screenshots/*.png
docs/screenshots/           README screenshot images
```

## Changing the logo/callsign

1. Replace `images/zs6jgp.jpeg` with a new (ideally square) image.
2. Regenerate the embedded icon: `python3 tools/gen_icon.py` (needs Pillow:
   `pip install pillow`).
3. Update `CALLSIGN` in `src/ui.cpp`.
4. Rebuild/reflash.
