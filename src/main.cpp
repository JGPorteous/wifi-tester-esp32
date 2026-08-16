// WiFi Tester for the E32R28T (ESP32 + 2.8" resistive touch TFT, aka
// ESP32-2432S028R / "Cheap Yellow Display").
//
// Home screen -> [Scan Networks] lists all visible SSIDs with signal
// strength, sorted strongest first, paged with touch buttons.
//           -> [Connect <SSID>] (one button per entry in WIFI_NETWORKS,
// include/config.h) joins that network, shows its signal strength, then
// runs a basic connectivity test suite (gateway ping, internet ping, DNS
// resolve, HTTP GET).

#include <Arduino.h>
#include <WiFi.h>

#include "config.h"
#include "ui.h"
#include "wifi_scan.h"
#include "net_actions.h"

enum class AppState {
  Home,
  Scanning,
  ScanResults,
  NetworkDetail,
  Connecting,
  Testing,
  TestResults,
  Error
};

static AppState state = AppState::Home;

static std::vector<ScanResult> scanResults;
static int scanPage = 0;
static bool scanHasPrev = false;
static bool scanHasNext = false;

static ScanResult selectedNetwork;
static bool selectedNetworkFound = true;
static bool detailScanInProgress = false;
static unsigned long lastDetailRefreshMs = 0;
constexpr unsigned long DETAIL_REFRESH_INTERVAL_MS = 3000;

static std::vector<TestResult> testResults;
static String connectedSsid;
static String errorMessage;

static void goHome() {
  state = AppState::Home;
  setStatusLed(false, false, false);
  drawHomeScreen();
}

static void enterScanning() {
  state = AppState::Scanning;
  setStatusLed(false, false, true);  // blue while scanning
  drawScanningScreen();
  startWifiScan();
}

// Called once a scan finishes on its own (not cancelled).
static void finishScan() {
  scanResults = collectWifiScanResults();
  scanPage = 0;
  state = AppState::ScanResults;
  setStatusLed(false, false, false);
  drawScanResults(scanResults, scanPage, scanHasPrev, scanHasNext);
}

// Called when the user taps Cancel mid-scan: abandon the in-flight scan
// and return to whatever network list was showing before (possibly empty,
// if this was the very first scan).
static void cancelScan() {
  WiFi.scanDelete();
  state = AppState::ScanResults;
  setStatusLed(false, false, false);
  drawScanResults(scanResults, scanPage, scanHasPrev, scanHasNext);
}

static void enterNetworkDetail(const ScanResult& r) {
  selectedNetwork = r;
  selectedNetworkFound = true;
  detailScanInProgress = false;
  state = AppState::NetworkDetail;
  lastDetailRefreshMs = millis();
  drawNetworkDetail(selectedNetwork, selectedNetworkFound, false);
}

// Kicks off a non-blocking rescan to refresh the detail screen's RSSI.
// Async (like the main scan flow) so Back stays responsive while it runs.
static void startDetailRefresh() {
  drawNetworkDetail(selectedNetwork, selectedNetworkFound, true);  // "Refreshing..."
  startWifiScan();
  detailScanInProgress = true;
}

static void finishDetailRefresh() {
  std::vector<ScanResult> results = collectWifiScanResults();

  selectedNetworkFound = false;
  for (const ScanResult& r : results) {
    if (sameBssid(r.bssid, selectedNetwork.bssid)) {
      selectedNetwork = r;
      selectedNetworkFound = true;
      break;
    }
  }
  detailScanInProgress = false;
  drawNetworkDetail(selectedNetwork, selectedNetworkFound, false);
}

static void enterConnecting(const WifiNetwork& net) {
  state = AppState::Connecting;
  setStatusLed(true, true, false);  // yellow while connecting
  drawConnectingScreen(net.ssid);
}

