@echo off
rem ApidyaAccess: Protokolle und Einstellungen als ZIP auf den Desktop legen.
setlocal
cd /d "%~dp0"
for /f %%i in ('powershell -NoProfile -Command "Get-Date -Format yyyy-MM-dd_HH-mm-ss"') do set "STAMP=%%i"
set "TMPD=%TEMP%\ApidyaAccess_Daten_%STAMP%"
if exist "%TMPD%" rmdir /s /q "%TMPD%"
mkdir "%TMPD%"
if exist "ApidyaAccess\*.log" copy /y "ApidyaAccess\*.log" "%TMPD%\" >nul
if exist "ApidyaAccess\*.ini" copy /y "ApidyaAccess\*.ini" "%TMPD%\" >nul
if exist "ApidyaAccess\*.txt" copy /y "ApidyaAccess\*.txt" "%TMPD%\" >nul
if exist "ApidyaAccess\Protokolle" xcopy /e /i /y /q "ApidyaAccess\Protokolle" "%TMPD%\Protokolle" >nul
if exist "%LOCALAPPDATA%\ApidyaAccess" xcopy /e /i /y /q "%LOCALAPPDATA%\ApidyaAccess" "%TMPD%\LocalAppData" >nul
if exist "apidya_special.log" copy /y "apidya_special.log" "%TMPD%\" >nul
dir /b > "%TMPD%\spielordner.txt" 2>nul
if exist "%LOCALAPPDATA%\CrashDumps" (
  for %%f in ("%LOCALAPPDATA%\CrashDumps\apidya*.dmp") do copy /y "%%f" "%TMPD%\" >nul
)
if exist "%LOCALAPPDATA%\Microsoft\Windows\WER\ReportArchive" (
  for /d %%d in ("%LOCALAPPDATA%\Microsoft\Windows\WER\ReportArchive\AppCrash_apidya*") do xcopy /e /i /y /q "%%d" "%TMPD%\WER\%%~nxd" >nul
)
set "ZIP=%USERPROFILE%\Desktop\ApidyaAccess_Daten_%STAMP%.zip"
for /f "usebackq delims=" %%d in (`powershell -NoProfile -Command "[Environment]::GetFolderPath('Desktop')"`) do set "ZIP=%%d\ApidyaAccess_Daten_%STAMP%.zip"
powershell -NoProfile -Command "Compress-Archive -Path '%TMPD%\*' -DestinationPath '%ZIP%' -Force"
rmdir /s /q "%TMPD%"
if exist "%ZIP%" (
  echo Fertig. Die Datei ApidyaAccess_Daten_%STAMP%.zip liegt auf dem Desktop.
) else (
  echo Die ZIP-Datei konnte nicht erstellt werden.
)
pause
