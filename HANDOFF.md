# DeskMonitor: project handoff

Written Dec 20, 2026, at the end of a planning chat, so a code chat can take over.
Hardware is at the owner's home. They're back Dec 28, so **nothing has been tested on hardware yet**.

## What we're building

A desk gadget on an ESP32-S3:

1. **A 2.4" color screen that works like an Apple Watch.** Turning the knob scrolls between widgets, with a short zoom-out, slide, and zoom-in transition between them.
2. **Printed "day strips"** of the week's work shifts on a Bluetooth sticker printer, sized to stick into the owner's paper planner.
3. **Later, a job queue.** Claude hands the board errands through this repo, and anything that acts on the real world needs a physical button press first.

About the owner: lives in Tempe, AZ (Arizona time, no daylight saving). Works irregular, mostly late-night shifts. Online classes (Calc 2, English) start Jan 19, 2027. Uses the **Arduino IDE on a Windows laptop** (ASUS ProArt PX13); sketches are in `Documents\Arduino`.

## Status at a glance

Updated Dec 21, 2026, after the first code session. Still **untested on hardware**.

| Area | Status |
|---|---|
| Planner system and strip design | Done (mockups) |
| Schedule emails | Parser written and tested against the December weeks |
| Printer protocol | Packet code written; CRC tested against all six vectors. BLE client written but **off** (`ENABLE_PRINTER 0`) until tested |
| Backend (Google Apps Script) | Written (`backend/`), 17 Node tests pass. Not deployed yet |
| Firmware | All five widgets, carousel, input, Wi-Fi/NTP/HTTPS/OTA written (`firmware/DeskMonitor/`) |
| Build toolchain | arduino-cli works in the cloud sandbox. Compiles on esp32 core 3.3.13 and 4.0.0, printer on and off |
| Host previews and tests | `tools/host`: 49 checks pass; PNG previews in `docs/previews` |
| README | Wiring, IDE setup, Apps Script deploy, first-boot checklist |

## Done so far

- **Planner workflow.** The month view holds deadlines only. Each weekly day box holds the shift, then gym and school, then what's due. Achievements lines are a log. Stickers are color-coded by area.
- **Read the December schedule from Gmail.** The email format and the three weeks of shifts are below.
- **Designed the strips** at real print size in Claude Design: https://claude.ai/artifact/98g8qBKS1hvB6YHMGd5oGf. There are two artboards: vertical day strips and a week summary sticker.
- **Identified the printer and researched its Bluetooth protocol.** The checksum algorithm is confirmed against six known packets.
- **Chose the display module and the architecture** (see Decisions).
- **Connected this repo.**

## Built on Dec 21: choices to review

These came up while writing the code. None changes an approved decision, but the owner may want a say.

- **Root certificates.** The current Mozilla bundle (Dec 3, 2026) no longer has GTS Root R2 or GlobalSign Root CA, so `certs.h` holds GTS Root R1, R3 and R4 only. Google's RSA chains end at R1 and its ECDSA chains at R3/R4. If the TLS fetch fails on Dec 28, check this first.
- **Sprites without PSRAM** are 8-bit *palette* sprites holding the exact PICO-8 colours, not RGB332, so both modes look identical. With PSRAM they're 16-bit, as decided. Both modes compose transition frames in 30-row bands, double-buffered so drawing overlaps the SPI transfer.
- **Memory without PSRAM is tight:** two 77 KB cards and two 19 KB bands. The Print preview briefly needs another 42 KB, and BLE printing needs more. If a no-PSRAM board runs out, the first thing to cut is printing while Wi-Fi is busy.
- **Backend JSON** adds `weeks` (the Mondays the emails cover), so the board knows when next week is posted, and an optional `note` on a shift for odd cell text such as "VAC".
- **Today's "free time"** is the time until work minus `PREP_MINUTES` (30) for getting ready and driving. The status turns orange under 2 h and red inside the prep window.
- **Drive's K0** honks (a speech bubble). The plan gave Drive no action.
- **Print** prints next week once it's posted, otherwise this week. It prints both strips in one 866-row job. The week summary sticker isn't printed yet.
- **Meetings on strips:** a dotted line across the box and "MTG" with the time in the label column. The design didn't show meetings.
- **Strip fonts:** FreeSansBold 9pt, scaled to 0.72–0.8 for the 10–11 px labels in the design. Check legibility on real sticker paper.

