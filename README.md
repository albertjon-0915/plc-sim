# PLC Sim ESP32 Bridge

A desktop app + ESP32 firmware that lets you write and run ladder logic in a browser, with real I/O on the PLC hardware.

---

## Quick Start

### 1. Upload Firmware

Upload `src/main.ino` (or `src/PickettPLC_ESP32_Bridge.ino`) to your ESP32 using [Arduino IDE](https://www.arduino.cc/en/software).

### 2. Configure WiFi

Connect your phone/computer to the ESP32's setup AP: **`PLC-SIM-Setup`**. Open a browser and go to `192.168.4.1` to configure your network credentials.

### 3. Build & Run the Desktop App

**Option A — Build a standalone .exe (recommended):**

```bat
build.bat
```

This creates `dist\PLC_Sim_ESP32_Bridge\PLC_Sim_ESP32_Bridge.exe`. Double-click to run.

**Option B — Run from source:**

```bash
python client\main.py
```

Requires: Python 3.10+, [Edge WebView2 Runtime](https://developer.microsoft.com/en-us/microsoft-edge/webview2/).

---

## How It Works

1. ESP32 firmware connects to your WiFi and starts a WebSocket server (port 81)
2. The desktop app opens a browser window with the ladder logic editor
3. Click **Connect** → enter the ESP32 IP → write ladder logic
4. Press **RUN** → real outputs switch on/off on the ESP32

---

## Files

| Path | Purpose |
|------|---------|
| `build.bat` | One-click build script (creates .exe) |
| `client/main.py` | Desktop app (Python + WebView) |
| `client/index.html` | Browser UI (ladder editor + simulation) |
| `client/files/build.spec` | PyInstaller build config |
| `client/files/requirements.txt` | Python dependencies |
| `client/assets/` | Images (logo) |
| `src/main.ino` | ESP32 firmware |

---

## Supported Boards

- **ESP32** (DevKit, WROOM-32) — 8 inputs, 8 outputs
- **ESP32-C3** (SuperMini) — 4 inputs, 8 outputs
- **ESP32-S3** (DevKitC-1) — 8 inputs, 8 outputs

---

## Safety Warning

⚠️ **Training use only.** Outputs switch OFF if the browser disconnects for 1.5 s. Never use for safety functions or E-stops.
