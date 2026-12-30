@echo off
rem Shruthi XT - installs the VST3 for all users (needs admin rights)
net session >nul 2>&1
if %errorlevel% neq 0 (
  echo Administratorrechte werden angefordert ...
  powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
  exit /b
)
set "DEST=%CommonProgramFiles%\VST3"
if not exist "%DEST%" mkdir "%DEST%"
if exist "%DEST%\Shruthi XT.vst3" rmdir /s /q "%DEST%\Shruthi XT.vst3"
xcopy /e /i /y "%~dp0Shruthi XT.vst3" "%DEST%\Shruthi XT.vst3" >nul
if %errorlevel% neq 0 ( echo Fehler beim Kopieren. & pause & exit /b 1 )
echo.
echo Shruthi XT wurde nach "%DEST%" installiert.
echo In Ableton: Optionen - Einstellungen - Plug-Ins - "VST3 Plug-In Systemordner" einschalten, dann "Neu scannen".
pause
