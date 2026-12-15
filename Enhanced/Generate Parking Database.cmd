@echo off
setlocal
cd /d "%~dp0"
python -c "import numpy, scipy, tkinter" >nul 2>&1
if errorlevel 1 (
 echo Install Python 3.11 or newer with Tk support. Then run python -m pip install numpy scipy
 pause
 exit /b 1
)
if "%~1"=="" (
 python -B choose.py
) else (
 python -B generate.py "%~1" "%~2"
)
set "rc=%errorlevel%"
if not "%rc%"=="0" echo No new cache installed. Standard mode still works.
if "%~1"=="" pause
exit /b %rc%
