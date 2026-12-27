@echo off
cd /d "%~dp0"

:: Start TMEElab companion server silently in background if port 8765 is not listening
powershell -NoProfile -Command "try { Invoke-WebRequest -UseBasicParsing -TimeoutSec 2 http://127.0.0.1:8765/api/state | Out-Null; exit 0 } catch { exit 1 }"
if errorlevel 1 (
    wscript.exe "%~dp0start_background.vbs"
    timeout /t 2 /nobreak >nul
)

:: Open TMEElab Studio as a standalone desktop app window
set "APP_URL=http://127.0.0.1:8765"
if exist "%ProgramFiles(x86)%\Microsoft\Edge\Application\msedge.exe" (
    start "" "%ProgramFiles(x86)%\Microsoft\Edge\Application\msedge.exe" --app=%APP_URL% --window-size=1200,790
) else if exist "%ProgramFiles%\Google\Chrome\Application\chrome.exe" (
    start "" "%ProgramFiles%\Google\Chrome\Application\chrome.exe" --app=%APP_URL% --window-size=1200,790
) else (
    start "" %APP_URL%
)
