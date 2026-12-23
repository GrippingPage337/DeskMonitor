> Current firmware uses direct Spotify Wi-Fi control and ignores USB music frames. See [pairing and phone display](../bench/README.md). Windows music instructions below are for earlier firmware.

# Standalone DeskMonitor and the optional Windows companion

Use an ESP32-S3. One USB-C cable powers the desk unit. Plug it into a powered dock for music, or a USB power supply for independent operation. A sleeping laptop may cut power to its dock. If that happens, the display and any hotspot on it will both stop.

| Function | What needs to be running |
|---|---|
| Drive, planner, Moon, habit check-ins, settings | S3. The clock needs an initial internet time sync after a cold boot. Last good planner data, blackout, settings and habits persist. |
| New email and weather | S3, home internet and the deployed Google Apps Script. No laptop process. |
| Printer progress | S3 and QIDI Q2 on the same reachable network. No laptop process. |
| Kasa lights | S3 and compatible KL135 bulbs on home Wi-Fi or the experimental local hotspot. No PC with direct mode configured. |
| Paper strips | S3 and the separately powered Bluetooth sticker printer, once its protocol is verified and enabled. |
| Now Playing and volume | Awake Windows PC, companion and a USB data connection to the S3. |

## Start with one KL135

1. Leave the bulb on its current 2.4 GHz Wi-Fi. Find its model, MAC and signal in **Kasa → bulb → settings → Device Info**. Tap the Wi-Fi icon for dBm. Get its LAN IPv4 address from the router and reserve that address for the bulb. Confirm the S3 can reach that network. A guest network with client isolation may prevent commands.
2. In the sketch's ignored `secrets.h`, define the list below. These are placeholders. Substitute your own name, reserved address and MAC. A blank MAC is allowed for a reserved home address, but specifying it guards against accidentally operating another KL135 after a DHCP change.

```cpp
#define KL135_BULBS {"Desk","192.168.1.51","02:00:00:00:00:51"}
```

3. Compile and flash. Power the board from USB with the PC companion stopped. Turn to **Kasa Lights**. A successful read shows power or brightness and the bulb's own signal. **K0** locks the knob to the list. Turn to select a bulb. Press once to toggle. Press twice within 320 ms for brightness, turn in 5% increments and press once to return. Dimming an off bulb turns it on. Press K0 to unlock.
4. Verify power and dimming on one real bulb before adding others. Separate entries with commas, up to four. The direct client ignores USB lighting updates, so it can be used alongside Windows music control. The configuration is local to the sketch and takes effect at boot.

```cpp
#define KL135_BULBS {"Desk","192.168.1.51",""}, {"Bedside","192.168.1.52",""}
```

The S3 uses the original Kasa IoT lighting service at the addresses you supplied. It verifies the reported model and any configured MAC before writes, then requests the state again. A pending action shows three dots. ERR means the command or readback did not confirm the requested change. N/A means no current reading. Selecting the list requests fresh readings. The background worker normally polls every six seconds and retries offline bulbs every four. It discards old actions during outages. Only the newest pending target for each bulb is kept.

