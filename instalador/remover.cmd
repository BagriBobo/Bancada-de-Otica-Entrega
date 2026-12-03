@echo off
setlocal
cd /d "%LOCALAPPDATA%" || exit /b 1
rem A janela do removedor deve sobreviver ao arquivo CMD que sera excluido.
start "Remover Bancada de Otica" "%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "%~dp0remover.ps1" -Interactive
