// DeskMonitor configuration: pins, display, location, timing.
// Things marked CHECK need confirming on the real hardware (see README, "First boot").
#pragma once

// ---------------------------------------------------------------------------
// Display module (2.4" 240x320 SPI TFT with EC11 encoder)
// ---------------------------------------------------------------------------

// CHECK: the driver chip is unknown. Pick one. If the screen stays white or
// shows noise with ST7789, try ILI9341.
#define TFT_DRIVER_ST7789 1
#define TFT_DRIVER_ILI9341 2
#define TFT_DRIVER TFT_DRIVER_ST7789

// CHECK: flip these if colors look wrong (red/blue swapped => RGB_ORDER,
// black shows white => INVERT). ST7789 panels usually need INVERT true.
#define TFT_INVERT true
#define TFT_RGB_ORDER_BGR false

// CHECK: 0..3. 1 or 3 is landscape; pick whichever puts the knob where you want it.
#define TFT_ROTATION 1

// SPI write clock. 40 MHz is safe with short wires; try 80 MHz later for smoother animation.
#define TFT_SPI_HZ 40000000

#define PIN_TFT_SCLK 12
#define PIN_TFT_MOSI 11
#define PIN_TFT_CS 10
#define PIN_TFT_DC 9
#define PIN_TFT_RST 8
#define PIN_TFT_BLK 7

// ---------------------------------------------------------------------------
// Controls
// ---------------------------------------------------------------------------
#define PIN_ENC_A 4
#define PIN_ENC_B 5
#define PIN_ENC_PUSH 6
#define PIN_K0 15
#define PIN_BLACKOUT 16   // optional normally-open switch to ground

// Optional Sensirion SHT40 I2C breakout (3.3V, address 0x44).
#define ENABLE_ROOM_SENSOR 1
#define PIN_ROOM_SDA 17
#define PIN_ROOM_SCL 18

// CHECK: quadrature transitions per detent. EC11 knobs are usually 4; some are 2.
#define ENCODER_STEPS_PER_DETENT 4
// CHECK: set to 1 if turning right moves the wrong way.
#define ENCODER_REVERSE 0

#define BUTTON_DEBOUNCE_MS 25
#define K0_HOLD_MS 800

// ---------------------------------------------------------------------------
// Behaviour
// ---------------------------------------------------------------------------
#define IDLE_HOME_MS (60UL * 1000)     // return to Today
#define IDLE_DIM_MS (5UL * 60 * 1000)  // dim the backlight
#define BACKLIGHT_FULL 255
#define BACKLIGHT_DIM 25
#define BACKLIGHT_ACTIVE_LOW 0  // set only if a LOW on BLK turns the light on
#define KEEP_DRIVE_IDLE 1       // leave Drive in view when selected, still dim after 5 min
#define REMEMBER_DARK 1         // stay dark after a dock power cycle
#define USB_CONTROLS 1          // serial input over the same USB cable; never prints

#define TRANSITION_MS 250
#define TRANSITION_FAST_MS 140  // when the knob is still turning

// Minutes to get ready and drive before a shift. "Free time" on Today stops here.
#define PREP_MINUTES 30

// Colour of the Suburban on the Drive widget, as a PICO-8 palette index
// (0 black, 1 navy, 2 plum, 3 green, 4 brown, 5 dark grey, 6 light grey, 7 white,
//  8 red, 9 orange, 10 yellow, 11 lime, 12 blue, 13 lavender, 14 pink, 15 peach).
#define SUBURBAN_COLOR 6

// Classes (Calc 2, English). Before this date Today shows a countdown, then "Week N".
#define CLASSES_START_Y 2027
#define CLASSES_START_M 1
#define CLASSES_START_D 19
#define CLASSES_WEEKS 16

// ---------------------------------------------------------------------------
// Time and network
// ---------------------------------------------------------------------------
#define TZ_POSIX "MST7"  // Arizona: no daylight saving
#define NTP_SERVER_1 "pool.ntp.org"
#define NTP_SERVER_2 "time.nist.gov"

#define FETCH_INTERVAL_MS (15UL * 60 * 1000)
#define FETCH_RETRY_MS (60UL * 1000)
#define HOSTNAME "deskmonitor"

// ---------------------------------------------------------------------------
// Printer (cat-printer family "X6"). Off until it's been tested on hardware.
// ---------------------------------------------------------------------------
#define ENABLE_PRINTER 0
#define PRINTER_NAME "X6"
#define PRINTER_ENERGY 12000  // CHECK: tune for sticker paper
#define PRINTER_SPEED_IMAGE 0x30
#define PRINTER_SPEED_FEED 0x19

#if __has_include("bench_private.h")
#include "bench_private.h"
#define PHONE_DISPLAY 1
#else
#define PHONE_DISPLAY 0
#endif
