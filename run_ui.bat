@echo off
rem Builds the C++ programs and starts the web page at http://127.0.0.1:8000
cd /d "%~dp0"

g++ -std=c++17 -O2 -o scheduler.exe priority_scheduler_simple.cpp
g++ -std=c++17 -O2 -DWEB_API -o scheduler_web.exe priority_scheduler_simple.cpp
if errorlevel 1 (
    echo.
    echo Build failed. Read the error above.
    pause
    exit /b 1
)

start "" cmd /c "timeout /t 2 /nobreak >nul & start http://127.0.0.1:8000"
python server.py
pause
