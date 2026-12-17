@echo off
setlocal
cd /d "%~dp0"
"%ProgramFiles%\PowerShell\7\pwsh.exe" -NoLogo -NoProfile -File "%~dp0Scripts\Package-Tabletop.ps1"
set "rc=%errorlevel%"
if not "%rc%"=="0" echo Fehler %rc% - Meldungen oben beachten.
if "%rc%"=="0" echo Fertig.
if /i not "%~1"=="--no-pause" pause
exit /b %rc%
