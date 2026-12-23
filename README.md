# PickettPLC ESP32 I/O Bridge (Wi-Fi Only)

## Quick Start — Run Everything With One Command

```powershell
# Open PowerShell in this folder, then:
node scripts/wrapper.js
```

That's it. A local web server starts, your browser opens automatically, and you're ready to connect your ESP32 board over Wi-Fi.

To stop: press **Ctrl+C** or close the terminal window.

---

## What You Need

| Item | Details |
|------|---------|
| **ESP32 Board** | DevKit (WROOM-32), C3 SuperMini, or S3 DevKit |
| **Power Supply** | USB 5V ≥1A or any 5V source |
| **Computer** | Windows, Mac, or Linux (same Wi-Fi network as ESP32) |

---

## Firmware Upload

1. Install the Arduino IDE from [arduino.cc/en/software](https://www.arduino.cc/en/software)
2. Add ESP32 boards support: *File → Preferences → Additional Boards Manager URLs*:
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
3. Install libraries via Sketch → Include Library → Manage Libraries:
   - **WiFiManager** by Tom Igoe
   - **WebSockets** by Markus Sattler
4. Open `src/PickettPLC_ESP32_Bridge.ino`
5. Select your board (*Tools → Board*)
6. Upload with **Upload** button
7. Close Arduino IDE

### Supported Boards

| Board | Tools → Board Selection | Inputs | Outputs |
|-------|------------------------|--------|---------|
| Classic ESP32 DevKit | ESP32 Dev Module | 8 | 8 |
| ESP32-C3 SuperMini | ESP32C3 Dev Module | 4 | 8 |
| ESP32-S3 DevKit | ESP32-S3 Dev Module | 8 | 8 |

---

## Configure Your ESP32's Wi-Fi

After uploading firmware:

1. Power on the ESP32
2. Scan for Wi-Fi — you'll see **`PickettPLC-Setup`**
3. Connect to that network
4. Browser auto-opens captive portal at `http://192.168.4.1`
5. Enter your home router's SSID and password → Save
6. ESP32 reboots, prints its IP address

> **To change Wi-Fi later:** Hold BOOT button for 5 seconds during boot to reset configuration.

---

## Connecting to the Simulator

1. Run `node scripts/wrapper.js` (or pick a port: `node scripts/wrapper.js 3000`)
2. Browser opens to `http://localhost:PORT`
3. In the ESP32 bar: choose **WI-FI**, enter your ESP32's IP, port **81**
4. Press **⚡ CONNECT**

You can also access the page from any device on the same network using your computer's local IP address instead of `localhost`.

---

## Configuration

Edit constants at the top of `src/PickettPLC_ESP32_Bridge.ino`:

| Constant | Default | Purpose |
|----------|---------|---------|
| `USE_STATIC_IP` | `1` | `1` = static IP, `0` = DHCP |
| `STATIC_IP` | `192.168.1.100` | Fixed IP address |
| `STATIC_GW` | `192.168.1.1` | Gateway |
| `STATIC_SUBNET` | `255.255.255.0` | Subnet mask |
| `DOMAIN_NAME` | `""` | Hostname for DNS (`"plc.local"`, etc.) |
| `WS_PORT` | `81` | WebSocket port |

---

## Pin Map

| Address | Classic ESP32 | ESP32-C3 | ESP32-S3 |
|---------|--------------|----------|----------|
| I0.0–I0.3 | GPIO 13–26 | GPIO 9,2,20,21 | GPIO 4–7 |
| I0.4–I0.7 | GPIO 25,33,32,4 | — | GPIO 15–18 |
| Q0.0–Q0.7 | GPIO 23–15 | GPIO 0–10 | GPIO 8–21 |

Q0.0 mirrors the on-board LED on classic ESP32 boards.

### Wiring
- **Input buttons:** pin → GND (internal pull-up enabled; pressed = 1)
- **LEDs:** pin → 330Ω → LED (+) → GND
- **Relays:** use relay MODULE with driver. Never drive bare coil.
- ⚠️ All pins are 3.3V only. Use optocouplers for industrial voltages.

---

## Protocol

Single-line JSON objects per WebSocket frame on port 81:

| Direction | Message | Frequency |
|-----------|---------|-----------|
| Browser → ESP32 | `{"hello":1}` | Handshake |
| Browser → ESP32 | `{"outputs":{"Q0.0":1,...}}` | Every 100ms |
| ESP32 → Browser | `{"inputs":{"I0.0":0,...}}` | Every 50ms |
| ESP32 → Browser | `{"log":"..."}` | Status messages |

**Safety timeout:** outputs OFF after 1.5s without communication.

---

## Troubleshooting

| Problem | Fix |
|---------|-----|
| Can't find `PickettPLC-Setup` AP | Check power supply (needs ≥1A); try different cable |
| CAPTIVE PORTAL doesn't open | Manually navigate to `http://192.168.4.1` |
| Can't save WiFi settings | Make sure you're connected to `PickettPLC-Setup`, not your router |
| ESP32 IP not reachable | Verify both devices on same subnet; check firewall |
| Outputs flicker off | Keep browser tab visible; safety timeout triggered |
| Static IP fails | Ensure no other device uses the same IP; verify subnet mask matches router |

---

## Directory Structure

```
├── src/PickettPLC_ESP32_Bridge.ino   ← Firmware sketch
├── index.html                         ← Client simulator page (USB stripped)
├── client/_files/assets/*             ← CSS, JS, images for simulator
├── scripts/
│   ├── wrapper.js                     ← Local HTTP server (start here)
│   ├── fix-html.cjs                   ← Build tool for HTML modifications
│   └── strip-usb.cjs                  ← Remove USB code from original page
├── platformio.ini                     ← PlatformIO build config
├── LICENSE                            ← MIT License
├── README.md                          ← This file
└── .opencode/
    ├── rules/plc-bridge.mdc           ← Project development rules
    └── skills/plc-bridge.mdc          ← AI-assisted dev skill
```

---

## Safety Warning

This is a training and education tool only. Do NOT control mains voltage, heavy machinery, or safety-critical functions. Real E-stops must be hardwired through certified safety controllers.

---

MIT © 2026 PICKETTECH · Based on [pickettplc-esp32-bridge](https://github.com/Pickettechdev-ai/pickettplc-esp32-bridge) v2.2, refactored to WiFi-only with WiFiManager.
