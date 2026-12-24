@echo off
rem The game maker's setup, for Windows: double-click it. It runs setup.ps1,
rem which fetches a Python into .game-maker and then everything else.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0setup.ps1" %*
pause
