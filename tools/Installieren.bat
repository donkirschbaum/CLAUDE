@echo off
setlocal
rem Installiert Shaker Lab (VST3) fuer Windows. Braucht Administratorrechte fuer den VST3-Systemordner.
net session >nul 2>&1
if %errorlevel% neq 0 (
  powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
  exit /b
)
cd /d "%~dp0"
set "DEST=%CommonProgramFiles%\VST3"
if not exist "%DEST%" mkdir "%DEST%"
if exist "%DEST%\Shaker Lab.vst3" rmdir /s /q "%DEST%\Shaker Lab.vst3"
xcopy "Shaker Lab.vst3" "%DEST%\Shaker Lab.vst3\" /e /i /y /q >nul
if errorlevel 1 (
  echo.
  echo Fehler beim Kopieren nach %DEST%
  pause
  exit /b 1
)
rem Download-Sperre (Mark of the Web) entfernen
powershell -NoProfile -Command "Get-ChildItem -LiteralPath '%DEST%\Shaker Lab.vst3' -Recurse | Unblock-File" >nul 2>&1
if exist "Shaker Lab.exe" powershell -NoProfile -Command "Unblock-File -LiteralPath '%~dp0Shaker Lab.exe'" >nul 2>&1
echo.
echo Shaker Lab ist installiert:
echo   %DEST%\Shaker Lab.vst3
echo.
echo Ableton neu starten. Falls das Plugin fehlt: Optionen - Einstellungen - Plug-Ins -
echo "VST3-Plug-In-Systemordner verwenden" einschalten und "Neu scannen" klicken.
echo.
pause
