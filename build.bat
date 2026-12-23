@echo off
REM PickettPLC ESP32 Bridge — Build Installer (.EXE)
REM Requires: Python 3.8+, PyInstaller, webview packages installed
REM
REM Usage:
REM   build.bat                  (one-click build)
REM   pip install pyinstaller webview    (first time only)
REM   pyinstaller app\build.spec        (manual build)
REM
REM Output: dist/PickettPLC_ESP32_Bridge.exe (~16 MB)

title PickettPLC ESP32 Bridge — Build Tool

echo ================================================
echo   PickettPLC ESP32 Bridge — .EXE Builder
echo ================================================
echo.

REM --- Check Python ---
python --version >nul 2>&1
if errorlevel 1 (
    echo [FAIL] Python not found!
    echo Install from https://www.python.org/downloads/
    echo Make sure to check "Add Python to PATH" during install.
    pause
    exit /b 1
)
echo [OK] Python found

REM --- Check/install dependencies ---
echo [INFO] Checking dependencies...
pip show pyinstaller ^>nul 2^>^&1
if errorlevel 1 (
    echo [INFO] Installing PyInstaller...
    python -m pip install pyinstaller
) else (
    echo [OK] PyInstaller installed
)

pip show webview ^>nul 2^>^&1
if errorlevel 1 (
    echo [INFO] Installing webview...
    python -m pip install webview
) else (
    echo [OK] webview installed
)

echo.

REM --- Run PyInstaller ---
echo [INFO] Building PickettPLC_ESP32_Bridge.exe...
echo       This may take a few minutes on first run...
echo.
python -m PyInstaller app\build.spec --clean

if errorlevel 1 (
    echo.
    echo [FAIL] Build failed! Check errors above.
    pause
    exit /b 1
)

REM --- Verify output ---
if exist "dist\PickettPLC_ESP32_Bridge.exe" (
    set size=0
    for %%F in ("dist\PickettPLC_ESP32_Bridge.exe") do set size=%%~zF
    set /a mb=%size%/1048576
    
    echo.
    echo ================================================
    echo   BUILD COMPLETE!
    echo ================================================
    echo.
    echo   File:     dist\PickettPLC_ESP32_Bridge.exe
    echo   Size:     ~%mb% MB
    echo.
    echo   To use:
    echo     1. Double-click dist\PickettPLC_ESP32_Bridge.exe
    echo     2. Window opens automatically
    echo     3. Enter your ESP32 IP and press CONNECT
    echo.
    echo   No console needed. No terminal required.
    echo   Just a regular Windows application.
    echo.
) else (
    echo.
    echo [FAIL] Expected output not found at dist\
    pause
    exit /b 1
)

pause
