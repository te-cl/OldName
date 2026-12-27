@echo off
setlocal
cd /d "%~dp0"

if exist "%~dp0OldName.exe" (
    start "" "%~dp0OldName.exe" %*
    exit /b 0
)

if exist "%~dp0game\OldName.exe" (
    start "" "%~dp0game\OldName.exe" %*
    exit /b 0
)

echo OldName.exe was not found.
echo Extract the whole package first, keep the data folder next to OldName.exe,
echo then run start.bat from the extracted folder.
pause
exit /b 1
