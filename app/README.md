# PickettPLC ESP32 Bridge — Desktop App

A standalone Windows application for the PickettPLC ladder logic simulator.  
No terminal needed. No Node.js. Just double-click and go.

---

## Option 1: Run Directly (Development)

```bash
pip install -r app/requirements.txt
python app/main.py
```

---

## Option 2: Build Standalone .EXE

### Prerequisites
- **Python 3.8+** installed
- **PyInstaller** available (installed automatically by build.bat)

### One-Click Build
```bash
build.bat
```

Or manually:
```bash
pip install pyinstaller
pyinstaller app\build.spec
```

### Output
```
dist/PickettPLC_ESP32_Bridge/
├── PickettPLC_ESP32_Bridge.exe      ← Double-click this!
└── client/_files/assets/*           ← All resources bundled
```

---

## Running the .EXE

After building:

1. Navigate to `dist/PickettPLC_ESP32_Bridge/`
2. Double-click `PickettPLC_ESP32_Bridge.exe`
3. A window opens with the full PickettPLC UI embedded
4. That's it — no console, no commands, no dependencies

### Features of the Desktop Version
- ✅ Real native window (not a browser tab)
- ✅ Auto-starts web server in background
- ✅ Embedded Chromium engine (same rendering as Chrome)
- ✅ Cross-platform (Windows, macOS, Linux)
- ✅ No installation required (single folder, portable)
- ✅ Network accessible (other devices on same WiFi can connect too)

---

## Using It With Your ESP32

Same process as before:

1. Upload firmware to ESP32 (from `src/`)
2. Power on ESP32 → configure Wi-Fi via captive portal
3. Open the `.exe` file
4. Enter the ESP32's IP address
5. Press ⚡ CONNECT

The last-used IP is saved automatically — next time you open the app, the field will already be filled in.

---

## Troubleshooting

| Problem | Solution |
|---------|----------|
| "WebView2 not found" | Install Edge WebView2 Runtime or run Windows Update |
| Window appears blank | Check firewall allows localhost connections |
| Can't reach ESP32 | Verify both devices are on the same network |
| Build fails | Make sure Python is in your PATH and pip packages installed |
