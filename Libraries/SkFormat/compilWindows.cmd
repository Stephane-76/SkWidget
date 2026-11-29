@echo off
call "%~dp0..\..\compilWindows.cmd" SkFormat
exit /b %ERRORLEVEL%
