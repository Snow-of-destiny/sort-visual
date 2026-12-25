@echo off
rem ============================================================
rem  备用构建脚本：TinyCC (x86_64-win32-tcc)
rem  适用于未安装 Visual Studio、只需快速验证界面的场景。
rem  前提：tcc.exe 已加入 PATH（或修改下方 TCC 变量）。
rem ============================================================
setlocal
set TCC=tcc

where %TCC% >nul 2>nul
if errorlevel 1 (
    echo [ERROR] 未找到 tcc.exe，请安装 TinyCC 并加入 PATH。
    exit /b 1
)

%TCC% -o sort_visual.exe main.c datasets.c player.c ^
    core\sort.c core\recorder.c core\metrics.c ^
    ui\window.c ui\render.c -mwindows
if errorlevel 1 exit /b 1

%TCC% -o test_sort.exe tests\test_sort.c datasets.c ^
    core\sort.c core\recorder.c core\metrics.c
if errorlevel 1 exit /b 1

echo 构建完成：sort_visual.exe / test_sort.exe
endlocal
