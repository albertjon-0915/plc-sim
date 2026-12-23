# -*- mode: python ; coding: utf-8 -*-
"""
PyInstaller spec for PLC Sim ESP32 Bridge Desktop App
Build with: pyinstaller client/files/build.spec  (from project root)
Output: dist/PLC_Sim_ESP32_Bridge/PLC_Sim_ESP32_Bridge.exe
"""

import os
import sys

block_cipher = None

# Get the spec file path from sys.argv[0]
spec_file = sys.argv[0] if sys.argv[0] else 'build.spec'
spec_file_dir = os.path.dirname(os.path.abspath(spec_file))

# spec_file_dir = client/files
# Go up 2 levels: client/files -> client -> project_root
project_root = os.path.dirname(os.path.dirname(spec_file_dir))

main_py = os.path.join(project_root, 'client', 'main.py')
index_html = os.path.join(project_root, 'client', 'index.html')
assets_dir = os.path.join(project_root, 'client', 'assets')

a = Analysis(
    [main_py],
    pathex=[os.path.join(project_root, 'client')],
    binaries=[],
    datas=[
        (index_html, '.'),  # Put index.html in the same folder as exe
        (assets_dir, 'assets'),  # Put assets folder in the same folder
    ],
    hiddenimports=['webview'],
    hookspath=[],
    runtime_hooks=[],
    excludes=[],
    win_no_prefer_redirects=False,
    win_private_assemblies=False,
    cipher=block_cipher,
)

pyz = PYZ(a.pure, a.zipped_data)

exe = EXE(
    pyz,
    a.scripts,
    a.binaries,
    a.zipfiles,
    a.datas,
    [],
    name='PLC_Sim_ESP32_Bridge',
    debug=False,
    bootloader_ignore_signals=False,
    strip=False,
    upx=True,
    console=True,
    icon=None,
)
