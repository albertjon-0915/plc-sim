@echo off
REM Builds the app (client\PLC_Sim_ESP32_Bridge.exe) and the installer to give
REM to students (PLC-Sim-Setup.exe).
setlocal
cd /d "%~dp0"
set "EXE=client\PLC_Sim_ESP32_Bridge.exe"
set "SETUP=PLC-Sim-Setup.exe"
set "PY=venv\Scripts\python.exe"

echo ========================================
echo  PLC Sim ESP32 Bridge - Build Script
echo ========================================
echo.

echo [1/5] Checking tools...
python -c "import sys; sys.exit(sys.version_info < (3, 10))" >nul 2>&1
if errorlevel 1 (
    echo ERROR: Python 3.10 or newer was not found. Install it from https://python.org and tick "Add Python to PATH".
    goto :fail
)

REM Windows locks a running exe, so opening it for append fails.
if exist "%EXE%" (
    2>nul ( >>"%EXE%" call ) || (
        echo ERROR: PLC Sim is still open. Close it, then try again.
        goto :fail
    )
)

call :find_iscc
if not defined ISCC (
    echo Inno Setup is needed to make the installer. It is a free download.
    choice /m "Install Inno Setup now"
    if not errorlevel 2 winget install --exact --id JRSoftware.InnoSetup --source winget
    call :find_iscc
)

echo [2/5] Preparing virtual environment...
"%PY%" -m pip --version >nul 2>&1
if errorlevel 1 (
    python -m venv --clear venv
    if errorlevel 1 (
        echo ERROR: Could not create the virtual environment.
        goto :fail
    )
)

REM App dependencies live in requirements.txt; pyinstaller and pillow only build.
echo [3/5] Installing dependencies...
"%PY%" -m pip install -q --disable-pip-version-check -r client\files\requirements.txt pyinstaller pillow
if errorlevel 1 (
    echo ERROR: Could not download the required packages. Check your internet connection and try again.
    goto :fail
)

echo [4/5] Building the app...
"%PY%" client\files\make_icon.py
if errorlevel 1 (
    echo ERROR: Could not convert client\assets\itronics-icon.png to an icon.
    goto :fail
)
REM The exe goes straight into client\, next to the index.html and assets it uses.
"%PY%" -m PyInstaller client\files\build.spec --noconfirm --clean --distpath client --workpath build
if errorlevel 1 (
    echo ERROR: Could not build the app.
    goto :fail
)

echo [5/5] Building the installer...
if not defined ISCC (
    echo ERROR: The app was built, but not the installer, because Inno Setup is missing.
    echo        Get it from https://jrsoftware.org/isdl.php, then run build.bat again.
    goto :fail
)
"%ISCC%" /Qp client\files\installer.iss
if errorlevel 1 (
    echo ERROR: Could not build the installer.
    goto :fail
)
REM Only temporary build files live here.
rmdir /s /q build 2>nul

echo.
echo Build complete!
echo   Give this to students: %SETUP%
echo   App only:              %EXE%
pause
exit /b 0

:find_iscc
set "ISCC="
for %%I in (
    "%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe"
    "%ProgramFiles%\Inno Setup 6\ISCC.exe"
    "%LocalAppData%\Programs\Inno Setup 6\ISCC.exe"
) do if exist "%%~I" set "ISCC=%%~I"
exit /b 0

:fail
pause
exit /b 1