This targets the local service in [published KL135 samples](https://github.com/python-kasa/python-kasa/blob/master/SUPPORTED.md) for US hardware 1.0 and 2.6. Firmware can vary. The original protocol provides no strong security. Use it only on a trusted private network and never forward its port to the internet. An incompatible bulb stays unavailable. Do not disable authentication or downgrade firmware.

## If a light lags or drops off Wi-Fi

Local control removes the PC and the cloud from the command path. The bulb still needs a wireless link. [TP-Link's troubleshooting guide](https://www.tp-link.com/us/support/faq/3434/) flags readings below −70 dBm. Test a closer access point or a separate 2.4 GHz SSID when signal is weak. Compare the same bulb in the Kasa app and on the monitor. If both fail simultaneously, check that the bulb still has power, its address is unchanged and client isolation is off on the trusted network.

### Optional S3 hotspot

Use this only if the desk unit is near the bulbs and stays powered continuously. Start with one bulb. The S3 can stay on home Wi-Fi for time, mail, weather and Q2 status while hosting a second SSID. Both use one radio. The SSID provides a local network without internet forwarding. Cloud services, app setup, remote access and voice assistants may fail on it. A separate 2.4 GHz home access point is preferable when those matter.

Set both hotspot values in `secrets.h` with a unique 12–63 character password. Replace the previous KL135_BULBS definition with an entry using the bulb's actual Device Info MAC. This lookup uses the S3's own DHCP leases. Avoid overlapping the home network with the default 192.168.4.0/24 hotspot subnet.

```cpp
#define DESK_AP_NAME "DeskMonitor"
// Define DESK_AP_PASSWORD here with your private password.
#define KL135_BULBS {"Desk","ap","02:00:00:00:00:51"}
```

Flash the S3 and use the normal Kasa setup process to join the test bulb to this SSID if the app allows it. No PC joins the hotspot. If setup needs internet or the bulb cannot stay connected, restore its home Wi-Fi in the app and use the reserved-IP method above. This mode is experimental and the demo's signal values are illustrative. Changing screens or using blackout does not turn off Wi-Fi or the lamps.

## QIDI Q2 status

Use [QIDI's local network guide](https://wiki.qidi3d.com/en/Q2/wifi) and the actual [Moonraker status endpoint](https://moonraker.readthedocs.io/en/latest/external_api/printer/#query-printer-object-status) for this printer. Add `#define QIDI_URL "http://192.168.1.50:7125"` to `secrets.h` with your own trusted LAN origin, including its actual port and no trailing slash. The example port can differ from the Fluidd web UI. The client expects a readable HTTP endpoint on your LAN. It does not change printer permissions or handle authenticated endpoints.

Every ten seconds the S3 reads the job name, state, completion, nozzle and bed temperatures. Remaining time is a rough projection from elapsed print time and progress after 2%. K0 refreshes. This page cannot start, pause or stop a print. Find planner strips under **Week → Print**.

## Windows music

Use Python 3.12 on the laptop. Close Arduino Serial Monitor before the companion takes the port. In PowerShell, from the repository root, run the first three commands once. Keep your existing local configuration on later launches.

```powershell
py -3.12 -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r tools\bridge\requirements.txt
Copy-Item tools\bridge\bridge.example.json tools\bridge\bridge.json
```

Edit the ignored `bridge.json`. Replace COM7 with the native USB CDC port in Device Manager. Keep the empty lights list for standalone control. Start the companion with the following command.

```powershell
.\.venv\Scripts\python.exe tools\bridge\bridge.py
```

Start a player that exposes a Windows media session. On **Now Playing**, press K0 to lock. Turn to adjust the default Windows output volume by two percentage points per detent. One press toggles play/pause, two skip to the next track. K0 exits. Some players ignore unsupported controls. The animation indicates play state and does not capture audio. The current track and artist go only over USB. Stop the helper with Ctrl+C before reflashing.

### Optional fallback for other bulbs

Only if direct control is unconfigured, the companion can also manage up to four compatible bulbs via [python-kasa](https://python-kasa.readthedocs.io/en/stable/). This fallback **requires an awake computer**. Set `lights` to a list of objects such as `[{"name":"Desk","host":"192.168.1.51"}]` in the ignored JSON. Use your own devices only. If a model requires authentication, use local KASA_USERNAME and KASA_PASSWORD environment variables. Keep those out of source control. The companion uses the explicitly listed local addresses.

## Desktop checks

From the project root on Linux, run the following commands. The portable C++ checks do not replace the Arduino build or real device tests.

```sh
node --test backend/test/*.test.js
python3 -m unittest discover -s tools/bridge
g++ -std=c++17 -I firmware/DeskMonitor tools/host/check_desk.cpp firmware/DeskMonitor/timeutil.cpp -o /tmp/desk-controls && /tmp/desk-controls
g++ -std=c++17 -I firmware/DeskMonitor tools/host/check_kl135.cpp -o /tmp/desk-lamps && /tmp/desk-lamps
g++ -std=c++17 -I firmware/DeskMonitor tools/host/check_edition.cpp firmware/DeskMonitor/art.cpp -o /tmp/desk-art && /tmp/desk-art
node tools/interactive/build.mjs
```
