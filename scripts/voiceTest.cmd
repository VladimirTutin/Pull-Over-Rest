@echo off
setlocal
call "%~dp0environment.cmd" || exit /b 1
set "reference=%~1"
if not defined reference if exist "%FIXTURES%\voice-reference.local" set /p "reference="<"%FIXTURES%\voice-reference.local"
if not defined reference (echo Pass the reference WAV folder as the first argument. & exit /b 1)
if not exist "%RUNTIME%" call "%ROOT%\voice-runtime\build.cmd" || exit /b 1
%CXX% "%ROOT%\tests\voiceTest.cpp" "%RUNTIME%" /Fo"%OUT%\voiceTest.obj" /Fe"%OUT%\voiceTest.exe" || exit /b 1
"%OUT%\voiceTest.exe" "%GAME_ROOT%\game_scarlett_master.exe" "%reference%"
exit /b %errorlevel%
