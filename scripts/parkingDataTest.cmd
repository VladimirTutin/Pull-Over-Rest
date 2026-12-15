@echo off
setlocal
call "%~dp0environment.cmd" || exit /b 1
set "compare="
if exist "%FIXTURES%\rows.inc" set "compare=/DCR_COMPARE_ROWS"
if not exist "%RUNTIME%" call "%ROOT%\voice-runtime\build.cmd" || exit /b 1
%CXX% %compare% /I"%FIXTURES%" "%ROOT%\tests\parkingDataTest.cpp" "%RUNTIME%" /Fo"%OUT%\parkingDataTest.obj" /Fe"%OUT%\parkingDataTest.exe" || exit /b 1
"%OUT%\parkingDataTest.exe" "%GAME_ROOT%\levels.rpf" %*
exit /b %errorlevel%
