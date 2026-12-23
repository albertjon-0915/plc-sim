# -*- mode: python ; coding: utf-8 -*-
"""PyInstaller spec for PLC Sim ESP32 Bridge (single-file build).

Build from the project root:  pyinstaller client/files/build.spec
PyInstaller writes dist/PLC_Sim_ESP32_Bridge.exe; build.bat then copies
index.html and assets/ next to that exe into dist/PLC_Sim_ESP32_Bridge/.

SPECPATH is injected by PyInstaller (absolute path of this spec's directory).
"""
import os

# client/files -> client -> project root
project_root = os.path.dirname(os.path.dirname(SPECPATH))
client_dir = os.path.join(project_root, "client")

a = Analysis(
    [os.path.join(client_dir, "main.py")],
    pathex=[client_dir],
    binaries=[],
    # Embedded as a fallback; build.bat also copies these files next to the
    # exe, and get_base_dir() in main.py prefers those external copies.
    datas=[
        (os.path.join(client_dir, "index.html"), "."),
        (os.path.join(client_dir, "assets"), "assets"),
    ],
    hiddenimports=[],
    hookspath=[],
    runtime_hooks=[],
    excludes=[],
)

pyz = PYZ(a.pure, a.zipped_data)

exe = EXE(
    pyz,
    a.scripts,
    a.binaries,
    a.zipfiles,
    a.datas,
    [],
    name="PLC_Sim_ESP32_Bridge",
    debug=False,
    bootloader_ignore_signals=False,
    strip=False,
    upx=True,
    console=True,   # error messages use input(); keep the console visible
    icon=None,
)
