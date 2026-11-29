@echo off
rem Build every target for the browser, or one target when a name is passed.
rem SK_COMPIL=DEBUG keeps the Sker checks. SK_64Bit=ON selects wasm64.
setlocal
cd /d "%~dp0"
if "%SK_COMPIL%"=="" set SK_COMPIL=RELEASE
if "%SK_64Bit%"=="" set SK_64Bit=OFF
set SK_BUILD_DIR=wasm
if /I "%SK_64Bit%"=="ON" set SK_BUILD_DIR=wasm64
if "%EMSDK%"=="" (
	echo compilWasm: EMSDK must point at an Emscripten SDK
	exit /b 1
)
set TARGET=%~1
cmake -G "Unix Makefiles" -B build/%SK_BUILD_DIR% -DSK_PLATFORM=wasm -DCMAKE_BUILD_TYPE=Release -DSK_COMPIL_MODE=%SK_COMPIL% -DSK_MEMORY64=%SK_64Bit% -DSK_WASM_OUTPUT_SUBDIR=%SK_BUILD_DIR% -DCMAKE_TOOLCHAIN_FILE=%EMSDK%/upstream/emscripten/cmake/Modules/Platform/Emscripten.cmake
if errorlevel 1 exit /b 1
if "%TARGET%"=="" (
	cmake --build build/%SK_BUILD_DIR%
) else (
	cmake --build build/%SK_BUILD_DIR% --target %TARGET%
)
exit /b %ERRORLEVEL%
