# Case

A parametric 3D-printed case for the display module (with its EC11 knob and K0 button) and the ESP32-S3 dev board. The screen leans back 35° so it faces you from a desk. There's open space inside for Dupont jumper wires between the two boards.

The model is one OpenSCAD file, [`deskmonitor_case.scad`](deskmonitor_case.scad). Open it in [OpenSCAD](https://openscad.org) and use **Window > Customizer** to change the numbers. Pick a part, press **F6** to render it, then use **File > Export > STL**.

| | |
|---|---|
| ![Assembled case](../docs/case/front.png) | ![Cutaway from the side](../docs/case/cutaway.png) |
| ![Exploded view](../docs/case/exploded.png) | ![Parts laid out for printing](../docs/case/print-layout.png) |

With the default numbers it's about 101 mm wide, 97 mm deep and 64 mm tall.

## Top blackout switch

The roof now takes a normally open momentary switch. The default opening is 7.2 mm at 74% of the case width. Measure the threaded barrel, retention nut, maximum panel thickness and internal body including wire bends. Adjust `blackout_d` and `blackout_x` before slicing. Set `blackout_d = 0` to omit it. The stand-in in assembly view is approximate. The older pictures above predate the switch.

With power removed, connect one switch terminal to GPIO16 and the other to ground. The firmware enables the internal pull-up. Tap for blackout and hold for 0.8 s for Settings. Check clearance against the PCB, clamp posts and cable before tightening. The face fit test does not include the roof. Check the roof cutout separately. Use opaque filament or a removable light shield for any permanent board LEDs.

## Measure first

The module and dev-board sizes are guesses from seller listings, which disagree with each other. Before printing the case:

1. Measure your parts with calipers and fix the **Display module** and **ESP32-S3 board** sections in the Customizer:

   | Setting | What to measure |
   |---|---|
   | `pcb_w`, `pcb_h` | The display module's circuit board, with the screen on the left |
   | `glass` | Where the glass sits on the board: left edge, bottom edge, width, height |
   | `glass_z` | From the board's front surface to the glass's front surface |
   | `active` | Where the lit pixels are (turn the screen on, or look for the black border inside the glass) |
   | `enc`, `k0` | Centres of the knob shaft and the K0 button, from the board's bottom-left corner |
   | `enc_body`, `k0_body` | Width of the encoder's square body and of the K0 switch |
   | `header_edge` | Which edge the pin header is on, seen from the front |
   | `esp_l`, `esp_w` | The ESP32 board's length and width |
   | `usb_cut`, `usb_z` | Size of the opening for the USB-C plug, and the height of the ports' centre above the board |

   All positions are in millimetres from the board's bottom-left corner as you look at the screen.

2. Print **`fit_test`**, a thin plate (about 20 minutes) with the screen window, the knob and K0 holes, and a rim where the board goes. Press the module into it from behind. If the window, knob and button line up, print the case.

## Printing

No supports are needed. PLA or PETG, 0.2 mm layers, 3 walls and 15–20% infill all work.

| Part | How it lies on the bed |
|---|---|
| `shell` (face, sides and top) | Face down, so the screen window comes out smooth. The model is already turned that way. |
| `base` (floor, back wall and ESP32 holder) | Floor down |
| `clamps` (4 small tabs) | Flat |

`print_all` lays all three out together. The `assembly`, `cutaway` and `exploded` views are for looking, not printing.

**Hardware:** 8 × M3 screws, 8–10 mm long. Self-tapping screws are best, but ordinary M3 screws cut their own thread in PLA or PETG.

## Putting it together

1. Wire the module to the ESP32 first (see the wiring table in [HANDOFF.md](../HANDOFF.md)), and check that it works.
2. Push the module into the back of the face, so the knob and K0 come through their holes and the glass sits against the window. Screw the 4 clamps onto the posts beside the board, with each clamp's tail over the board's edge.
3. Clip the ESP32 into the base, pins down, USB end first: the USB end rests on its ledge, and the far end snaps under the lip.
4. Lower the shell over the base, with the USB-C ports at the side opening. Fix it with 4 screws through the side walls.

Stick-on rubber feet stop it sliding when you press the knob.

## Changing the angle

`tilt` is how far the screen leans back from vertical. 35° suits a screen 50–70 cm away when you're seated at a desk. Use more if it sits lower or closer, and less if it sits on a shelf. The case resizes itself: at 20° it's 81 mm deep, at 50° it's 124 mm deep.

Other settings are worth knowing:
- **`chin`** is how high the screen sits on the face. Left at 0, it's worked out so that jumper plugs on a header along the module's bottom edge clear the floor. If your header is on another edge, set `header_edge` and the case gets shorter.
- **`depth`** is the case's depth, front to back. Left at 0, it's worked out from the parts.
- **`wire_room`** is how much space is kept behind the module for wires.
- **`esp_lift`** is how high the ESP32 sits above the floor. 24 mm leaves room for jumper plugs under pins that point down. Lower it if your board's pins point up or the wires are soldered.

## Optional room sensor

Use a small 3.3 V-compatible SHT40 breakout. Place it outside the enclosure on the cool side, or in a separate ventilated pocket with openings to ambient air and a divider from the warm electronics. Route four short wires to 3V3, GND, GPIO17 (SDA) and GPIO18 (SCL). Keep the sensor clear of glue, dust and the exhaust from the ESP32 and LCD. Existing rear vents are for the electronics and may carry warm air. Measure the exact breakout and connector before designing its clip or pocket; the main case geometry has not been changed for an unknown breakout.
