# -*- mode: python ; coding: utf-8 -*-
"""
PyInstaller spec for PickettPLC ESP32 Bridge Desktop App
Build with: pyinstaller app\build.spec  (from project root)
Output: dist/PickettPLC_ESP32_Bridge/
"""

import os

block_cipher = None

# When running from project root:
#   pyinstaller app\build.spec
# os.getcwd() = project root (e.g., C:\...\PickettPLC_ESP32_Bridge)
project_root = os.getcwd()

index_html = os.path.join(project_root, 'index.html')
assets_src = os.path.join(project_root, 'client', '_files', 'assets')

a = Analysis(
    ['main.py'],
    pathex=[],
    binaries=[],
    datas=[
        (index_html, '.'),
        (assets_src, 'client/_files/assets'),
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
    name='PickettPLC_ESP32_Bridge',
    debug=False,
    bootloader_ignore_signals=False,
    strip=False,
    upx=True,
    console=True,
    icon=None,
)
