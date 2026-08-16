#include "ui.h"
#include "pins.h"
#include "icon_zs6jgp.h"
#include "touch.h"

TFT_eSPI tft = TFT_eSPI();

#define CALLSIGN "ZS6JGP"

// --- Fixed layout ---
const Button BTN_BACK         = {8,   204, 68, 28, "Back"};
const Button BTN_SCAN_PREV    = {84,  204, 68, 28, "< Prev"};
const Button BTN_SCAN_NEXT    = {160, 204, 68, 28, "Next >"};
const Button BTN_SCAN_REFRESH = {236, 204, 76, 28, "Refresh"};
const Button BTN_RETEST       = {84,  204, 100, 28, "Retest"};

constexpr int HOME_BTN_H = 50;
constexpr int HOME_BTN_GAP = 12;
constexpr int HOME_BTN_Y0 = HEADER_H + 8;

Button homeButtonRect(int index) {
  String label = (index == 0) ? "Scan Networks" : String(WIFI_NETWORKS[index - 1].ssid);
  int y = HOME_BTN_Y0 + index * (HOME_BTN_H + HOME_BTN_GAP);
  return {20, y, 280, HOME_BTN_H, label};
}

static void initStatusLed() {
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_BLUE, OUTPUT);
  setStatusLed(false, false, false);
}

void setStatusLed(bool r, bool g, bool b) {
  // Mixed polarity on this board's RGB LED: Red is active-HIGH, Green and
  // Blue are active-LOW.
  digitalWrite(PIN_LED_RED, r ? HIGH : LOW);
  digitalWrite(PIN_LED_GREEN, g ? LOW : HIGH);
  digitalWrite(PIN_LED_BLUE, b ? LOW : HIGH);
}

static TouchCalibration gCal;

// Draws a crosshair target and waits for a tap on it, returning the raw
// (uncalibrated) ADC coordinates that were read.
static void captureCalPoint(int px, int py, int16_t& rx, int16_t& ry) {
  tft.drawLine(px - 10, py, px + 10, py, TFT_MAGENTA);
  tft.drawLine(px, py - 10, px, py + 10, TFT_MAGENTA);
  tft.drawCircle(px, py, 6, TFT_MAGENTA);
  waitForRawTap(rx, ry);
  tft.drawLine(px - 10, py, px + 10, py, TFT_BLACK);
  tft.drawLine(px, py - 10, px, py + 10, TFT_BLACK);
  tft.drawCircle(px, py, 6, TFT_BLACK);
}

// Two-point linear calibration: tap an inset target near the top-left and
// one near the bottom-right, then fit raw-ADC -> pixel scale/offset per
// axis. Self-corrects for this panel's raw range and for either axis
// being inverted; ts.setRotation() in touch.cpp handles axis swap.
static void runTouchCalibration() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(TC_DATUM);
  tft.drawString("Touch the crosshair targets", SCREEN_W / 2, 10, 2);
  tft.setTextDatum(TL_DATUM);

  const int inset = 30;
  const int p1x = inset, p1y = inset;
  const int p2x = SCREEN_W - inset, p2y = SCREEN_H - inset;

  int16_t r1x, r1y, r2x, r2y;
  captureCalPoint(p1x, p1y, r1x, r1y);
  captureCalPoint(p2x, p2y, r2x, r2y);

  gCal.xSlope = (float)(p2x - p1x) / (float)(r2x - r1x);
  gCal.xIntercept = p1x - gCal.xSlope * r1x;
  gCal.ySlope = (float)(p2y - p1y) / (float)(r2y - r1y);
  gCal.yIntercept = p1y - gCal.ySlope * r1y;

  saveTouchCalibration(gCal);
}

static void calibrateTouchIfNeeded() {
  if (!loadTouchCalibration(gCal)) {
    runTouchCalibration();
  }
}

void initDisplay() {
  initStatusLed();
  tft.init();
  tft.setRotation(1);  // 320x240 landscape
  tft.fillScreen(TFT_BLACK);
  tft.setSwapBytes(true);  // icon data was generated in host byte order
  initTouch();
  calibrateTouchIfNeeded();
}

