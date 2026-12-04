@echo off
nasm -f win64 imgCvtGrayIntToDouble.asm -o imgCvtGrayIntToDouble.obj
if errorlevel 1 exit /b 1

gcc -std=c99 main.c imgCvtGrayIntToDouble.obj -o main.exe -lm
if errorlevel 1 exit /b 1

main.exe