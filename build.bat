@echo off
cd /d "%~dp0"
echo ========================================
echo  PLC Sim ESP32 Bridge - Build Script
echo ========================================
echo.

REM Check if Python is installed
python --version >nul 2>&1
if %errorlevel% neq 0 (
    echo ERROR: Python not found!
    echo.
    echo Please install Python from: https://python.org
    echo Make sure to check "Add Python to PATH" during installation.
    pause
    exit /b 1
)

echo [1/4] Creating virtual environment...
if not exist "venv" (
    python -m venv venv
) else (
    echo       Using existing venv
)

REM Activate virtual environment
call venv\Scripts\activate.bat

REM Install dependencies
echo [2/4] Installing dependencies...
pip install -q pywebview>=4.4.0 pyinstaller

REM Build the executable
echo [3/4] Building executable...
pyinstaller client/files/build.spec --noconfirm --clean

if errorlevel 1 (
    echo.
    echo ERROR: Build failed!
    pause
    exit /b 1
)

REM Copy index.html and assets to exe folder
echo [4/4] Copying resources...
if exist "dist\PLC_Sim_ESP32_Bridge.exe" (
    if not exist "dist\PLC_Sim_ESP32_Bridge" (
        mkdir "dist\PLC_Sim_ESP32_Bridge"
    )
    copy "client\index.html" "dist\PLC_Sim_ESP32_Bridge\" >nul
    xcopy "client\assets" "dist\PLC_Sim_ESP32_Bridge\assets\" /E /I /Y >nul
    move "dist\PLC_Sim_ESP32_Bridge.exe" "dist\PLC_Sim_ESP32_Bridge\" >nul
    echo       Done!
)

REM Clean up build artifacts (optional)
echo.
echo ========================================
echo  Build complete!
echo ========================================
echo.
echo  Output: dist\PLC_Sim_ESP32_Bridge\PLC_Sim_ESP32_Bridge.exe
echo.
echo  You can now:
echo    - Double-click the .exe to run the app
echo    - Or run: python client\main.py (from source)
echo.
pause
