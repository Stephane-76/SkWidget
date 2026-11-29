@echo off
call "%~dp0..\..\compilWasm.cmd" SkWord
exit /b %ERRORLEVEL%
