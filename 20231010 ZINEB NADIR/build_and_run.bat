@echo off
setlocal
cd /d "%~dp0"
where gcc >nul 2>nul
if errorlevel 1 (
    echo GCC was not found on PATH. Open NEREID.dev in Dev-C++ instead.
    pause
    exit /b 1
)
gcc -std=c99 -O2 main.c -o NEREID.exe -mwindows -lopengl32 -lglu32 -lgdi32 -luser32 -lm
if errorlevel 1 (
    echo Build failed. Check the Dev-C++ MinGW compiler and OpenGL libraries.
    pause
    exit /b 1
)
echo Build successful. Starting NEREID...
start "" "%~dp0NEREID.exe"
