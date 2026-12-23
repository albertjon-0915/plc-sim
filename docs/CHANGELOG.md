# Changelog — PickettPLC ESP32 I/O Bridge

## v3.0 (2026-12-23)

### Removed
- USB / Serial bridge mode entirely — firmware is WiFi-only now
- Hardcoded `WIFI_SSID` / `WIFI_PASSWORD` in sketch

### Added
- **WiFiManager** captive portal for on-the-fly WiFi configuration
  - Auto-detects saved networks at boot
  - Creates AP `PickettPLC-Setup` for initial setup or reconfiguration
  - Phone/browser accessible at `http://192.168.4.1`
- **Static IP support** — toggle `USE_STATIC_IP` to enable fixed addressing
- **DNS / hostname resolution** — set `DOMAIN_NAME` to access by name (`plc.local`, etc.)
- **Factory reset button** — hold GPIO 0 (BOOT) for 5 s during boot to erase WiFi config
- Configurable captive portal timeout (`WM_TIMEOUT_S`)
- Minimum signal quality filter for WiFiManager
- Board autodetection prints on startup (ESP32 / ESP32-C3 / ESP32-S3)

### Changed
- WebSocket port configurable via `WS_PORT` constant (default 81)
- Pin maps remain per-board variant (C3 / S3 / Classic) unchanged from v2.2

---

## v2.2 (2026-09-28)

### Fixed
- ESP32-C3 boot loop caused by flash-ping pin conflicts

### Added
- Automatic pin map selection per board type
- `-1` pin entries for unused addresses
- Board name in hello message

---

## v2.1 (2026-??-??)

### Initial release
- USB serial bridge between PickettPLC and ESP32 I/O
- Optional WiFi/WebSockets mode with hardcoded credentials
