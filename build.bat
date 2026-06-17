@echo off
setlocal

cd /d "%~dp0"

cmake -S . -B build -A x64

if errorlevel 1 (
    echo [FAILED] CMake configure failed.
    exit /b 1
)

cmake --build build --config Release

if errorlevel 1 (
    echo [FAILED] Build failed.
    exit /b 1
)

echo [OK] Build completed.
exit /b 0