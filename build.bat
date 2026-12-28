@echo off
rem ============================================================
rem  Sort Visualizer - MSVC build script
rem  Run in "x64 Native Tools Command Prompt for VS 2022/2026"
rem  from the repository root: build.bat
rem ============================================================
setlocal

where cl >nul 2>nul
if errorlevel 1 (
    echo [ERROR] cl.exe not found.
    echo         Run this script in the Visual Studio Developer Command Prompt.
    exit /b 1
)

if not exist build mkdir build

echo [1/3] Building application ...
cl /nologo /utf-8 /DUNICODE /D_UNICODE /W3 /O2 /Fo:build\ ^
   main.c datasets.c player.c ^
   core\sort.c core\recorder.c core\metrics.c ^
   ui\window.c ui\render.c ^
   /Fe:build\sort_visual.exe ^
   /link user32.lib gdi32.lib
if errorlevel 1 (
    echo [ERROR] Application build failed.
    exit /b 1
)

echo [2/3] Building core/recorder/datasets tests ...
cl /nologo /utf-8 /DUNICODE /D_UNICODE /W3 /O2 /Fo:build\ ^
   tests\test_sort.c datasets.c ^
   core\sort.c core\recorder.c core\metrics.c ^
   /Fe:build\test_sort.exe
if errorlevel 1 (
    echo [ERROR] Test build failed.
    exit /b 1
)

echo [3/3] Building player/datasets regression tests ...
cl /nologo /utf-8 /DUNICODE /D_UNICODE /W3 /O2 /Fo:build\ ^
   tests\test_player_datasets.c player.c datasets.c ^
   core\sort.c core\recorder.c core\metrics.c ^
   /Fe:build\test_player_datasets.exe
if errorlevel 1 (
    echo [ERROR] Player/datasets test build failed.
    exit /b 1
)

echo.
echo Build complete:
echo   app:  build\sort_visual.exe
echo   core test: build\test_sort.exe
echo   player/datasets test: build\test_player_datasets.exe
echo Run tests:
echo   build\test_sort.exe
echo   build\test_player_datasets.exe
endlocal
