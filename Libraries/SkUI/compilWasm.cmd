@echo off
call "%~dp0..\..\compilWasm.cmd" SkUI
exit /b %ERRORLEVEL%
