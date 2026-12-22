// Copy this file to secrets.h (same folder) and fill it in.
// secrets.h is in .gitignore so it never reaches GitHub.
#pragma once

#define WIFI_SSID "your-wifi-name"
#define WIFI_PASS "your-wifi-password"

// From Apps Script: Deploy > Manage deployments > Web app URL (ends in /exec).
#define BACKEND_URL "https://script.google.com/macros/s/XXXXXXXX/exec"
// The SECRET_KEY script property you set in Apps Script.
#define BACKEND_KEY "paste-the-same-long-random-string"

// Password for over-the-air updates from the Arduino IDE.
#define OTA_PASSWORD "choose-an-ota-password"

// Optional. Use your Q2's trusted LAN Moonraker origin without a trailing slash.
// #define QIDI_URL "http://192.168.1.50:7125"

// Optional private hotspot. No internet routing. Provide both in secrets.h.
// #define DESK_AP_NAME "DeskMonitor"
// #define DESK_AP_PASSWORD ""

// Direct KL135 control. Copy ONE of these definitions into your local secrets.h.
// Replace example addresses and names. Keep USB lights disabled in bridge.json.
// Existing network, with an address reservation for each bulb.
// #define KL135_BULBS {"Desk","192.168.1.51",""}, {"Bedside","192.168.1.52",""}
// Optional hotspot above. Identify the bulb by its Device Info MAC.
// #define KL135_BULBS {"Desk","ap","02:00:00:00:00:51"}
