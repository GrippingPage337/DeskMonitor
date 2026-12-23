@echo off
cd /d "%~dp0"
where py >nul 2>nul
if errorlevel 1 (
 python tools\bench\setup_desk.py
) else (
 py -3 tools\bench\setup_desk.py
)
if errorlevel 1 echo Setup stopped. Check messages above. Requires Python 3.10+ from python.org.
pause
