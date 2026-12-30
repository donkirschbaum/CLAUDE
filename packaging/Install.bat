@echo off
rem Drone Acht: kopiert das VST3-Plugin in den gemeinsamen Plug-in-Ordner
net session >nul 2>&1
if errorlevel 1 (
  powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
  exit /b
)
set "DEST=%CommonProgramW6432%\VST3\Drone Acht.vst3"
if not exist "%~dp0Drone Acht.vst3" (
  echo "Drone Acht.vst3" wurde nicht gefunden. Bitte zuerst das ganze ZIP entpacken.
  pause
  exit /b 1
)
robocopy "%~dp0Drone Acht.vst3" "%DEST%" /MIR /NFL /NDL /NJH /NJS >nul
if errorlevel 8 (
  echo Kopieren fehlgeschlagen. Bitte die DAW schliessen und noch einmal versuchen.
  pause
  exit /b 1
)
echo Fertig: %DEST%
echo Starte deine DAW neu und lass sie nach Plug-ins suchen.
pause
exit /b 0
