@echo off
setlocal
call "%~dp0simulate.cmd" "%~dp0..\release\PullOverRest.asi" native
exit /b %errorlevel%