void drawButton(const Button& b, uint16_t fillColor) {
  tft.fillRoundRect(b.x, b.y, b.w, b.h, 8, fillColor);
  tft.drawRoundRect(b.x, b.y, b.w, b.h, 8, TFT_WHITE);
  tft.setTextColor(TFT_WHITE, fillColor);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(b.label, b.x + b.w / 2, b.y + b.h / 2, 2);
  tft.setTextDatum(TL_DATUM);
}

bool buttonHit(const Button& b, int tx, int ty) {
  return tx >= b.x && tx <= b.x + b.w && ty >= b.y && ty <= b.y + b.h;
}

bool pollTouchTap(int& x, int& y) {
  static bool wasPressed = false;
  int16_t rx, ry;
  bool pressed = touchRawPressed(rx, ry);
  bool tapped = false;
  if (pressed && !wasPressed) {
    touchRawToScreen(gCal, rx, ry, x, y);
    x = constrain(x, 0, SCREEN_W - 1);
    y = constrain(y, 0, SCREEN_H - 1);
    tapped = true;
  }
  wasPressed = pressed;
  return tapped;
}

static void drawHeader(const char* title) {
  tft.fillRect(0, 0, SCREEN_W, HEADER_H, TFT_NAVY);

  tft.pushImage(3, 3, ICON_ZS6JGP_W, ICON_ZS6JGP_H, ICON_ZS6JGP);

  tft.setTextColor(TFT_WHITE, TFT_NAVY);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(title, SCREEN_W / 2, HEADER_H / 2, 4);

  tft.setTextColor(TFT_SILVER, TFT_NAVY);
  tft.setTextDatum(MR_DATUM);
  tft.drawString(CALLSIGN, SCREEN_W - 6, HEADER_H / 2, 2);

  tft.setTextDatum(TL_DATUM);
}

void drawHomeScreen() {
  tft.fillScreen(TFT_BLACK);
  drawHeader("WiFi Tester");
  for (int i = 0; i < HOME_BTN_COUNT; i++) {
    drawButton(homeButtonRect(i), i == 0 ? TFT_DARKGREEN : TFT_BLUE);
  }
}

void drawScanningScreen() {
  tft.fillScreen(TFT_BLACK);
  drawHeader("WiFi Tester");
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("Scanning...", SCREEN_W / 2, SCREEN_H / 2, 4);
  tft.setTextDatum(TL_DATUM);

  Button cancelBtn = BTN_BACK;
  cancelBtn.label = "Cancel";
  drawButton(cancelBtn, TFT_MAROON);
}

constexpr int SCAN_LIST_Y0 = HEADER_H + 6;
constexpr int SCAN_ROW_H = 21;

Button scanRowRect(int rowIndexOnPage) {
  int y = SCAN_LIST_Y0 + rowIndexOnPage * SCAN_ROW_H;
  return {0, y - 2, SCREEN_W, SCAN_ROW_H, ""};
}

void drawScanResults(const std::vector<ScanResult>& results, int page,
                      bool& hasPrev, bool& hasNext) {
  tft.fillScreen(TFT_BLACK);
  drawHeader("Networks");

  int total = results.size();
  int start = page * SCAN_PAGE_SIZE;
  int end = min(start + SCAN_PAGE_SIZE, total);
  hasPrev = page > 0;
  hasNext = end < total;

  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  if (total == 0) {
    tft.setTextDatum(MC_DATUM);
    tft.drawString("No networks found", SCREEN_W / 2, 100, 2);
    tft.setTextDatum(TL_DATUM);
  } else {
    int y = SCAN_LIST_Y0;
    for (int i = start; i < end; i++) {
      const ScanResult& r = results[i];

      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      String label = r.ssid.length() ? r.ssid : "(hidden)";
      if (label.length() > 22) label = label.substring(0, 21) + "~";
      tft.drawString(label, 6, y, 2);

      String info = String(r.rssi) + " dBm  ch" + String(r.channel) +
                    "  " + encTypeLabel(r.encType);
      tft.setTextColor(TFT_SILVER, TFT_BLACK);
      tft.drawRightString(info, SCREEN_W - 10, y, 2);
      y += SCAN_ROW_H;
    }
  }

  drawButton(BTN_BACK, TFT_MAROON);
  if (hasPrev) drawButton(BTN_SCAN_PREV, TFT_DARKGREY);
  if (hasNext) drawButton(BTN_SCAN_NEXT, TFT_DARKGREY);
  drawButton(BTN_SCAN_REFRESH, TFT_DARKGREEN);
}

