@echo off
rem ============================================================
rem  排序算法可视化演示系统 - MSVC 一键构建
rem  用法：在 “x64 Native Tools Command Prompt for VS 2022” 中
rem        进入仓库根目录，执行 build.bat
rem ============================================================
setlocal

where cl >nul 2>nul
if errorlevel 1 (
    echo [ERROR] 未找到 MSVC 编译器 cl.exe
    echo         请在 “x64 Native Tools Command Prompt for VS 2022” 中运行本脚本。
    exit /b 1
)

if not exist build mkdir build

echo [1/2] 编译主程序 ...
cl /nologo /utf-8 /DUNICODE /D_UNICODE /W3 /O2 /Fo:build\ ^
   main.c datasets.c player.c ^
   core\sort.c core\recorder.c core\metrics.c ^
   ui\window.c ui\render.c ^
   /Fe:build\sort_visual.exe ^
   /link user32.lib gdi32.lib
if errorlevel 1 (
    echo [ERROR] 主程序编译失败
    exit /b 1
)

echo [2/2] 编译算法测试 ...
cl /nologo /utf-8 /DUNICODE /D_UNICODE /W3 /O2 /Fo:build\ ^
   tests\test_sort.c datasets.c ^
   core\sort.c core\recorder.c core\metrics.c ^
   /Fe:build\test_sort.exe
if errorlevel 1 (
    echo [ERROR] 测试程序编译失败
    exit /b 1
)

echo.
echo 构建完成：
echo   程序： build\sort_visual.exe
echo   测试： build\test_sort.exe
echo 运行测试： build\test_sort.exe
endlocal
