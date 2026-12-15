@echo off
setlocal
call "%~dp0environment.cmd" || exit /b 1
%CXX% "%ROOT%\tests\padTest.cpp" /Fo"%OUT%\padTest.obj" /Fe"%OUT%\padTest.exe" || exit /b 1
"%OUT%\padTest.exe"
exit /b %errorlevel%
