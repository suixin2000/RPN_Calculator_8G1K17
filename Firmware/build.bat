@echo off
chcp 65001 >nul
rem ============================================================
rem  STC8G1K17 计算器固件 —— 构建脚本（SDCC）
rem
rem  用法：双击本文件，或在本目录执行  build.bat
rem  输出：build\fw.hex   —— 直接拿去 AIapp-ISP 下载
rem ============================================================
setlocal
cd /d "%~dp0"

if not defined SDCC_DIR set "SDCC_DIR=C://Program Files\SDCC\bin"
where sdcc.exe >nul 2>nul
if errorlevel 1 set "PATH=%SDCC_DIR%;%PATH%"
where sdcc.exe >nul 2>nul
if errorlevel 1 (
    echo [错误] 找不到 sdcc.exe
    exit /b 1
)

if not exist build mkdir build
pushd build

rem --- 1) 汇编中断向量表 ---
sdas8051 -plosgff ..\vectors.asm
if errorlevel 1 goto fail
if exist ..\vectors.rel move /Y ..\vectors.rel vectors.rel >nul
if exist ..\vectors.lst move /Y ..\vectors.lst vectors.lst >nul
if exist ..\vectors.sym move /Y ..\vectors.sym vectors.sym >nul

rem --- 2) 逐个编译 ---
rem --code-size 必须和烧录时的 program_eeprom_split=16384 一致：
rem 最后 1024 字节留给 EEPROM（2 个扇区），链接器超过 16384 就报错。
rem medium 模型 + 不开 --stack-auto：约 15.4KB，留出空间给快照功能。
set "FLAGS=-mmcs51 --model-medium --opt-code-size --fomit-frame-pointer --iram-size 256 --xram-size 1024 --code-size 16384"
set "CFLAGS=%FLAGS% -I.."
for %%f in (main util tm1638 seg display keys num rpn eeprom) do (
    sdcc -c %CFLAGS% ..\%%f.c
    if errorlevel 1 goto fail
)

rem --- 3) 链接 ---
sdcc %FLAGS% ^
     -o fw.ihx vectors.rel main.rel util.rel tm1638.rel seg.rel display.rel keys.rel num.rel rpn.rel eeprom.rel
if errorlevel 1 goto fail

rem --- 4) 转成 Intel HEX ---
packihx fw.ihx > fw.hex
if errorlevel 1 goto fail

echo.
echo [OK] 已生成 build\fw.hex
findstr /C:"ROM/EPROM/FLASH" fw.mem
popd
exit /b 0

:fail
echo.
echo [FAILED] 编译或链接出错
popd
exit /b 1
