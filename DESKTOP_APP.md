# PickettPLC ESP32 I/O Bridge — Desktop App 🖥️

A **standalone Windows application** for connecting your ESP32 board to the PickettPLC ladder logic simulator.  
No terminal. No Node.js. No browser setup. Just double-click and go.

---

## Quick Start

### Option A: Run Directly (Python installed)
```bash
pip install webview
python app/main.py
```

### Option B: Build Standalone .EXE
```bash
build.bat
```
Then run: `dist\PickettPLC_ESP32_Bridge.exe`

The `.exe` is self-contained (~16 MB). You can copy it to any computer and run it there without installing anything.

---

## What It Does

When you open the app:

1. ✅ A local web server starts automatically in the background
2. ✅ A desktop window opens with the PickettPLC interface embedded
3. ✅ The last-used ESP32 IP is saved between sessions
4. ✅ Press Ctrl+C or close the window to stop

No console windows. No command prompts. Just a normal Windows application.

---

## Using With Your ESP32

1. Upload firmware from `src/PickettPLC_ESP32_Bridge.ino`
2. Power on ESP32 → configure Wi-Fi via captive portal (`http://192.168.4.1`)
3. Open the desktop app (`.exe`)
4. Enter the ESP32's IP address → press ⚡ CONNECT

That's it. Your ladder program now controls real hardware.

---

## Building the .EXE (Optional)

Requires Python 3.8+ installed.

```bash
pip install pyinstaller webview
pyinstaller app\build.spec
```

Output: `dist/PickettPLC_ESP32_Bridge.exe`

You can distribute this single file to anyone who wants to use the app — they just need Windows with WebView2 (included in modern Windows 10/11).

---

## How It Works

```
┌─────────────────────────────────────┐
│  PickettPLC ESP32 Bridge Desktop    │
│                                     │
│  ┌─── Web Server (port 8080) ───┐  │
│  │ index.html + assets/          │  │
│  └──────────────────────────────┘  │
│              ▲                     │
│              │ HTTP                 │
│  ┌──────────────────────────────┐  │
│  │  Embedded Browser Window     │  │
│  │  (Chromium / WebView2)       │  │
│  │                              │  │
│  │   ESP32 BAR                  │  │
│  │   [WI-FI] [IP: __________]   │  │
│  │   [⚡ CONNECT]               │  │
│  │                              │  │
│  │   LADDER LOGIC EDITOR        │  │
│  │   ┌─────────┬─────────┐     │  │
│  │   │ NO NC   │ Coil    │     │  │
│  │   └─────────┴─────────┘     │  │
│  └──────────────────────────────┘  │
│              ▲                     │
│              │ WebSocket (:81)      │
│  ┌──────────────────────────────┐  │
│  │  ESP32 Board                 │  │
│  │  (your physical hardware)    │  │
│  └──────────────────────────────┘  │
└─────────────────────────────────────┘
```

---

## Safety Warning

This is a training and education tool only. Do NOT control mains voltage, heavy machinery, or safety-critical functions. Real emergency stops must be hardwired through certified safety controllers.

---

MIT © 2026 PICKETTECH
