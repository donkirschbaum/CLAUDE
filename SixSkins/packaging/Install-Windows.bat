@echo off
REM Six Skins Installer fuer Windows: kopiert das VST3-Plugin und die Standalone-App
net session >nul 2>&1
if %errorlevel% neq 0 (
  powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
  exit /b
)
cd /d "%~dp0"
set "DEST=%CommonProgramFiles%\VST3"
set "APP=%ProgramFiles%\Six Skins"
echo Installiere Six Skins ...
if not exist "%DEST%" mkdir "%DEST%"
if exist "%DEST%\Six Skins.vst3" rmdir /s /q "%DEST%\Six Skins.vst3"
xcopy "Six Skins.vst3" "%DEST%\Six Skins.vst3\" /e /i /q /y >nul
if not exist "%APP%" mkdir "%APP%"
copy /y "Six Skins.exe" "%APP%\" >nul
powershell -NoProfile -Command "Get-ChildItem -Recurse -LiteralPath '%DEST%\Six Skins.vst3','%APP%' | Unblock-File; $s=(New-Object -ComObject WScript.Shell).CreateShortcut([Environment]::GetFolderPath('CommonStartMenu')+'\Programs\Six Skins.lnk'); $s.TargetPath='%APP%\Six Skins.exe'; $s.Save()"
echo.
echo Fertig!
echo   VST3: %DEST%\Six Skins.vst3
echo   App:  %APP%\Six Skins.exe (auch im Startmenue)
echo.
echo DAW neu starten und Plug-Ins neu scannen lassen.
pause