## Hardware

### ESP32-S3
- A generic ESP32-S3 dev board. The owner read the module marking on Dec 21: **N16R8**, so 16 MB flash and 8 MB octal PSRAM. In Arduino IDE use Flash Size 16MB and PSRAM "OPI PSRAM".
- It currently runs the owner's `SuburbanOBD` sketch, which is saved on the laptop. Flashing DeskMonitor replaces it.

### Display module (~$6, AliExpress)
- Listing title: "1.8-inch 2.4-inch TFT Display Screen With EC11 Rotary Encoder Combination Module SPI Interface". The 2.4" version is 240×320.
- Header pins: `GND VCC SCL SDA RES DC CS BLK A B PUSH K0`. SCL is the SPI clock and SDA is MOSI; there's no MISO. A and B are the encoder phases, PUSH is the encoder press, and K0 is assumed to be the separate square tactile button.
- **The driver chip is unknown**, probably ST7789V or ILI9341. Color order (RGB/BGR) and inversion may need flipping too.

### Printer
- cudinham "Mini Sticker Printer, X6 Print Pod" (Amazon, bought Nov 2024). It pairs with the **Tiny Print** app and calls itself **X6**.
- Thermal, black and white only. 2-inch paper (sticky and plain rolls), 200 dpi, **384 dots per line**, 1200 mAh battery.
- Part of the "cat printer" family of cheap Bluetooth LE thermal printers.

### Proposed wiring (unverified)
This avoids strapping pins (0, 3, 45, 46), USB (19, 20) and flash/PSRAM pins (26–37).

| Module | ESP32-S3 GPIO |
|---|---|
| SCL (SCK) | 12 |
| SDA (MOSI) | 11 |
| CS | 10 |
| DC | 9 |
| RES | 8 |
| BLK (backlight, PWM) | 7 |
| A | 4 |
| B | 5 |
| PUSH | 6 |
| K0 | 15 |
| VCC | 3V3 (check whether the module wants 5 V) |
| GND | GND |

Use `INPUT_PULLUP` on A, B, PUSH and K0.

## Decisions

**The owner approved every decision in this section on Dec 20, 2026**, including the Google Apps Script backend. Treat them as the plan, not suggestions. Check with the owner before changing one.

- **Firmware language: Arduino C++, not MicroPython.** Smooth full-screen animation needs it.
  - Libraries, newest as of Dec 20, 2026: **LovyanGFX 1.3.1, ArduinoJson 7.4.3, NimBLE-Arduino 2.6.1**.
  - The sketch must build in the Arduino IDE with esp32 core 3.x *and* 4.0. Stay compatible with both, for example by using `analogWrite` for the backlight instead of the `ledc` API, which changed in 3.0.
  - Lay it out as a sketch folder: `firmware/DeskMonitor/DeskMonitor.ino` plus `.cpp` and `.h` files.
- **Gmail access goes through Google Apps Script, not IMAP on the board.** Approved by the owner.
  - A small Apps Script web app in the owner's Google account reads the schedule emails, parses them, fetches the weather, and returns compact JSON. The board only stores the web-app URL and a secret key, never a Gmail password.
  - The alternative considered was a second Gmail account with a forwarding filter and an IMAP app password. It has more parts and puts a credential on the device.
  - Deploy settings: execute as the owner, access set to "Anyone", and every request must include `?key=SECRET`.
  - The board must follow the 302 redirect from `script.google.com` to `script.googleusercontent.com`.
  - TLS: verify against a few Google roots (GTS Root R1–R4 and GlobalSign Root CA, from the Mozilla bundle). Don't use `setInsecure()`.
