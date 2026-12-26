# PLC Sim ESP32 Bridge — Desktop client

User documentation (quick start, WiFi setup, build, safety) lives in the project
root: see [../README.md](../README.md).

## What is in this folder

| Path | Purpose |
|------|---------|
| `main.py` | Serves `index.html` over localhost and opens it in pywebview |
| `index.html` | Browser UI: ladder editor, simulation, help and firmware guides |
| `assets/itronics-official.png` | Full logo: last page of the installer |
| `assets/itronics-icon.png` | The iT symbol on the PLC chip: browser tab, app, shortcuts and installer |
| `PLC_Sim_ESP32_Bridge.exe` | The built app (created by `build.bat`, not committed) |
| `files/installer.iss` | Inno Setup script for `PLC-Sim-Setup.exe`; holds the app version |
| `files/make_icon.py` | Makes the `.ico` and installer pictures from the logo during the build |
| `files/build.spec` | PyInstaller single-file build config |
| `files/requirements.txt` | Python dependencies (used by `build.bat` and source mode) |

## Run from source

From the **project root**:

```bat
pip install -r client\files\requirements.txt
python client\main.py
```

## Build the app and installer

From the **project root**: `build.bat`. It writes the installer,
`PLC-Sim-Setup.exe`, to the project root. The exe is written to this folder and loads the `index.html` and `assets/`
beside it, so UI edits show up without a rebuild.
