@echo off
setlocal
cd /d "%~dp0" || exit /b 1
cmake -S . -B build/cmake -DCMAKE_BUILD_TYPE=Release %* || exit /b 1
cmake --build build/cmake --config Release --parallel || exit /b 1
echo Run .\build\cmake\bin\gate9.exe to play.
