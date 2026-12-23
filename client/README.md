# PLC Sim ESP32 Bridge - Desktop App

## Quick Start (Build & Run)

### Option 1: Build Standalone .exe (Recommended)

1. **Install Python** from https://python.org (check "Add to PATH")
2. **Double-click** `build.bat` in the project root (next to `src/`)
3. Wait for build to complete (~2-5 minutes)
4. Run `dist\PLC Sim_ESP32_Bridge\PLC Sim_ESP32_Bridge.exe`

### Option 2: Run from Source (Development)

```bash
pip install -r files/requirements.txt
python main.py
```

---

## How It Works

1. **Upload firmware** to ESP32 using Arduino IDE (`src/main.ino`)
2. **Configure WiFi** on the ESP32 (connect to "PLC-SIM-Setup" AP)
3. **Run desktop app** (either .exe or `python main.py`)
4. **Enter ESP32 IP** in the app → Click "Connect"
5. **Write ladder logic** in the browser → Real outputs on ESP32

---

## Files

| File | Purpose |
|------|---------|
| `main.py` | Desktop app (Python + WebView) |
| `index.html` | Browser UI (ladder editor + simulation) |
| `css2` | Stylesheet |
| `js` | JavaScript (Google Analytics) |
| `assets/` | Images (logo) |
| `files/requirements.txt` | Python dependencies |
| `files/build.spec` | PyInstaller build config |
| `build.bat` | Build script (in project root, next to `src/`) |
| `src/main.ino` | ESP32 firmware |

---

## Troubleshooting

**"WebView2 not found"** → Install Edge WebView2 Runtime from Microsoft

**ESP32 won't connect** → Check IP address and port (default: 81)

**WiFi setup failed** → Hold BOOT button (GPIO 0) for 5s at power-on

---

## Board Support

- ESP32 (DevKit, WROOM-32) — 8 inputs, 8 outputs
- ESP32-C3 (SuperMini) — 4 inputs, 8 outputs
- ESP32-S3 (DevKitC-1) — 8 inputs, 8 outputs

---

## Safety Warning

⚠️ **Training use only.** Outputs switch OFF if browser disconnects for 1.5s. Never use for safety functions or E-stops.
