#pragma once

// On-board RGB status LED on the ESP32-2432S028R ("E32R28T") board,
// mounted on the back of the PCB. Mixed polarity: Red is active-HIGH,
// Green/Blue are active-LOW (see setStatusLed() in src/ui.cpp).
#define PIN_LED_RED   4
#define PIN_LED_GREEN 16
#define PIN_LED_BLUE  17

// Touch controller (XPT2046). On this board it is NOT on the same SPI bus
// as the display -- it has its own dedicated pins, driven as a second SPI
// bus (see src/touch.cpp).
#define TOUCH_CLK  25
#define TOUCH_MISO 39
#define TOUCH_MOSI 32
#define TOUCH_CS   33
#define TOUCH_IRQ  36

// Note: TFT pins are supplied to TFT_eSPI via build_flags in
// platformio.ini, not here, since the library reads them at compile time.
