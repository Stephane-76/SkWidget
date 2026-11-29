@echo off
call "%~dp0..\compilWindows.cmd" SkExample
exit /b %ERRORLEVEL%
