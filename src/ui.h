#pragma once

#include <Arduino.h>
#include <TFT_eSPI.h>
#include <vector>

#include "wifi_scan.h"
#include "net_actions.h"
#include "config.h"

extern TFT_eSPI tft;

// Screen is used in landscape (320x240) after setRotation(1).
constexpr int SCREEN_W = 320;
constexpr int SCREEN_H = 240;
constexpr int SCAN_PAGE_SIZE = 8;
constexpr int HEADER_H = 36;

struct Button {
  int x, y, w, h;
  String label;
};

// Fixed layout buttons, shared between the code that draws them and the
// code that hit-tests taps against them.
extern const Button BTN_BACK;
extern const Button BTN_SCAN_PREV;
extern const Button BTN_SCAN_NEXT;
extern const Button BTN_SCAN_REFRESH;
extern const Button BTN_RETEST;

// Home screen has one "Scan Networks" button (index 0) followed by one
// "Connect" button per entry in WIFI_NETWORKS (index i -> WIFI_NETWORKS[i-1]).
constexpr int HOME_BTN_COUNT = 1 + WIFI_NETWORK_COUNT;
Button homeButtonRect(int index);

// One-time setup: init TFT, run/restore touch calibration, init status LED.
void initDisplay();

// Status LED (active-low RGB). Pass true for the channels to light.
void setStatusLed(bool r, bool g, bool b);

// Draws a button and returns nothing; hit-testing is done separately with
// buttonHit() so the same rect can be reused across frames.
void drawButton(const Button& b, uint16_t fillColor);
bool buttonHit(const Button& b, int tx, int ty);

// Edge-triggered touch poll: returns true once per new press, with the
// press coordinates in (x, y). Returns false while idle or held down.
bool pollTouchTap(int& x, int& y);

// --- Screens ---
void drawHomeScreen();
void drawScanningScreen();

// hasPrev/hasNext are set by this function based on the page requested.
void drawScanResults(const std::vector<ScanResult>& results, int page,
                      bool& hasPrev, bool& hasNext);

// Hit-test rect for a scan result row, indexed within the current page
// (0 = first row shown). Used to detect taps that open the detail screen.
Button scanRowRect(int rowIndexOnPage);

// found=false when the network wasn't seen in the most recent rescan
// (e.g. it dropped out of range). refreshing=true briefly while a new
// scan is in flight.
void drawNetworkDetail(const ScanResult& r, bool found, bool refreshing);

void drawConnectingScreen(const char* ssid);
void drawTestResultsScreen(const char* ssid, int32_t rssi,
                            const std::vector<TestResult>& tests);
void drawErrorScreen(const String& msg);
