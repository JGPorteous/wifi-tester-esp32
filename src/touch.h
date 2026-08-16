#pragma once

#include <Arduino.h>

// Linear per-axis mapping from raw XPT2046 ADC readings to screen pixels,
// derived from a two-point calibration (see runTouchCalibration in ui.cpp).
struct TouchCalibration {
  float xSlope, xIntercept;
  float ySlope, yIntercept;
};

// Brings up the touch controller's dedicated SPI bus. Call once at startup.
void initTouch();

// Non-blocking raw read. Returns true while the panel is currently
// pressed, with raw ADC coordinates in (rx, ry).
bool touchRawPressed(int16_t& rx, int16_t& ry);

// Blocks until a press is detected, then waits for release before
// returning, so callers get one raw sample per physical tap. Used only
// during calibration.
void waitForRawTap(int16_t& rx, int16_t& ry);

bool loadTouchCalibration(TouchCalibration& cal);
void saveTouchCalibration(const TouchCalibration& cal);

inline void touchRawToScreen(const TouchCalibration& cal, int16_t rx, int16_t ry,
                              int& px, int& py) {
  px = (int)(cal.xSlope * rx + cal.xIntercept);
  py = (int)(cal.ySlope * ry + cal.yIntercept);
}
