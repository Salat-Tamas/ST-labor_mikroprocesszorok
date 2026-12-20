@echo off
cd /d "%~dp0"
python TELEPITES.py
if errorlevel 1 (
  echo Hiba a telepites kozben!
  pause
  exit /b 1
)
pause
