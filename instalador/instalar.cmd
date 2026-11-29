@echo off
setlocal
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0instalar.ps1"
set "resultado=%errorlevel%"
if not "%resultado%"=="0" pause
exit /b %resultado%
