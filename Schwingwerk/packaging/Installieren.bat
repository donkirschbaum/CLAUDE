@echo off
rem SCHWINGWERK Installer fuer Windows - kopiert das VST3 in den Standard-Ordner
net session >nul 2>&1
if %errorlevel% neq 0 (
  powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
  exit /b
)
cd /d "%~dp0"
set "DEST=%CommonProgramFiles%\VST3"
if not exist "%DEST%" mkdir "%DEST%"
if exist "%DEST%\SCHWINGWERK.vst3" rmdir /s /q "%DEST%\SCHWINGWERK.vst3"
xcopy "SCHWINGWERK.vst3" "%DEST%\SCHWINGWERK.vst3\" /e /i /q /y >nul
powershell -NoProfile -Command "Get-ChildItem -Recurse '%DEST%\SCHWINGWERK.vst3','%~dp0SCHWINGWERK.exe' | Unblock-File" >nul 2>&1
echo.
echo Fertig!
echo   VST3: %DEST%\SCHWINGWERK.vst3
echo   App:  SCHWINGWERK.exe liegt in diesem Ordner und laeuft ohne Installation.
echo.
echo Ableton neu starten und Plug-Ins neu scannen lassen.
echo SCHWINGWERK findest du unter Plug-Ins ^> VST3 ^> donkirschbaum ^> SCHWINGWERK.
pause
