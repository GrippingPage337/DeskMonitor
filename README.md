# DeskMonitor

**[Start here for the no-screen build](tools/bench/README.md)** · Windows with both boards connected? Extract the entire branch ZIP to a short writable path and run **Start-Desk.cmd**. The ESP32-S3 serves the real display to Safari. The original ESP32 acts as a wireless input and diagnostic remote. The linked browser simulator below remains a separate demo with simulated music.

A USB-C desk display for an ESP32-S3, a 2.4-inch TFT and an EC11 encoder. Turn the knob to browse eight tabs — Today, Week, Weather, Drive, Now Playing, QIDI Q2, Habits and Kasa Lights. Press the knob on **Week** for **Print** or on **Weather** for **Moon phase**. Press again to go back.

[Open the interactive simulator](https://deskmonitor-desert-driver.surprisingredwood67.chatgpt.site) · [Set up KL135 bulbs, the Q2 and legacy USB tools](tools/bridge/README.md) · [Print the enclosure](case/README.md)

The monitor can run on USB power alone. Wi-Fi supplies the clock, email schedule and weather. The Q2 and compatible KL135 bulbs communicate with the ESP32 on the local network. Music uses Spotify directly over Wi-Fi after local pairing. The X6 sticker printer uses Bluetooth after its compatibility is confirmed.

## Interactive edition · December 22

[Open the private simulator](https://deskmonitor-desert-driver.surprisingredwood67.chatgpt.site) or download [DeskMonitor.html](tools/interactive/DeskMonitor.html) and open it locally. The standalone demo uses synthetic email, temperatures and dates. It embeds the real parser and the updated 125 × 44 Suburban sprite. Browser fonts, scenery and strip layout approximate the TFT and printer. No account access, network or device is needed to run the local file.

Try **Sat · After midnight** at 12:45 AM on Today to see Friday’s shift still active. Select Drive and adjust time and weather. On Week, load the sample email. Use K0 to choose the week, press the knob to preview it, then press the orange K0 button to generate planner strips. On Weather, press the knob to see the moon and use K0 to compare today with seven days ahead. Try Music with K0 locked. On Lights, disconnect the sample PC and turn a lamp on. Hold the black button on top for settings. Rebuild with `node tools/interactive/build.mjs` after changing the sprite, parser or browser code.

### Hardware changes

- Use the S3 native USB data port and a data cable for power and serial. Check that the dock keeps supplying power with the laptop asleep. The X6 stays separate and charges independently. At 115200 baud with a newline, send `STATUS`, `OFF`, `WAKE`, `REFRESH` or `PAGE 0` through `PAGE 9`. The USB page numbers stay the same — 0 Today, 1 Week, 2 Weather, 3 Drive, 4 Week / Print, 5 Music, 6 Weather / Moon, 7 QIDI, 8 Habits, 9 Lights. No command can start a print.
- Drive stays selected after 60 seconds. All views still dim after five minutes. Screen sleep persists through a reset. Use Settings to change pinning or dimming. REMEMBER_DARK controls sleep persistence. Verify BLK is a logic input and confirm polarity before wiring. Use an opaque mask over always-on board LEDs if needed.
- Enable **Gmail API v1** under Apps Script Services. The new manifest declares it. If using a standard Cloud project, enable the Gmail API there too. Reauthorize and deploy the updated script. Verify the week's seven rows against the email before enabling printing. Unknown rows block printing. A +1 marks a next-day finish.
- Set PRINTER_NAME to the exact advertised name. Confirm the X6 supports the AE30 service and AE01/AE02 characteristics, then test a print. Keep ENABLE_PRINTER at 0 until then. A Classic-only variant needs a different driver and an original ESP32 or PC bridge. Do not reuse the S3 pin map on a classic board.
- The optional **EC11 left header** OpenSCAD preset estimates dimensions from the screenshot and a similar board. Confirm with calipers, including control centres, header and cable clearances. Render and print fit_test first. Keep the original defaults for the alternate board.
- This revision has desktop checks only. Repeat the Arduino build and bench tests before relying on it. The older screenshots and test counts below describe the previous build.

**Bench status** — the original five-page sketch had an S3 build. The eight tabs and two nested views have desktop checks only. Use the [first-boot checklist](#first-boot-checklist-dec-28) before relying on the display. [HANDOFF.md](HANDOFF.md) records the original design.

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
| `tools/interactive/` | Current ten-screen interactive simulator and its single-file build. |
| `tools/bridge/` | Optional PC integration, local setup instructions and tests. |
| `tools/sim/` | Original five-screen web simulator of the board, built from the firmware's own frames by `make sim`. |
| `case/` | A parametric 3D-printed case (OpenSCAD) with the screen tilted toward you. See [case/README.md](case/README.md). |
| `docs/previews/`, `docs/case/` | The rendered previews of the screens and the case. |

## Controls

The pictured 12-pin EC11 module appears to be non-touch. The hardware interface uses the knob, K0 and the top switch. The browser adds clickable tabs and swipe gestures for convenience.

| Input | Action |
|---|---|
| Turn the knob while browsing | Move between the eight main tabs, including from a nested view. |
| Press the knob while browsing | Open Week → Print or Weather → Moon phase. Press again to return. On other tabs, return to Today. |
| K0 on Week | Switch between this week and next week when posted. |
| K0 on Week → Print | Print the week shown in the preview. Opening the preview does not start a print. |
| K0 on Today, Weather or Drive | Refresh on Today or Weather. Honk on Drive. |
| K0 on Now Playing | Lock or unlock. Turn for volume, press once for play/pause, twice within 320 ms for next track. |
| K0 on Weather → Moon phase or QIDI | Compare today with seven days ahead, or request a read-only printer update. |
| K0 on Habits | Lock or unlock. Turn to choose a row and press to mark or undo today's check. |
| K0 on Lights | Lock or unlock. Turn to choose a bulb. Press once for power or twice to enter dimming. Press to leave dimming. |
| Tap the top switch | Blackout or wake, even while locked. The board stays powered. Holding K0 also toggles blackout. |
| Hold the top switch for 0.8 seconds | Open settings. Turn to select and press to edit. Use K0, Save & exit, or hold the top switch again to save. |

Settings control brightness (5–100%), dim and home timers (0 disables), Drive pinning and the trip display. Defaults are a one-minute return to Today and five-minute dim. Locked pages and Settings stay selected. A locked knob remains functional while dimmed. Blackout cancels pending clicks and leaves the next press for waking.

**Weekly check-ins** use the same 3 AM local day boundary as the planner. Workout earns 25 XP, reading 20 minutes earns 15, Fusion practice earns 50 and study earns 30. Complete all four for 50 more. Undoing removes the matching points and bonus. Each 100 XP is one virtual mile on the Suburban. On Monday at 3 AM the grid resets and the trip total carries forward in flash. Edit the four names and values in `desk.h` to personalize them. The simulator uses a fixed sample week and its own browser storage.

**Moon** uses a mean lunar cycle to approximate the illuminated fraction and days until full. Drive uses the same phase at night. The preview uses sample Arizona dates.

## Room temperature and humidity

Optional SHT40 digital temperature/humidity breakout (I2C address 0x44). Use a 3.3 V compatible breakout with I2C pull-ups to 3.3 V. No additional Arduino library is needed. Weather displays local Fahrenheit temperature and relative humidity alongside the forecast; press the knob for Moon as before. The sensor is sampled every ten seconds with CRC validation, works offline, and reports a missing sensor instead of inventing readings. Set ENABLE_ROOM_SENSOR to 0 in config.h if you omit it. The simulator's room sliders are synthetic.

| SHT40 breakout | ESP32-S3 |
|---|---|
| VIN / VCC | 3V3 |
| GND | GND |
| SDA | GPIO17 |
| SCL | GPIO18 |

Check that GPIO17 and GPIO18 are exposed on your particular board. Mount the breakout where it can measure fresh room air, away from the processor, TFT backlight, hot exhaust and direct sunlight. See [the case notes](case/README.md). Compare indoor readings with a reference thermometer after the device has warmed up. Datasheet: [Sensirion SHT4x](https://sensirion.com/media/documents/33FD6951/662A593A/HT_DS_Datasheet_SHT4x.pdf).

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
| Blackout | 16 | Separate normally open, momentary top switch between GPIO16 and GND |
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

   The partition scheme keeps two app slots for over-the-air updates. Check the reported size with your enabled integrations before choosing a final partition layout.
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
   - Then check Today, K0 refresh, a top-button tap to black out and wake, and a hold to open Settings. Confirm that a reset while dark stays dark.
   - Test direct lighting with the laptop disconnected. Connect USB data and start the Windows companion only after testing standalone operation.
6. **Data.** Deploy the backend, fill in `secrets.h`, and flash again. Today should show the next shift within a few seconds of Wi-Fi connecting. If it doesn't, the Serial Monitor prints the reason (for example `Backend HTTP 401` or a TLS error).
7. **Printer**, once the rest works:
   1. Set `ENABLE_PRINTER` to 1 and flash.
   2. Turn the printer on and open Week. Use K0 to select the desired week, press the knob to open Print and check the dates, then press K0 to print. The screen shows each stage.
   3. If it says "Printer not found", check `PRINTER_NAME` against the name the Tiny Print app shows.
   4. Tune `PRINTER_ENERGY` (darkness; start at 12000) and the speeds for the sticker paper.
8. **OTA.** Check that `deskmonitor` appears as a network port, and try one upload over Wi-Fi.

## Host tools (tests and previews)

On Linux, with LovyanGFX and ArduinoJson in an Arduino libraries folder:

```
cd tools/host
make test    LIBS=~/Arduino/libraries   # 49 checks: time, payload, schedule status, printer packets
make sections LIBS=~/Arduino/libraries # tab navigation, selected week and print checks
make preview LIBS=~/Arduino/libraries   # writes docs/previews/*.png
make sim     LIBS=~/Arduino/libraries   # frames for the web simulator, into tools/sim/out (needs Pillow and ffmpeg)
node make_fixture.js                    # rebuilds fixtures/payload.json from the backend code
```

To try the simulator locally, serve `tools/sim/out` after `make sim` (for example `python3 -m http.server`). It plays the frames in a mock-up of the board: the knob, K0 and the X6 printer.