- **Weather: Open-Meteo**, which needs no API key. The backend fetches it, not the board.
- **Time:** NTP with POSIX TZ `MST7`.
- **Look: 8-bit.**
  - Use the PICO-8 16-color palette and pixel fonts (LovyanGFX `Font8x8C64` or `Font0`, scaled up).
  - Landscape, 320×240.
- **Controls:**
  - Turning the knob scrolls widgets.
  - Pressing the knob goes home (Today).
  - **K0** does the current widget's action (refresh, or confirm a print). Holding K0 turns the screen off and on.
  - After 60 s idle, return to Today. After 5 min idle, dim the backlight.
- **Transition (about 250 ms):**
  - The current card zooms out to about 86% with rounded corners and slides away as the next card slides in. The next card then zooms back to full size, with page dots showing during the move.
  - Render it with LovyanGFX `pushRotateZoom` from per-widget sprites. If `psramFound()`, use full 16-bit sprites in PSRAM. Otherwise, use 8-bit sprites and draw the frame in horizontal bands.
- **Printing happens only on a K0 press**, never automatically.
- **Job queue (later):**
  - The board polls this private repo every 15–30 s for job files.
  - Jobs are signed. Anything physical needs a K0 press, with the action shown on screen. There's an on-device log of jobs.
  - Prefer a fixed set of built-in JSON commands over running arbitrary code. Reflash only by choice, using OTA.
- **Updates:** use ArduinoOTA after the first USB flash, with a partition scheme that has OTA slots (`min_spiffs.csv` works on 4 MB and up).

## Widgets (v1)

1. **Today** (home)
   - Big clock and date.
   - A day bar from 6 AM to 3 AM showing the shift block and a moving NOW marker.
   - A status line: "Work in 3h 12m", "On shift · 2h left" or "Off today", plus free time left before work.
   - A small "Classes start in N days" line until Jan 19, 2027, then "Week N".
   - The owner has wanted a day-progress bar for time blindness, so this widget is the most important one.
