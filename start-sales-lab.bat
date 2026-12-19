@echo off
cd /d "%~dp0"
where gcc >nul 2>nul
if errorlevel 1 (
  echo gcc was not found, so the server can't be built. Opening the page directly instead.
  start "" index.html
  pause
  exit /b
)
gcc server.c -o server.exe -lws2_32
if errorlevel 1 (
  echo Build failed.
  pause
  exit /b
)
start "Sales lab server - close this window to stop" server.exe
timeout /t 2 >nul
start "" http://localhost:8080
