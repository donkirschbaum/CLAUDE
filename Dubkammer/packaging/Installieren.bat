@echo off
rem DUBKAMMER Installer fuer Windows - kopiert das VST3 in den Standard-Ordner
net session >nul 2>&1
if %errorlevel% neq 0 (
  powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
  exit /b
)
cd /d "%~dp0"
set "DEST=%CommonProgramFiles%\VST3"
if not exist "%DEST%" mkdir "%DEST%"
if exist "%DEST%\DUBKAMMER.vst3" rmdir /s /q "%DEST%\DUBKAMMER.vst3"
xcopy "DUBKAMMER.vst3" "%DEST%\DUBKAMMER.vst3\" /e /i /q /y >nul
powershell -NoProfile -Command "Get-ChildItem -Recurse '%DEST%\DUBKAMMER.vst3','%~dp0DUBKAMMER.exe' | Unblock-File" >nul 2>&1
echo.
echo Fertig!
echo   VST3: %DEST%\DUBKAMMER.vst3
echo   App:  DUBKAMMER.exe liegt in diesem Ordner und laeuft ohne Installation.
echo.
echo Ableton neu starten und Plug-Ins neu scannen lassen.
echo DUBKAMMER findest du unter Plug-Ins ^> VST3 ^> donkirschbaum ^> DUBKAMMER.
pause
