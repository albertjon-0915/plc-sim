# Changelog — PLC Sim ESP32 Bridge

## v3.6 (2026-12-30)

### Changed
- **ESP32-C3: 3 inputs and 8 outputs.** Q0.6 is back on GPIO 7. The inputs are now
  I0.0 on GPIO 10, I0.1 on GPIO 20 and I0.2 on GPIO 21; I0.3 is gone. BOOT still
  switches I0.0 too. Take a button off GPIO 7 before uploading: that pin is an
  output again, and 3.3 V on it can damage the board

---

## v3.5 (2026-12-30)

### Changed
- **ESP32-C3: I0.0 moved from GPIO 9 to GPIO 7**, so all four inputs take a button
  to 3.3 V. GPIO 9 is the BOOT button and is held at 3.3 V by the board. BOOT still
  switches I0.0 too, for a test without wires
- **ESP32-C3: Q0.6 is gone**, because it was on GPIO 7. Seven outputs are left.
  Upload this version before wiring a button to GPIO 7: with older firmware that
  pin is an output, and 3.3 V on it can damage the board

---

## v3.4 (2026-12-30)

### Changed
- **ESP32-C3: I0.1 moved from GPIO 2 to GPIO 10, and Q0.7 from GPIO 10 to GPIO 2.**
  Some C3 boards hold GPIO 2 at 3.3 V with a resistor, so I0.1 was always on.
  Upload this version before wiring a button to GPIO 10: with older firmware that
  pin is an output, and 3.3 V on it can damage the board. Q0.7 can be on for a
  moment while the board starts

---

## v3.3 (2026-12-30)

### Changed
- **Inputs now turn on with 3.3 V instead of GND.** Move the buttons from GND to
  3.3 V, or set `INPUT_ON_3V3` to 0 to keep the old wiring. The BOOT button still
  switches to GND, because it is wired that way on the board

### Fixed
- After a second page connected and closed again, the board ignored the first page
  until it was reconnected by hand. The board now goes back to a page that is still
  connected as soon as the newest one is gone or silent for 1.5 s. Still only one
  page at a time drives the outputs

---

## v3.2 (2026-12-30)

### Fixed
- **ESP32-C3 never read I0.2 and I0.3 (GPIO 20 and 21)** when uploaded with
  "USB CDC On Boot" disabled, the default setting. They now work with either
  setting: debug text always goes over the USB cable, so the pins stay free

### Added
- The Serial Monitor prints every input that changes, such as `I0.1 (GPIO 2) = 1`,
  to check the wiring without PLC Sim

---

## v3.1 (2026-12-26)

### Fixed
- **ESP32-C3 erased its WiFi and restarted on every boot.** The reset button was
  GPIO 0 on all boards, but on the C3 GPIO 0 is output Q0.0: switched off, it
  reads LOW, like a held button. The C3 now uses its real BOOT button, GPIO 9
- Board unreachable on networks other than `192.168.1.x`: the static IP is now
  used only if the router works in that range, otherwise DHCP is kept
- ESP32-C3 WiFi transmit power lowered, as in the v2.2 sketch, to prevent brownouts
- Two connected apps could drive the outputs at once; only the newest one does now

### Changed
- WiFi reset: hold BOOT for 5 s while the board runs and PLC Sim is disconnected.
  Holding it at power-on starts the chip's upload mode instead of the sketch
- The Serial Monitor repeats the IP address until PLC Sim connects
- The setup portal stays open while a phone is connected to it

---

## v3.0 (2026-12-23)

### Removed
- USB / Serial bridge mode entirely — firmware is WiFi-only now
- Hardcoded `WIFI_SSID` / `WIFI_PASSWORD` in sketch
- Broken DNS/hostname lookup (`DOMAIN_NAME`): `WiFi.hostByName()` is a DNS
  lookup, not a way to set a hostname, and mDNS is out of scope

### Added
- **WiFiManager** captive portal for on-the-fly WiFi configuration
  - Auto-detects saved networks at boot
  - Creates AP `PLC-SIM-Setup` for initial setup or reconfiguration
  - Phone/browser accessible at `http://192.168.4.1`
- **Static IP support** — toggle `USE_STATIC_IP` to enable fixed addressing
- **Factory reset button** — hold GPIO 0 (BOOT) for 5 s during boot to erase WiFi config
- Configurable captive portal timeout (`WM_TIMEOUT_S`)
- Minimum signal quality filter for WiFiManager
- Serial Monitor output (115200 baud): board, firmware version and IP after connecting

### Changed
- WebSocket port configurable via `WS_PORT` constant (default 81)
- Pin maps remain per-board variant (C3 / S3 / Classic) unchanged from v2.2
- One canonical sketch: `src/main/main.ino` (Arduino sketch-folder layout)

### Fixed
- Sketch did not compile with ESP32 core 4.0.0 / WiFiManager 2.0.17 / WebSockets 2.7.2:
  malformed JSON key in `inputsJson()`, `sendTXT` needing a mutable `String`,
  and four WiFiManager callbacks that do not exist in that version
- `ws.loop()` was missing from `loop()`, so the WebSocket server never accepted
  connections or fired events (handshake, outputs, disconnect-off were inert)
- Factory-reset button logic was inverted: an untouched button wiped WiFi
  settings and rebooted on every power-on
- Dead globals and callbacks, magic `8` (now `NUM_IO`), stale comments

---

## v2.2 (2026-09-28)

### Fixed
- ESP32-C3 boot loop caused by flash-pin conflicts

### Added
- Automatic pin map selection per board type
- `-1` pin entries for unused addresses
- Board name in hello message

---

## v2.1 (2026-??-??)

### Initial release
- USB serial bridge between PLC Sim and ESP32 I/O
- Optional WiFi/WebSockets mode with hardcoded credentials