2. **Week:** Mon–Sun rows with shift bars (same look as the week sticker), today highlighted, and total hours. K0 flips to next week once it's published.
3. **Weather:** current temperature and condition, plus 7 days of pixel icons with high, low and rain %.
4. **Drive:** an 8-bit **2001 Chevy Suburban** (the owner's truck) driving across a parallax Tempe desert with saguaros, mountains and road dashes. The sky follows the real time of day using sunrise and sunset, and the weather shows rain or clouds when the forecast does.
5. **Print:** an on-screen preview of this week's strips. K0 prints them.

## Reference: schedule emails

- **Sender:** `no.reply@innout.com`.
- **Subject:** `INO #230 Schedule MM/DD/YY - MM/DD/YY` (sometimes `Schedule & Meeting`).
- **Timing:** sent about 6 days before each Mon–Sun week starts.
- **Body:** HTML only. Each row looks like
  `<th style="height:50px" rowspan="1">MON:<br>11/30</th><td align="center">06:00pm-11:30pm</td>`.
  A day off is `OFF`. Overnight shifts cross midnight (`09:00pm-02:15am`, `03:30pm-12:00am`).
- **Meetings** appear after the table: `Mandatory Store Meeting on 12/05/2026 at 08:45 AM`.
- **Ignore** other mail from the same sender: time-off notices, sick-day confirmations, promotions.
- **Parsing plan:**
  1. Strip tags and collapse whitespace.
  2. Match `(MON|TUE|WED|THU|FRI|SAT|SUN):\s*(\d{1,2})/(\d{1,2})\s+(OFF|\d{1,2}:\d{2}[ap]m\s*-\s*\d{1,2}:\d{2}[ap]m)`. Keep any other cell text as a note.
  3. Take the year from the subject's date range, so Dec→Jan weeks work.
  4. If a week has more than one email, the latest one wins.
- **Test data** (the owner's real December shifts):
  - **Nov 30–Dec 6:** Mon 6:00p–11:30p, Tue 6:00p–11:45p, Wed OFF, Thu OFF, Fri 9:00p–2:15a, Sat 3:30p–12:00a (plus the 8:45a meeting), Sun 3:30p–12:00a
  - **Dec 7–13:** Mon 5:30p–11:00p, Tue OFF, Wed 4:30p–10:00p, Thu OFF, Fri 5:30p–2:15a, Sat 5:30p–2:15a, Sun 4:00p–12:00a
  - **Dec 14–20:** Mon 5:30p–1:45a, Tue 3:00p–11:00p, Wed 5:00p–10:30p, Thu 7:55a–5:00p, Fri 5:00p–2:15a, Sat OFF, Sun OFF

### Proposed backend JSON
```json
{"v":1,"generated":"2026-12-20T20:15:00-07:00",
 "shifts":[{"d":"2026-12-14","s":1050,"e":1545},{"d":"2026-12-19","off":true}],
 "meetings":[{"d":"2026-12-05","t":525,"label":"Store meeting"}],
 "weather":{"now":{"t":67,"code":2,"day":1},
   "days":[{"d":"2026-12-20","hi":70,"lo":45,"code":3,"rain":10,"rise":437,"set":1043}]},
 "errors":[]}
```
`s`, `e`, `t`, `rise` and `set` are minutes after local midnight. An `e` over 1440 means the shift ends after midnight.

## Reference: weather (Open-Meteo)

```
https://api.open-meteo.com/v1/forecast?latitude=33.4255&longitude=-111.94
  &current=temperature_2m,weather_code,is_day
  &daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max,sunrise,sunset
  &temperature_unit=fahrenheit&timezone=America%2FPhoenix&forecast_days=7
```

WMO codes:

| Code | Meaning |
|---|---|
| 0 | Clear |
| 1–2 | Mainly clear or partly cloudy |
| 3 | Overcast |
| 45, 48 | Fog |
| 51–57 | Drizzle |
| 61–67 | Rain |
| 71–77 | Snow |
| 80–82 | Showers |
| 85–86 | Snow showers |
| 95–99 | Thunderstorm |

## Reference: printer protocol

- **Bluetooth LE:**
  - Service `0000ae30-0000-1000-8000-00805f9b34fb`.
  - Write characteristic `…ae01…` (write without response).
  - Notify characteristic `…ae02…`.
- **Packet layout:** `51 78 | cmd | 00 | len_lo len_hi | payload | crc8(payload) | FF`.
- **CRC8:** polynomial 0x07, initial value 0x00, computed over the payload only. **Verified** against these vectors:
  - `[33]` → `99`
  - `[32]` → `9E`
  - `[19]` → `4F`
  - `[30 00]` → `F9`
  - lattice start → `A1`
  - lattice end → `11`
- **Commands:**

  | Cmd | Meaning | Payload |
  |---|---|---|
  | `A1` | Feed paper | u16 LE |
  | `A2` | Raw line | 48 bytes |
  | `A3` | Device state | |
  | `A4` | Quality | `33` |
  | `A6` | Lattice | start `AA 55 17 38 44 5F 5F 5F 44 38 2C`; end `AA 55 17 00 00 00 00 00 00 00 17` |
  | `AE` | Flow control, from the printer | `10` = pause, `00` = resume |
  | `AF` | Energy | u16 LE |
  | `BD` | Speed | u8, smaller is faster |
  | `BE` | Print type | `00` = image |
  | `BF` | RLE line | bit 7 = color, bits 0–6 = run length |

- **Pixels:** 1 bit per pixel, 48 bytes per line. **The leftmost pixel is the LSB** of each byte. Send an all-white first line.
- **Sequence to try first** (combined from two write-ups):
  `A3` · `A4 33` · lattice start · `AF energy` · `BE 00` · `BD 30` · lines (`A2`) · `BD 19` · `A1 30 00` · `A1 30 00` · lattice end · `A3`.
  Chunk writes to MTU−3, and stop sending while paused by `AE 10`.
- **Unknowns:**
  - What separates `x6` from `x6_n` in the Tiny Print app.
  - Whether this model prefixes packets with `0x12`.
  - The right energy for sticker paper. Start around 12000 and tune.
- **Prior art:**
  - rbaron/catprinter (Python)
  - TheNitek/CatGFX (ESP32 Arduino)
  - joepie91/cat-printer-protocol (codeberg, docs)
  - parzivail.github.io/ble-thermal-printer (X6h)
  - werwolv.net/blog/cat_printer

## Reference: strip geometry

- 8 dots per mm. The paper is 384 dots wide.
- Each strip is **15 mm wide (120 dots)**.
- Planner day-box heights:
  - **Mon–Fri:** 1 15/16 in = 49.2 mm = **394 dots**
  - **Sat–Sun:** 13/16 in = 20.6 mm = **165 dots**
- The axis runs from **6 AM at the top to 3 AM at the bottom**.
  - Hour ticks, with labels every 3 h (every 6 h on weekend strips).
  - The shift is filled black, with start and end times beside it.
  - Day and date go in the header.
- **Two prints per week:** Mon/Tue/Wed side by side, then Thu, Fri, and Sat stacked over Sun. There are 12-dot gaps with dashed cut lines. Strips stick to the left edge of each day box.

## To do, in order

### Before Dec 28 (no hardware needed): done Dec 21
1. Done: **Apps Script backend:** `backend/Code.gs` and `appsscript.json`, plus Node tests for the parser using the sample emails above.
2. Done: **Firmware.** Build the sketch skeleton with:
   - `config.h` for pins, display driver and location.
   - `secrets.example.h` for Wi-Fi, backend URL, key and OTA password.
   - Display init, encoder handling, the carousel with transitions, data fetching, and the five widgets.
3. Done: **Get it compiling** for esp32 core 3.x and 4.0.
4. Done: **Host previews:** compile the widget drawing code on a PC (LovyanGFX sprites work off-device) and save PNGs to check layouts.
5. Done: **Printer module:** a strip renderer (1-bit sprite to rows) and a NimBLE client, disabled behind a flag until it's tested.
6. Done: **README:**
   - Wiring.
   - Arduino IDE setup: board "ESP32S3 Dev Module", PSRAM and partition options, and libraries.
   - Apps Script deploy steps.
   - A first-boot checklist.

### Dec 28 (with hardware): follow the README's first-boot checklist
7. Read the board marking (flash and PSRAM) and the display driver. Wire everything, flash a display test, and fix driver, rotation, colors or inversion.
8. Check encoder direction, steps per detent, and both buttons.
9. Deploy the Apps Script, put the URL and key in `secrets.h`, and confirm data shows up.
10. **Printer:**
    1. Run a BLE scan to confirm the name and services.
    2. Print one test line.
    3. Tune energy and speed.
    4. Print real strips.
11. Turn on OTA updates.

### Later
12. Build the job queue through this repo: signed jobs, K0 confirm, a log screen.
13. Ideas:
    - School due dates from class emails.
    - A gym streak.
    - A prompt to print new strips when a schedule arrives, still requiring K0.

## Notes for a cloud code environment

- **Use arduino-cli, not PlatformIO.** The arduino-cli release from GitHub, Espressif's board index (`https://espressif.github.io/arduino-esp32/package_esp32_index.json`) and the Arduino library index all download fine through the sandbox proxy. Only one esp32 core version is installed at a time; `arduino-cli core install esp32:esp32@<version>` swaps it.
- Compile with a copy of the sketch that has `secrets.h` made from `secrets.example.h`:
  `arduino-cli compile -b "esp32:esp32:esp32s3:PSRAM=opi,PartitionScheme=min_spiffs,CDCOnBoot=cdc" firmware/DeskMonitor`
- Host tests and previews: `make -C tools/host test preview LIBS=<arduino libraries folder>` (no SDL needed; it builds LovyanGFX with `LGFX_LINUX_FB` and only uses sprites).
- On the owner's laptop none of this matters. The Arduino IDE (or a local code chat) can compile and upload over USB directly.
