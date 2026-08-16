#pragma once

// ---- Networks available from the "Connect" buttons ----
struct WifiNetwork {
  const char* ssid;
  const char* password;
};

// Actual SSIDs/passwords live in secrets.h, which is gitignored so they
// never get committed. Copy include/secrets.h.example to include/secrets.h
// and fill in real credentials -- see README.md.
#include "secrets.h"

constexpr int WIFI_NETWORK_COUNT = sizeof(WIFI_NETWORKS) / sizeof(WIFI_NETWORKS[0]);

// How long to wait for a connection before giving up.
#define WIFI_CONNECT_TIMEOUT_MS 15000

// Hosts used by the network test suite.
#define PING_TARGET_IP      IPAddress(8, 8, 8, 8)
#define DNS_TEST_HOSTNAME   "google.com"
#define HTTP_TEST_URL       "http://example.com/"
#define PING_COUNT          3