void drawNetworkDetail(const ScanResult& r, bool found, bool refreshing) {
  tft.fillScreen(TFT_BLACK);
  drawHeader("Network Detail");

  int y = HEADER_H + 10;
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  String ssidLabel = r.ssid.length() ? r.ssid : "(hidden)";
  if (ssidLabel.length() > 26) ssidLabel = ssidLabel.substring(0, 25) + "~";
  tft.drawString(ssidLabel, 10, y, 4);
  y += 32;

  tft.setTextColor(TFT_SILVER, TFT_BLACK);
  tft.drawString("BSSID: " + bssidToString(r.bssid), 10, y, 2);
  y += 20;
  tft.drawString("Channel: " + String(r.channel) + "   Security: " +
                     String(encTypeLabel(r.encType)),
                 10, y, 2);
  y += 30;

  uint16_t rssiColor = TFT_RED;
  if (r.rssi >= -60) rssiColor = TFT_GREEN;
  else if (r.rssi >= -75) rssiColor = TFT_YELLOW;

  tft.setTextColor(found ? rssiColor : TFT_DARKGREY, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(found ? (String(r.rssi) + " dBm") : "out of range", SCREEN_W / 2,
                 y + 22, 4);
  tft.setTextDatum(TL_DATUM);
  y += 50;

  tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(refreshing ? "Refreshing..." : "Live signal, updates every 3s",
                 SCREEN_W / 2, y, 1);
  tft.setTextDatum(TL_DATUM);

  drawButton(BTN_BACK, TFT_MAROON);
}

void drawConnectingScreen(const char* ssid) {
  tft.fillScreen(TFT_BLACK);
  drawHeader("WiFi Tester");
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("Connecting to", SCREEN_W / 2, 90, 2);
  tft.drawString(ssid, SCREEN_W / 2, 120, 4);
  tft.setTextDatum(TL_DATUM);
}

void drawTestResultsScreen(const char* ssid, int32_t rssi,
                            const std::vector<TestResult>& tests) {
  tft.fillScreen(TFT_BLACK);
  drawHeader("Connected");

  int y = HEADER_H + 4;
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString("SSID: " + String(ssid), 6, y, 2);
  y += 18;
  tft.drawString("RSSI: " + String(rssi) + " dBm", 6, y, 2);
  y += 18;
  tft.drawString("IP: " + WiFi.localIP().toString() +
                     "  GW: " + WiFi.gatewayIP().toString(),
                 6, y, 2);
  y += 18;
  tft.drawString("DNS: " + WiFi.dnsIP().toString(), 6, y, 2);
  y += 22;

  for (const TestResult& t : tests) {
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    String line = t.name;
    if (line.length() > 30) line = line.substring(0, 29) + "~";
    tft.drawString(line, 6, y, 1);
    tft.setTextColor(t.ok ? TFT_GREEN : TFT_RED, TFT_BLACK);
    tft.drawString(t.ok ? "OK" : "FAIL", 220, y, 1);
    tft.setTextColor(TFT_SILVER, TFT_BLACK);
    tft.drawString(t.detail, 250, y, 1);
    y += 14;
  }

  drawButton(BTN_BACK, TFT_MAROON);
  drawButton(BTN_RETEST, TFT_BLUE);
}

void drawErrorScreen(const String& msg) {
  tft.fillScreen(TFT_BLACK);
  drawHeader("Error");
  tft.setTextColor(TFT_RED, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(msg, SCREEN_W / 2, 100, 2);
  tft.setTextDatum(TL_DATUM);
  drawButton(BTN_BACK, TFT_MAROON);
}
