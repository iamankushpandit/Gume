@echo off
rem Start the game maker: double-click it, after setup-windows.cmd.
"%~dp0..\..\.game-maker\runtime\python\python.exe" "%~dp0talk_server.py" %*
pause
