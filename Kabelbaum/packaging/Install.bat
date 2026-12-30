@echo off
rem KABELBAUM installer - copies the VST3 to the shared plug-in folder (asks for admin rights)
net session >nul 2>&1
if errorlevel 1 (
  powershell -NoProfile -Command "Start-Process -FilePath $env:ComSpec -ArgumentList '/c \"\"%~f0\"\"' -Verb RunAs"
  exit /b
)
set "DEST=%CommonProgramFiles%\VST3\KABELBAUM.vst3"
if exist "%DEST%" rmdir /s /q "%DEST%"
xcopy "%~dp0KABELBAUM.vst3" "%DEST%\" /e /i /y /q
if errorlevel 1 (
  echo Copying failed. Close your DAW and try again.
) else (
  echo Done: %DEST%
  echo Rescan plug-ins in your DAW, then load KABELBAUM on a MIDI track.
)
pause
