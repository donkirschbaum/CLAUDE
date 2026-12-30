@echo off
rem HAMMERWERK - kopiert das VST3 in den gemeinsamen Plug-in-Ordner (fragt nach Adminrechten)
net session >nul 2>&1
if errorlevel 1 (
  powershell -NoProfile -Command "Start-Process -FilePath $env:ComSpec -ArgumentList '/c \"\"%~f0\"\"' -Verb RunAs"
  exit /b
)
set "DEST=%CommonProgramW6432%\VST3\HAMMERWERK.vst3"
if not exist "%~dp0HAMMERWERK.vst3" (
  echo HAMMERWERK.vst3 fehlt. Bitte zuerst die ganze ZIP entpacken.
  pause
  exit /b 1
)
robocopy "%~dp0HAMMERWERK.vst3" "%DEST%" /MIR /NFL /NDL /NJH /NJS >nul
if errorlevel 8 (
  echo Kopieren fehlgeschlagen. Bitte die DAW schliessen und noch einmal starten.
  pause
  exit /b 1
)
echo Fertig: %DEST%
echo Jetzt in der DAW die Plug-ins neu scannen.
pause
exit /b 0
