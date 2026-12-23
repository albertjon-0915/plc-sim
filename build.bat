@echo off
setlocal
cd /d "%~dp0"

echo ========================================
echo  PLC Sim ESP32 Bridge - Build Script
echo ========================================
echo.

echo [1/4] Checking Python...
python --version >nul 2>&1
if errorlevel 1 (
    echo ERROR: Python not found. Install Python from https://python.org
    echo        and tick "Add Python to PATH" during setup.
    pause
    exit /b 1
)

echo [2/4] Creating virtual environment...
if not exist "venv" (
    python -m venv venv
    if errorlevel 1 (
        echo ERROR: could not create the virtual environment.
        pause
        exit /b 1
    )
) else (
    echo       Using existing venv
)
call venv\Scripts\activate.bat
if errorlevel 1 (
    echo ERROR: could not activate the virtual environment.
    pause
    exit /b 1
)

REM One source of truth for dependencies: client/files/requirements.txt
echo [3/4] Installing dependencies...
pip install -q -r client\files\requirements.txt pyinstaller
if errorlevel 1 (
    echo ERROR: pip install failed.
    pause
    exit /b 1
)

echo [4/4] Building executable...
pyinstaller client\files\build.spec --noconfirm --clean
if errorlevel 1 (
    echo ERROR: PyInstaller build failed.
    pause
    exit /b 1
)

REM The exe loads index.html and assets/ from its own folder at runtime.
if not exist "dist\PLC_Sim_ESP32_Bridge.exe" (
    echo ERROR: dist\PLC_Sim_ESP32_Bridge.exe was not created.
    pause
    exit /b 1
)
if exist "dist\PLC_Sim_ESP32_Bridge" (
    rmdir /s /q "dist\PLC_Sim_ESP32_Bridge" 2>nul
    if exist "dist\PLC_Sim_ESP32_Bridge" (
        echo ERROR: cannot remove the old build folder.
        echo        Close the running PLC Sim app (it locks the old .exe), then re-run build.bat.
        pause
        exit /b 1
    )
)
mkdir "dist\PLC_Sim_ESP32_Bridge"
if errorlevel 1 (
    echo ERROR: could not create the output folder.
    pause
    exit /b 1
)
copy /Y "client\index.html" "dist\PLC_Sim_ESP32_Bridge\" >nul
if errorlevel 1 (
    echo ERROR: could not copy index.html.
    pause
    exit /b 1
)
xcopy /E /I /Y "client\assets" "dist\PLC_Sim_ESP32_Bridge\assets" >nul
if errorlevel 1 (
    echo ERROR: could not copy assets.
    pause
    exit /b 1
)
move /Y "dist\PLC_Sim_ESP32_Bridge.exe" "dist\PLC_Sim_ESP32_Bridge\" >nul
if errorlevel 1 (
    echo ERROR: could not move the exe into the output folder.
    pause
    exit /b 1
)

echo.
echo ========================================
echo  Build complete!
echo ========================================
echo.
echo  Output: dist\PLC_Sim_ESP32_Bridge\PLC_Sim_ESP32_Bridge.exe
echo.
echo  Or run from source (from the project root):
echo    pip install -r client\files\requirements.txt
echo    python client\main.py
echo.
pause
