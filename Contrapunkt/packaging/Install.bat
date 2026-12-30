@echo off
rem Contrapunkt installer - copies the VST3 to the shared plug-in folder
net session >nul 2>&1
if errorlevel 1 (
  powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
  exit /b
)
set "DEST=%CommonProgramW6432%\VST3\Contrapunkt.vst3"
if not exist "%~dp0Contrapunkt.vst3" (
  echo Contrapunkt.vst3 was not found. Please unzip the whole archive first.
  pause
  exit /b 1
)
robocopy "%~dp0Contrapunkt.vst3" "%DEST%" /MIR /NFL /NDL /NJH /NJS >nul
if errorlevel 8 (
  echo Copying failed. Close your DAW and try again.
  pause
  exit /b 1
)
echo Done: %DEST%
echo Restart your DAW and rescan plug-ins.
pause
exit /b 0
