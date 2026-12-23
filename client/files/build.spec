# -*- mode: python ; coding: utf-8 -*-
"""
PyInstaller spec for PLC Sim ESP32 Bridge Desktop App
Build with: pyinstaller client/files/build.spec  (from project root)
Output: dist/PLC Sim_ESP32_Bridge/
"""

import os
import sys

block_cipher = None

# Calculate project root from spec file location
spec_file_path = sys.argv[0] if sys.argv[0] else 'build.spec'
spec_file_dir = os.path.dirname(os.path.abspath(spec_file_path))
project_root = os.path.dirname(os.path.dirname(spec_file_dir))

# Use absolute paths to avoid any path resolution issues
main_py = os.path.join(project_root, 'client', 'main.py')
index_html = os.path.join(project_root, 'client', 'index.html')
assets_dir = os.path.join(project_root, 'client', 'assets')

# Use underscore instead of space in name to avoid folder issues
exe_name = 'PLC_Sim_ESP32_Bridge'

a = Analysis(
    [main_py],
    pathex=[os.path.join(project_root, 'client')],
    binaries=[],
    datas=[
        (index_html, '.'),
        (assets_dir, 'assets'),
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
    name=exe_name,
    debug=False,
    bootloader_ignore_signals=False,
    strip=False,
    upx=True,
    console=True,
    icon=None,
)
