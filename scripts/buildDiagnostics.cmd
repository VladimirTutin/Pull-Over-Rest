@echo off
setlocal
call "%~dp0environment.cmd" || exit /b 1
for %%t in (timercheck timerprobe soundcheck) do (
    %CXX% "%ROOT%\tools\diagnostics\%%t.cpp" /Fo"%OUT%\%%t.obj" /Fe"%OUT%\%%t.exe" || exit /b 1
)
exit /b 0
