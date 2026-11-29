@echo off
call "%~dp0..\..\compilWindows.cmd" SkWord
exit /b %ERRORLEVEL%
