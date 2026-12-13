@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
if not exist src\icon.ico python tools\icon.py
windres src\app.rc -O coff -o build\app.res || exit /b 1
g++ -std=c++20 -O2 -Wall -Wextra -Wno-missing-field-initializers -finput-charset=UTF-8 -municode -mwindows -static -static-libgcc -static-libstdc++ -s src\main.cpp build\app.res -o ARCWAKE.exe -ld3d11 -ldxgi -ld3dcompiler -lgdi32 -luser32 -lole32 -luuid -lshell32 -limm32 || exit /b 1
echo Built ARCWAKE.exe
