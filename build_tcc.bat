@echo off
rem ============================================================
rem  Fallback build script: TinyCC (x86_64-win32-tcc)
rem  For machines without Visual Studio; quick UI verification.
rem  Requires tcc.exe in PATH (or edit the TCC variable below).
rem ============================================================
setlocal
set TCC=tcc

where %TCC% >nul 2>nul
if errorlevel 1 (
    echo [ERROR] tcc.exe not found. Install TinyCC and add it to PATH.
    exit /b 1
)

%TCC% -o sort_visual.exe main.c datasets.c player.c ^
    core\sort.c core\recorder.c core\metrics.c ^
    ui\window.c ui\render.c -mwindows
if errorlevel 1 exit /b 1

%TCC% -o test_sort.exe tests\test_sort.c datasets.c ^
    core\sort.c core\recorder.c core\metrics.c
if errorlevel 1 exit /b 1

%TCC% -o test_player_datasets.exe tests\test_player_datasets.c player.c datasets.c ^
    core\sort.c core\recorder.c core\metrics.c
if errorlevel 1 exit /b 1

echo Build complete: sort_visual.exe / test_sort.exe / test_player_datasets.exe
endlocal
