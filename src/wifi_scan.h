#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <vector>

struct ScanResult {
  String ssid;
  int32_t rssi;
  uint8_t channel;
  wifi_auth_mode_t encType;
  uint8_t bssid[6];
};

// Non-blocking scan, used for both the "Scan Networks" flow and the
// network-detail screen's periodic RSSI refresh, so the UI (and its
// Cancel/Back buttons) stays responsive while a scan runs. Poll
// wifiScanStatus() each loop; once it's no longer WIFI_SCAN_RUNNING, call
// collectWifiScanResults() once to fetch and sort the results.
void startWifiScan();
int wifiScanStatus();
std::vector<ScanResult> collectWifiScanResults();

// Short label for an encryption mode, e.g. "WPA2", "OPEN".
const char* encTypeLabel(wifi_auth_mode_t type);

// "aa:bb:cc:dd:ee:ff"
String bssidToString(const uint8_t bssid[6]);

inline bool sameBssid(const uint8_t a[6], const uint8_t b[6]) {
  return memcmp(a, b, 6) == 0;
}
