# -*- mode: python ; coding: utf-8 -*-
"""PyInstaller spec for PLC Sim ESP32 Bridge (single-file build).

Run build.bat rather than calling PyInstaller directly: it makes the
icon first and passes --distpath client, so the exe lands next to the index.html and assets/ it uses.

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
    # Embedded as a fallback; get_base_dir() in main.py prefers the
    # index.html and assets/ next to the exe in client/.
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
    console=False,  # no terminal window; main.py shows errors in dialogs
    icon=os.path.join(project_root, "build", "icon.ico"),  # from make_icon.py
)
