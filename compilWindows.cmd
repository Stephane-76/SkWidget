@echo off
rem Build every target for Windows, or one target when a name is passed.
setlocal
cd /d "%~dp0"
set TARGET=%~1
cmake -G "Visual Studio 17 2022" -A x64 -B build/windows -DSK_PLATFORM=windows
if errorlevel 1 exit /b 1
if "%TARGET%"=="" (
	cmake --build build/windows --config Release
	if errorlevel 1 exit /b 1
	cmake --build build/windows --config Debug
) else (
	cmake --build build/windows --config Release --target %TARGET%
	if errorlevel 1 exit /b 1
	cmake --build build/windows --config Debug --target %TARGET%
)
exit /b %ERRORLEVEL%
