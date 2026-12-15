@echo off
setlocal
call "%~dp0environment.cmd" || exit /b 1
if not exist "%OUT%\simulation" mkdir "%OUT%\simulation" || exit /b 1
pushd "%OUT%\simulation" || exit /b 1
call :run "%~1" "%~2"
set "result=%errorlevel%"
popd
exit /b %result%
:run
copy /y "%~1" PullOverRest.asi >nul || exit /b 1
%CXX% "%ROOT%\tests\simulation\sim.cpp" || exit /b 1
%CXX% /LD /I"%VICEHOOK_SDK%\inc" "%ROOT%\tests\simulation\mock.cpp" /link /OUT:ViceHook.dll || exit /b 1
if /i "%~2"=="native" goto native
call "%ROOT%\tests\simulation\run.cmd"
exit /b %errorlevel%
:native
set "CR_NATIVE_A=1"
set "CARREST_MENU=3"
sim.exe "%GAME_ROOT%\game_scarlett_master.exe"
exit /b %errorlevel%
