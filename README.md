# DeskMonitor

A desk gadget on an ESP32-S3 with a 2.4" color screen and a knob. Turning the knob scrolls between watch-style widgets: Today, Week, Weather, Drive and Print. It also prints the week's work shifts as "day strips" on a Bluetooth sticker printer, sized for the paper planner.

## Interactive edition · December 22

[Open the private simulator](https://deskmonitor-desert-driver.surprisingredwood67.chatgpt.site) or download [DeskMonitor.html](tools/interactive/DeskMonitor.html) and open it locally. The standalone demo uses synthetic email, temperatures and dates. It embeds the real parser and the updated 125 × 44 Suburban sprite. Browser fonts, scenery and strip layout approximate the TFT and printer. No account access, network or device is needed to run the local file.

Try **Sat · After midnight** at 12:45 AM on Today to see Friday’s shift still active. Select Drive and adjust time and weather. On Week, load the sample email, then use Print and press the orange K0 button to generate planner strips. Hold K0 for 0.8 seconds to sleep. Rebuild with `node tools/interactive/build.mjs` after changing the sprite, parser or browser code.

### Hardware changes

- Use the S3 native USB data port and a data cable for power and serial. Check that the dock keeps supplying power with the laptop asleep. The X6 stays separate and charges independently. At 115200 baud with a newline, send `STATUS`, `OFF`, `WAKE`, `REFRESH` or `PAGE 0` through `PAGE 4` in widget order. No command can start a print.
- Drive stays selected after 60 seconds. All views still dim after five minutes. Screen sleep persists through a reset. Disable these options via KEEP_DRIVE_IDLE and REMEMBER_DARK. Verify BLK is a logic input and confirm polarity before wiring. Use an opaque mask over always-on board LEDs if needed.
- Enable **Gmail API v1** under Apps Script Services. The new manifest declares it. If using a standard Cloud project, enable the Gmail API there too. Reauthorize and deploy the updated script. Verify the week's seven rows against the email before enabling printing. Unknown rows block printing. A +1 marks a next-day finish.
- Set PRINTER_NAME to the exact advertised name. Confirm the X6 supports the AE30 service and AE01/AE02 characteristics, then test a print. Keep ENABLE_PRINTER at 0 until then. A Classic-only variant needs a different driver and an original ESP32 or PC bridge. Do not reuse the S3 pin map on a classic board.
- The optional **EC11 left header** OpenSCAD preset estimates dimensions from the screenshot and a similar board. Confirm with calipers, including control centres, header and cable clearances. Render and print fit_test first. Keep the original defaults for the alternate board.
- This revision has desktop checks only. Repeat the Arduino build and bench tests before relying on it. The older screenshots and test counts below describe the previous build.

**Status (Dec 21, 2026):** the backend and firmware are written, tested on a PC, and compile for the ESP32-S3. **Nothing has run on the real hardware yet.** That starts Dec 28 with the [first-boot checklist](#first-boot-checklist-dec-28) below. [HANDOFF.md](HANDOFF.md) has the full plan and decisions.

| Today | Week | Weather |
|---|---|---|
| ![Today](docs/previews/today-before-work.png) | ![Week](docs/previews/week.png) | ![Weather](docs/previews/weather.png) |
| **Drive** | **Print** | **Transition** |
| ![Drive](docs/previews/drive-dusk.png) | ![Print](docs/previews/print.png) | ![Transition](docs/previews/transition-16bit-50.png) |

These are rendered on a PC by the same drawing code the board runs, from the real December schedule (the weather is sample data). More are in [docs/previews](docs/previews), including the [printed strips](docs/previews/strips-2026-12-14.png) at full size.

## What's in the repo

| Folder | What it is |
|---|---|
| `backend/` | Google Apps Script web app. It reads the schedule emails from Gmail, gets the Tempe forecast, and returns compact JSON. Node tests in `backend/test`. |
| `firmware/DeskMonitor/` | The Arduino sketch. Open `DeskMonitor.ino` in the Arduino IDE. |
| `tools/host/` | Builds the firmware's drawing and data code on Linux, to run tests and render the previews. You don't need it to flash the board. |
| `tools/sim/` | A web simulator of the board, built from the firmware's own frames by `make sim`. |
| `case/` | A parametric 3D-printed case (OpenSCAD) with the screen tilted toward you. See [case/README.md](case/README.md). |
| `docs/previews/`, `docs/case/` | The rendered previews of the screens and the case. |

## Controls

| Input | Does |
|---|---|
| Turn the knob | Next or previous widget |
| Press the knob | Go to Today |
| **K0** (square button) | The widget's action: refresh (Today, Weather), next week (Week), honk (Drive), print (Print) |
| Hold **K0** | Screen off. Press any button to turn it back on |

After 60 seconds idle all views except Drive return to Today. After 5 minutes it dims, and the next touch only wakes it.

## Hardware and wiring

- **Board:** a generic ESP32-S3 dev board. Check the module marking for flash and PSRAM. For example, N16R8 means 16 MB flash and 8 MB PSRAM.
- **Display:** "2.4-inch TFT Display Screen With EC11 Rotary Encoder" (240×320, SPI). The driver chip is probably ST7789 or ILI9341.
- **Printer:** the "X6" mini sticker printer (Tiny Print app), 384 dots wide.

This wiring hasn't been tried yet. It avoids strapping pins (0, 3, 45, 46), USB (19, 20) and flash/PSRAM pins (26–37). Pins are set in `config.h`.

| Module pin | ESP32-S3 GPIO | Notes |
|---|---|---|
| SCL | 12 | SPI clock |
| SDA | 11 | SPI MOSI (there's no MISO) |
| CS | 10 | |
| DC | 9 | |
| RES | 8 | |
| BLK | 7 | Backlight, dimmed with PWM |
| A | 4 | Encoder phase A |
| B | 5 | Encoder phase B |
| PUSH | 6 | Encoder press |
| K0 | 15 | Square button |
| VCC | 3V3 | Check whether the module wants 5 V |
| GND | GND | |

The encoder and button pins use the ESP32's internal pull-ups.

## Arduino IDE setup (Windows laptop)

1. **Board support.** In *File → Preferences → Additional boards manager URLs*, add
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`.
   Then in *Boards Manager*, install **esp32 by Espressif Systems**. Version 3.3.x or 4.0.x both work.
2. **Libraries.** In *Library Manager*, install:
   - **LovyanGFX** 1.3.1
   - **ArduinoJson** 7.4.3
   - **NimBLE-Arduino** 2.6.1
3. **Board settings** (*Tools* menu):

   | Setting | Value |
   |---|---|
   | Board | ESP32S3 Dev Module |
   | USB CDC On Boot | Enabled (so Serial Monitor works over USB) |
   | Flash Size | What the module says (16MB for N16R8, 8MB for N8R…, else 4MB) |
   | PSRAM | **OPI PSRAM** for R8 modules, **QSPI PSRAM** for R2, Disabled if none |
   | Partition Scheme | **Minimal SPIFFS (1.9MB APP with OTA/128KB SPIFFS)** |

   The partition scheme keeps two app slots for over-the-air updates. The sketch uses about 1.2 MB of the 1.9 MB slot, or 1.4 MB with the printer turned on.
4. **Secrets.** Copy `secrets.example.h` to `secrets.h` in the same folder and fill in your Wi-Fi details, the backend URL and key, and an OTA password. Git ignores `secrets.h`.
5. Open `firmware/DeskMonitor/DeskMonitor.ino`, plug in the board's USB port (not the UART port, if it has two), and click **Upload**.

### Updating over Wi-Fi (OTA)

After the first USB flash, the board shows up in *Tools → Port* as a network port called `deskmonitor`. Upload to it like any other port; the IDE asks for the OTA password from `secrets.h`. The screen shows a progress bar while it updates.

## Backend: deploying the Apps Script

The board never sees your Gmail password. A small script in your Google account reads the schedule emails and gives the board only the JSON it needs.

1. Go to [script.google.com](https://script.google.com) and click **New project**. Name it "DeskMonitor".
2. Replace the contents of `Code.gs` with `backend/Code.gs` from this repo.
3. In **Project Settings** (the gear), tick **Show "appsscript.json" manifest file in editor**. Back in the editor, replace `appsscript.json` with `backend/appsscript.json`.
4. Still in **Project Settings → Script properties**, add `SECRET_KEY` with a long random value. You could, for example, use a password manager to generate 32 characters. Put the same value in `secrets.h` as `BACKEND_KEY`.
5. In the editor, pick `debugPayload` and click **Run**. Google asks you to allow reading Gmail and connecting to external services; allow it. The log shows the JSON the board will get. Check that your shifts are there.
6. Click **Deploy → New deployment**, choose type **Web app**, set *Execute as* to **Me** and *Who has access* to **Anyone**. Deploy and copy the URL (it ends in `/exec`) into `secrets.h` as `BACKEND_URL`.
7. To test it, open `<URL>?key=<SECRET_KEY>` in a browser. You should see the JSON. A wrong key returns `{"v":1,"error":"unauthorized"}`.

When you change `Code.gs` later, use **Deploy → Manage deployments → Edit → New version**. That keeps the same URL.

Notes:
- "Anyone" access is needed because the board can't sign in to Google. The key stops anyone else from reading the data.
- The script caches its answer for 10 minutes. Pressing K0 on Today asks for fresh data.
- Run the backend tests with `cd backend && npm test` (Node 18 or newer).

## First boot checklist (Dec 28)

Work through these in order. Each one names the setting in `config.h` to change if something's off.

1. **Board marking.** Read the module's flash and PSRAM size, and set *Flash Size* and *PSRAM* to match.
2. **Wire it up** as in the table above. If the module's VCC pin is marked 5V, use the 5V pin instead.
3. **Flash it** over USB with the Serial Monitor open at 115200. It prints `PSRAM: yes/no` and the free heap.
4. **Screen:**
   - Stays white or shows noise: change `TFT_DRIVER` to `TFT_DRIVER_ILI9341`.
   - Colours inverted (dark looks light): flip `TFT_INVERT`.
   - Red and blue swapped (the clock's date should be peach, the Weather sun yellow): flip `TFT_RGB_ORDER_BGR`.
   - Upside down or portrait: try `TFT_ROTATION` 3 (or 0/2).
5. **Knob:**
   - Wrong direction: set `ENCODER_REVERSE` to 1.
   - Two widgets per click, or a click that does nothing: change `ENCODER_STEPS_PER_DETENT` (4 or 2).
   - Then check that pressing the knob goes to Today, K0 refreshes, and holding K0 turns the screen off.
6. **Data.** Deploy the backend, fill in `secrets.h`, and flash again. Today should show the next shift within a few seconds of Wi-Fi connecting. If it doesn't, the Serial Monitor prints the reason (for example `Backend HTTP 401` or a TLS error).
7. **Printer**, once the rest works:
   1. Set `ENABLE_PRINTER` to 1 and flash.
   2. Turn the printer on, go to Print, and press K0. The screen shows each stage.
   3. If it says "Printer not found", check `PRINTER_NAME` against the name the Tiny Print app shows.
   4. Tune `PRINTER_ENERGY` (darkness; start at 12000) and the speeds for the sticker paper.
8. **OTA.** Check that `deskmonitor` appears as a network port, and try one upload over Wi-Fi.

## Host tools (tests and previews)

On Linux, with LovyanGFX and ArduinoJson in an Arduino libraries folder:

```
cd tools/host
make test    LIBS=~/Arduino/libraries   # 49 checks: time, payload, schedule status, printer packets
make preview LIBS=~/Arduino/libraries   # writes docs/previews/*.png
make sim     LIBS=~/Arduino/libraries   # frames for the web simulator, into tools/sim/out (needs Pillow and ffmpeg)
node make_fixture.js                    # rebuilds fixtures/payload.json from the backend code
```

To try the simulator locally, serve `tools/sim/out` after `make sim` (for example `python3 -m http.server`). It plays the frames in a mock-up of the board: the knob, K0 and the X6 printer.
