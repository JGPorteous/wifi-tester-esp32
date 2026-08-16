#include "touch.h"
#include "pins.h"

#include <SPI.h>
#include <XPT2046_Touchscreen.h>
#include <Preferences.h>

// The touch controller lives on its own SPI bus, separate from the TFT.
// This library version drives the global `SPI` object directly (no custom
// SPIClass support), so the TFT is moved to HSPI via USE_HSPI_PORT in
// platformio.ini, leaving the default `SPI` (VSPI) free to be reassigned
// to the touch controller's pins here.
static XPT2046_Touchscreen ts(TOUCH_CS, TOUCH_IRQ);

void initTouch() {
  SPI.begin(TOUCH_CLK, TOUCH_MISO, TOUCH_MOSI, TOUCH_CS);
  ts.begin();
  ts.setRotation(1);  // match tft.setRotation(1) in ui.cpp
}

bool touchRawPressed(int16_t& rx, int16_t& ry) {
  if (!ts.tirqTouched() || !ts.touched()) return false;
  TS_Point p = ts.getPoint();
  rx = p.x;
  ry = p.y;
  return true;
}

void waitForRawTap(int16_t& rx, int16_t& ry) {
  while (!touchRawPressed(rx, ry)) delay(10);
  delay(30);  // debounce settle
  while (ts.touched()) delay(10);  // wait for release
}

bool loadTouchCalibration(TouchCalibration& cal) {
  Preferences prefs;
  prefs.begin("touchcal", true);
  size_t len = prefs.getBytesLength("cal");
  bool ok = false;
  if (len == sizeof(cal)) {
    prefs.getBytes("cal", &cal, sizeof(cal));
    ok = true;
  }
  prefs.end();
  return ok;
}

void saveTouchCalibration(const TouchCalibration& cal) {
  Preferences prefs;
  prefs.begin("touchcal", false);
  prefs.putBytes("cal", &cal, sizeof(cal));
  prefs.end();
}
