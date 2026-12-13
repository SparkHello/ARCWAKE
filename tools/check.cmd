@echo off
setlocal
cd /d "%~dp0.."
if not exist build mkdir build
g++ -std=c++20 -O1 -Wall -Wextra -Wno-missing-field-initializers -finput-charset=UTF-8 -static tools\checks.cpp -o build\checks.exe -ld3d11 -ldxgi -ld3dcompiler -lgdi32 -luser32 -lole32 -luuid -lshell32 -limm32 || exit /b 1
build\checks.exe
