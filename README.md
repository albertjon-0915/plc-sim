# PLC Sim ESP32 Bridge

A desktop app + ESP32 firmware that lets you write and run ladder logic in a browser, with real I/O on PLC hardware over Wi-Fi.

---

## Quick Start

### 1. Upload Firmware

Open `src/main/main.ino` (the sketch folder `src/main/`) in [Arduino IDE](https://www.arduino.cc/en/software) and upload it to your ESP32.

Install these libraries with the Library Manager first:

- **WebSockets** by Markus Sattler
- **WiFiManager** by tzapu

This is the only firmware sketch in the repo. Nothing else needs editing: it picks the right pin map from **Tools → Board**, and the Serial Monitor (115200 baud) prints the board's IP after it connects.

### 2. Configure WiFi

1. Power on the ESP32 without a wired connection.
2. Connect your phone/computer to the setup AP: **`PLC-SIM-Setup`**.
3. The captive portal opens (or browse to `192.168.4.1`); enter your network credentials and save.

The board uses `192.168.1.100` if your router works in the `192.168.1.x` range. On any other network, such as a phone hotspot, it keeps the address the router gives it: read it in the Serial Monitor (115200 baud) and enter that in the app. To force DHCP, set `USE_STATIC_IP` to `0`.

To change the WiFi later, disconnect PLC Sim, then hold the BOOT button on the running board for 5 s.

### 3. Install & Run the Desktop App

**Students — use the installer:**

1. Get `PLC-Sim-Setup.exe` from your instructor and double-click it.
2. If Windows shows "Windows protected your PC", click **More info → Run anyway**. This appears because the installer is not code-signed.
3. Follow the steps, then open **PLC Sim** from the desktop or Start Menu.

Needs 64-bit Windows 10 or 11. Python and admin rights are not required. If WebView2 is missing, the installer downloads it from Microsoft. To uninstall, use **Windows Settings → Apps**.

**Instructors — build the installer:** run `build.bat`, then share the `PLC-Sim-Setup.exe` it creates. Needs Python 3.10+ and [Inno Setup 6](https://jrsoftware.org/isdl.php) (the script offers to install it).

- **Change the logo:** replace `client/assets/itronics-icon.png` (square, 256×256 or larger looks best) and run `build.bat`.
- **Release a new version:** increase `AppVersion` in `client/files/installer.iss` and run `build.bat`. Installing it upgrades the old version.

**Developers — run from source (from the project root):**

```bat
pip install -r client\files\requirements.txt
python client\main.py
```

Requires: Python 3.10+, [Edge WebView2 Runtime](https://developer.microsoft.com/en-us/microsoft-edge/webview2/).

---

## How It Works

1. ESP32 firmware connects to your WiFi and starts a WebSocket server (port 81)
2. The desktop app serves `client/index.html` over `127.0.0.1:8080` and opens it in a WebView2 window
3. Click **Connect** → enter the ESP32 IP → write ladder logic
4. Press **Run** → real outputs switch on/off on the ESP32

Programs are stored for each Windows user in `%LOCALAPPDATA%\PLC Sim Data`. Upgrading or uninstalling keeps them.

The desktop app is offline: it makes no requests to external sites, and its local server is reachable only from this computer.

---

## GitHub Pages (optional)

`.github/workflows/pages.yml` publishes `client/index.html` and its favicon. A normal push to `main` does not change the website. To deploy, change the version in `.github/pages-version.txt` and push, or open **Actions → Deploy client to GitHub Pages → Run workflow**. Enable **Settings → Pages → Source: GitHub Actions** once. The hosted page is the same app — ladder editor, simulation and I/O table all run in the browser.

Real ESP32 I/O from an `https://` page depends on the browser:

- **Chrome / Edge (recent versions):** works with no firmware changes. Enter the ESP32's numeric IP, press **Connect**, and approve the browser's **Local Network Access** prompt for the site. These browsers exempt `ws://<private-ip>:81` from mixed-content blocking once that permission is granted.
- **Firefox / Safari:** they still block `ws://` from HTTPS. Use the desktop app (served over `http://127.0.0.1:8080`), or a per-site/global insecure-content override in browser settings (not recommended).
- For a fully supported hosted setup, the firmware would need `wss://` (TLS) or a TLS-terminating relay — a much bigger change.

⚠️ Granting Local Network Access lets that site reach devices on your LAN, and the firmware has no authentication. Training use only; keep the desktop app for anything that matters.

---

## Files

| Path | Purpose |
|------|---------|
| `build.bat` | Builds the app and the installer (`PLC-Sim-Setup.exe`) |
| `.github/workflows/pages.yml` | Optional GitHub Pages deploy of the browser UI |
| `client/main.py` | Desktop app (Python + pywebview) |
| `client/index.html` | Browser UI (ladder editor + simulation) |
| `client/assets/` | Logo used for the favicon, app and installer (PNG) |
| `docs/logo/` | iTronics logo files (SVG icon, full logo for light and dark backgrounds) |
| `client/files/installer.iss` | Installer script (Inno Setup) |
| `client/files/make_icon.py` | Converts the icon during the build |
| `client/files/build.spec` | PyInstaller build config |
| `client/files/requirements.txt` | Python dependencies |
| `src/main/main.ino` | ESP32 firmware (Arduino sketch folder) |
| `docs/CHANGELOG.md` | Firmware version history |

`venv/`, `build/`, `*.exe` and build-script output are gitignored.

To check firmware changes without hardware:

```bat
arduino-cli compile --fqbn esp32:esp32:esp32 src/main
```

---

## Supported Boards

- **ESP32** (DevKit, WROOM-32) — 8 inputs, 8 outputs
- **ESP32-C3** (SuperMini) — 4 inputs, 8 outputs
- **ESP32-S3** (DevKitC-1) — 8 inputs, 8 outputs

---

## Safety Warning

⚠️ **Training use only.** Outputs switch OFF if the browser stops sending updates for 1.5 s. Never use for safety functions or E-stops.
