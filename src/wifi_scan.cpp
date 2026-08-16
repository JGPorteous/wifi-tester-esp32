#include "wifi_scan.h"
#include <algorithm>

// Reads whatever scan results are currently sitting in the WiFi driver
// (n < 0 -> none/failed), sorts them, and frees the driver's buffer.
static std::vector<ScanResult> collectAndSort(int n) {
  std::vector<ScanResult> results;
  results.reserve(n > 0 ? n : 0);

  for (int i = 0; i < n; i++) {
    ScanResult r;
    r.ssid = WiFi.SSID(i);
    r.rssi = WiFi.RSSI(i);
    r.channel = WiFi.channel(i);
    r.encType = WiFi.encryptionType(i);
    memcpy(r.bssid, WiFi.BSSID(i), 6);
    results.push_back(r);
  }
  WiFi.scanDelete();

  std::sort(results.begin(), results.end(),
            [](const ScanResult& a, const ScanResult& b) { return a.rssi > b.rssi; });

  return results;
}

void startWifiScan() {
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  WiFi.scanNetworks(true /* async */);
}

int wifiScanStatus() {
  return WiFi.scanComplete();
}

std::vector<ScanResult> collectWifiScanResults() {
  return collectAndSort(WiFi.scanComplete());
}

const char* encTypeLabel(wifi_auth_mode_t type) {
  switch (type) {
    case WIFI_AUTH_OPEN:            return "OPEN";
    case WIFI_AUTH_WEP:             return "WEP";
    case WIFI_AUTH_WPA_PSK:         return "WPA";
    case WIFI_AUTH_WPA2_PSK:        return "WPA2";
    case WIFI_AUTH_WPA_WPA2_PSK:    return "WPA/WPA2";
    case WIFI_AUTH_WPA2_ENTERPRISE: return "WPA2-ENT";
    case WIFI_AUTH_WPA3_PSK:        return "WPA3";
    case WIFI_AUTH_WPA2_WPA3_PSK:   return "WPA2/WPA3";
    default:                        return "?";
  }
}

String bssidToString(const uint8_t bssid[6]) {
  char buf[18];
  snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X", bssid[0], bssid[1],
           bssid[2], bssid[3], bssid[4], bssid[5]);
  return String(buf);
}