// Runs the test suite one test at a time against the already-connected
// network, redrawing after each so results appear live instead of all at
// once at the end. Used both right after connecting and by Retest.
static void runAllTests(const char* ssid) {
  state = AppState::Testing;
  testResults.clear();
  drawTestResultsScreen(ssid, WiFi.RSSI(), testResults);

  testResults.push_back(testGatewayPing());
  drawTestResultsScreen(ssid, WiFi.RSSI(), testResults);

  testResults.push_back(testInternetPing());
  drawTestResultsScreen(ssid, WiFi.RSSI(), testResults);

  testResults.push_back(testDnsResolve());
  drawTestResultsScreen(ssid, WiFi.RSSI(), testResults);

  testResults.push_back(testHttpGet());
  drawTestResultsScreen(ssid, WiFi.RSSI(), testResults);

  bool allOk = true;
  for (const TestResult& t : testResults) allOk &= t.ok;
  setStatusLed(!allOk, allOk, false);  // green if all tests passed, else red

  state = AppState::TestResults;
}

static void doConnectAndTest(const WifiNetwork& net) {
  String err;
  if (!connectToWifi(net.ssid, net.password, WIFI_CONNECT_TIMEOUT_MS, err)) {
    errorMessage = err;
    state = AppState::Error;
    setStatusLed(true, false, false);
    drawErrorScreen(errorMessage);
    return;
  }

  connectedSsid = net.ssid;
  runAllTests(net.ssid);
}

void setup() {
  Serial.begin(115200);
  initDisplay();
  goHome();
}

void loop() {
  int tx, ty;
  bool tapped = pollTouchTap(tx, ty);

  switch (state) {
    case AppState::Home:
      if (tapped) {
        for (int i = 0; i < HOME_BTN_COUNT; i++) {
          if (!buttonHit(homeButtonRect(i), tx, ty)) continue;
          if (i == 0) {
            enterScanning();
          } else {
            const WifiNetwork& net = WIFI_NETWORKS[i - 1];
            enterConnecting(net);
            doConnectAndTest(net);
          }
          break;
        }
      }
      break;

    case AppState::ScanResults:
      if (tapped) {
        if (buttonHit(BTN_BACK, tx, ty)) {
          goHome();
        } else if (scanHasPrev && buttonHit(BTN_SCAN_PREV, tx, ty)) {
          scanPage--;
          drawScanResults(scanResults, scanPage, scanHasPrev, scanHasNext);
        } else if (scanHasNext && buttonHit(BTN_SCAN_NEXT, tx, ty)) {
          scanPage++;
          drawScanResults(scanResults, scanPage, scanHasPrev, scanHasNext);
        } else if (buttonHit(BTN_SCAN_REFRESH, tx, ty)) {
          enterScanning();
        } else {
          int start = scanPage * SCAN_PAGE_SIZE;
          int end = min(start + SCAN_PAGE_SIZE, (int)scanResults.size());
          for (int i = start; i < end; i++) {
            if (buttonHit(scanRowRect(i - start), tx, ty)) {
              enterNetworkDetail(scanResults[i]);
              break;
            }
          }
        }
      }
      break;

    case AppState::NetworkDetail:
      if (tapped && buttonHit(BTN_BACK, tx, ty)) {
        if (detailScanInProgress) {
          WiFi.scanDelete();
          detailScanInProgress = false;
        }
        state = AppState::ScanResults;
        drawScanResults(scanResults, scanPage, scanHasPrev, scanHasNext);
      } else if (detailScanInProgress) {
        if (wifiScanStatus() != WIFI_SCAN_RUNNING) {
          finishDetailRefresh();
          lastDetailRefreshMs = millis();
        }
      } else if (millis() - lastDetailRefreshMs >= DETAIL_REFRESH_INTERVAL_MS) {
        startDetailRefresh();
      }
      break;

    case AppState::TestResults:
      if (tapped) {
        if (buttonHit(BTN_BACK, tx, ty)) {
          WiFi.disconnect(true);
          goHome();
        } else if (buttonHit(BTN_RETEST, tx, ty)) {
          runAllTests(connectedSsid.c_str());
        }
      }
      break;

    case AppState::Error:
      if (tapped && buttonHit(BTN_BACK, tx, ty)) {
        WiFi.disconnect(true);
        goHome();
      }
      break;

    case AppState::Scanning:
      if (tapped && buttonHit(BTN_BACK, tx, ty)) {
        cancelScan();
      } else if (wifiScanStatus() != WIFI_SCAN_RUNNING) {
        finishScan();
      }
      break;

    // Connecting/Testing are handled synchronously above (the calls block
    // until done), so the loop won't observe these states.
    case AppState::Connecting:
    case AppState::Testing:
      break;
  }

  delay(20);  // gentle touch-poll pace
}
