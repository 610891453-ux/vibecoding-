@echo off
cd /d "%~dp0"
g++ -std=c++17 -O2 -Wall -Wextra -municode -mwindows -static -s main.cpp -o ..\CampusLogin.exe -lwinhttp -liphlpapi -lwlanapi -lole32 -loleaut32 -luuid -lshell32 -luser32
if errorlevel 1 (echo Build failed.) else (echo Build OK.)
if /i not "%~1"=="quiet" pause
