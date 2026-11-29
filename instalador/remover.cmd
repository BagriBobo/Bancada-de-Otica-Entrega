@echo off
setlocal
rem O removedor precisa rodar em outro processo para excluir este arquivo.
start "" /d "%LOCALAPPDATA%" powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0remover.ps1"
