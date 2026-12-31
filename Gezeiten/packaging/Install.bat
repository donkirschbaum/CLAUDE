@echo off
rem GEZEITEN: kopiert das VST3 in den gemeinsamen Plugin-Ordner (fragt nach Adminrechten)
net session >nul 2>&1
if errorlevel 1 (
  powershell -NoProfile -Command "Start-Process -FilePath $env:ComSpec -ArgumentList '/c \"\"%~f0\"\"' -Verb RunAs"
  exit /b
)
set "DEST=%CommonProgramFiles%\VST3\GEZEITEN.vst3"
if exist "%DEST%" rmdir /s /q "%DEST%"
xcopy "%~dp0GEZEITEN.vst3" "%DEST%\" /e /i /y /q
if errorlevel 1 (
  echo Kopieren fehlgeschlagen. Bitte DAW schliessen und erneut versuchen.
) else (
  echo Fertig: %DEST%
  echo In der DAW Plugins neu suchen, dann GEZEITEN als Audio-Effekt laden.
)
pause
