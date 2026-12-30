@echo off
rem VIERKLANG fuer Windows installieren: VST3-Plugin und Standalone-App kopieren.
rem Braucht Administratorrechte, weil der VST3-Ordner unter "C:\Program Files" liegt.
net session >nul 2>&1
if %errorlevel% neq 0 (
  powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
  exit /b
)
cd /d "%~dp0"
set "VST3=%CommonProgramFiles%\VST3"
set "APP=%ProgramFiles%\VIERKLANG"
if not exist "%VST3%" mkdir "%VST3%"
if exist "%VST3%\VIERKLANG.vst3" rmdir /s /q "%VST3%\VIERKLANG.vst3"
xcopy /e /i /q /y "VIERKLANG.vst3" "%VST3%\VIERKLANG.vst3" >nul || goto fail
if not exist "%APP%" mkdir "%APP%"
copy /y "VIERKLANG.exe" "%APP%\VIERKLANG.exe" >nul || goto fail
powershell -NoProfile -Command "$s=(New-Object -ComObject WScript.Shell).CreateShortcut([Environment]::GetFolderPath('CommonStartMenu')+'\Programs\VIERKLANG.lnk');$s.TargetPath='%APP%\VIERKLANG.exe';$s.Save()" >nul 2>&1
echo.
echo VIERKLANG ist installiert:
echo   VST3:       %VST3%\VIERKLANG.vst3
echo   Standalone: %APP%\VIERKLANG.exe (auch im Startmenue)
echo.
echo In Ableton: Einstellungen ^> Plug-Ins ^> VST3-Systemordner einschalten ^> Neu scannen.
pause
exit /b 0
:fail
echo Kopieren fehlgeschlagen. Ist die DAW noch offen? Bitte schliessen und erneut starten.
pause
exit /b 1
