@echo off
call "%~dp0..\..\compilWindows.cmd" SkRoot
exit /b %ERRORLEVEL%
