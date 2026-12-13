@echo off
setlocal
title PixelClock partition scheme installer

set "BASE=%LOCALAPPDATA%\Arduino15\packages\esp32\hardware\esp32"
echo.
echo 目标目录: %BASE%
echo.

if not exist "%BASE%" goto NOBASE

for /d %%D in ("%BASE%\*") do call :DOIT "%%D"

echo.
echo [OK] 处理结束。接下来：
echo   1. 完全关闭 Arduino IDE，再重新打开
echo   2. 开发板选 ESP32S3 Dev Module，Flash Size 选 16MB (128Mb)
echo   3. 工具 -^> 分区方案 (Partition Scheme) 里选：
echo        16M Flash - 4MB APP x2 / 8MB LittleFS
echo   4. 重新编译，输出应该变成 Maximum is 4194304 bytes
echo.
echo 备注：原 boards.txt 已备份为 boards.txt.pixelclock.bak，想撤就把备份复制回去
echo.
pause
exit /b 0

:NOBASE
echo [X] 没找到 esp32 core 目录。
echo     如果你的 Arduino 数据目录不在默认位置，请把路径告诉我。
pause
exit /b 1

:DOIT
if not exist "%~1\boards.txt" goto :eof
echo [*] 处理 %~1
if not exist "%~1\tools\partitions" mkdir "%~1\tools\partitions"
copy /y "%~dp0partitions_pixelclock16m.csv" "%~1\tools\partitions\pixelclock16m.csv" >nul
if not exist "%~1\boards.txt.pixelclock.bak" copy /y "%~1\boards.txt" "%~1\boards.txt.pixelclock.bak" >nul
findstr /c:"pixelclock16m" "%~1\boards.txt" >nul
if errorlevel 1 goto :ADD
echo     菜单项已存在，跳过
goto :eof
:ADD
type "%~dp0boards_append.txt" >> "%~1\boards.txt"
echo     菜单项已写入
goto :eof
