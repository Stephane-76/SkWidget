@echo off
call "%~dp0..\..\compilWasm.cmd" SkFormat
exit /b %ERRORLEVEL%
