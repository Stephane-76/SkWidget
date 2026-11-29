@echo off
call "%~dp0..\..\compilWasm.cmd" SkRoot
exit /b %ERRORLEVEL%
