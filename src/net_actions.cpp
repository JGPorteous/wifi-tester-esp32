#include "net_actions.h"
#include "config.h"

#include <WiFi.h>
#include <HTTPClient.h>
#include <ESP32Ping.h>

bool connectToWifi(const char* ssid, const char* password, uint32_t timeoutMs, String& errorOut) {
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true);
  delay(100);
  WiFi.begin(ssid, password);

  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - start > timeoutMs) {
      errorOut = "Timed out connecting to \"" + String(ssid) + "\"";
      WiFi.disconnect(true);
      return false;
    }
    delay(200);
  }
  return true;
}

TestResult testGatewayPing() {
  IPAddress gw = WiFi.gatewayIP();
  TestResult r;
  r.name = "Ping gateway (" + gw.toString() + ")";
  r.ok = Ping.ping(gw, PING_COUNT);
  r.detail = r.ok ? (String(Ping.averageTime()) + " ms avg") : "no reply";
  return r;
}

TestResult testInternetPing() {
  IPAddress target = PING_TARGET_IP;
  TestResult r;
  r.name = "Ping " + target.toString();
  r.ok = Ping.ping(target, PING_COUNT);
  r.detail = r.ok ? (String(Ping.averageTime()) + " ms avg") : "no reply";
  return r;
}

TestResult testDnsResolve() {
  IPAddress resolved;
  uint32_t t0 = millis();
  bool ok = WiFi.hostByName(DNS_TEST_HOSTNAME, resolved);
  uint32_t elapsed = millis() - t0;

  TestResult r;
  r.name = "DNS resolve " DNS_TEST_HOSTNAME;
  r.ok = ok;
  r.detail = ok ? (resolved.toString() + " (" + String(elapsed) + " ms)") : "failed";
  return r;
}

TestResult testHttpGet() {
  HTTPClient http;
  uint32_t t0 = millis();
  http.begin(HTTP_TEST_URL);
  int code = http.GET();
  uint32_t elapsed = millis() - t0;
  http.end();

  TestResult r;
  r.name = "HTTP GET " HTTP_TEST_URL;
  r.ok = (code > 0 && code < 400);
  r.detail = (code > 0 ? ("HTTP " + String(code)) : ("error " + String(code))) +
             " (" + String(elapsed) + " ms)";
  return r;
}
