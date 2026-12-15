@echo off
setlocal
call "%~dp0scripts\environment.cmd" || exit /b 1
pushd "%OUT%" || exit /b 1
call :build
set "result=%errorlevel%"
popd
exit /b %result%

:build
call "%ROOT%\voice-runtime\build.cmd" || exit /b 1
lib /nologo /machine:x64 /def:"%VICEHOOK_SDK%\ViceHook.def" /out:ViceHook.lib || exit /b 1
%CXX% "%ROOT%\tests\padTest.cpp" || exit /b 1
padTest.exe || exit /b 1
%CXX% "%ROOT%\tests\padFallbackTest.cpp" || exit /b 1
padFallbackTest.exe || exit /b 1
set "snapshots=1"
for %%i in (rows painted parallel garage world) do if not exist "%FIXTURES%\%%i.inc" set "snapshots="
if defined snapshots (
    %CXX% /W4 /DCARREST_TEST_MAP /I"%FIXTURES%" "%ROOT%\tests\tests.cpp" || exit /b 1
    tests.exe || exit /b 1
    %CXX% /DCARREST_TEST_MAP /I"%FIXTURES%" "%ROOT%\tests\wideTests.cpp" || exit /b 1
    wideTests.exe || exit /b 1
) else echo Local map snapshots unavailable. Skipping snapshot tests.
call "%ROOT%\scripts\parkingDataTest.cmd" || exit /b 1
%CXX% /W4 /LD /I"%VICEHOOK_SDK%\inc" "%ROOT%\src\CarRest.cpp" "%RUNTIME%" ViceHook.lib /link /OUT:PullOverRest.asi || exit /b 1
dumpbin /imports PullOverRest.asi > imports.txt || exit /b 1
call "%ROOT%\scripts\simulate.cmd" "%OUT%\PullOverRest.asi" || exit /b 1
if not exist "%ROOT%\release" mkdir "%ROOT%\release" || exit /b 1
copy /y PullOverRest.asi "%ROOT%\release\PullOverRest.asi" >nul || exit /b 1
echo PASS: staged release\PullOverRest.asi
exit /b 0
