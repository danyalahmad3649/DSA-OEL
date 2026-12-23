@echo off
rem Builds the C++ programs into ..\build and starts the web page at http://127.0.0.1:8001
cd /d "%~dp0"

if not exist "..\build" mkdir "..\build"
g++ -std=c++17 -O2 -o "..\build\scheduler.exe" "..\cpp\priority_scheduler_simple.cpp"
g++ -std=c++17 -O2 -DWEB_API -o "..\build\scheduler_web.exe" "..\cpp\priority_scheduler_simple.cpp"
if errorlevel 1 (
    echo.
    echo Build failed. Read the error above.
    pause
    exit /b 1
)

start "" cmd /c "timeout /t 2 /nobreak >nul & start http://127.0.0.1:8001"
python server.py
pause
