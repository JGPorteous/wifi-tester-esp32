#pragma once

#include <Arduino.h>

// Connects STA mode to the given network, blocking until connected or
// until timeoutMs elapses. On failure, errorOut is filled with a reason.
bool connectToWifi(const char* ssid, const char* password, uint32_t timeoutMs, String& errorOut);

struct TestResult {
  String name;
  bool ok;
  String detail;
};

// Individual tests in the "basic network tests" suite. Each blocks for the
// duration of that one test (roughly a second or two) and must be called
// after connectToWifi() succeeds. Exposed separately (rather than as one
// combined call) so the UI can render each result as soon as it's ready
// instead of waiting for the whole suite to finish.
TestResult testGatewayPing();
TestResult testInternetPing();
TestResult testDnsResolve();
TestResult testHttpGet();
