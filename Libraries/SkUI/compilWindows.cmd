@echo off
call "%~dp0..\..\compilWindows.cmd" SkUI
exit /b %ERRORLEVEL%
