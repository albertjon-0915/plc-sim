# PLC Sim ESP32 Bridge — Desktop client

User documentation (quick start, WiFi setup, build, safety) lives in the project
root: see [../README.md](../README.md).

## What is in this folder

| Path | Purpose |
|------|---------|
| `main.py` | Serves `index.html` over localhost and opens it in pywebview |
| `index.html` | Browser UI: ladder editor, simulation, help and firmware guides |
| `assets/pickettechlogo.png` | Local favicon used by `index.html` |
| `files/build.spec` | PyInstaller single-file build config |
| `files/requirements.txt` | Python dependencies (used by `build.bat` and source mode) |

## Run from source

From the **project root**:

```bat
pip install -r client\files\requirements.txt
python client\main.py
```

## Build the .exe

From the **project root**: `build.bat`. It copies `index.html` and `assets/`
next to the exe in `dist\PLC_Sim_ESP32_Bridge\`, because the app loads them
from its own folder at runtime.
