@echo off
set "ROOT=%~dp0.."
for %%d in ("%ROOT%") do set "ROOT=%%~fd"
if not defined GAME_ROOT for %%d in ("%ROOT%\..") do set "GAME_ROOT=%%~fd"
if not defined VICEHOOK_SDK set "VICEHOOK_SDK=%GAME_ROOT%\Kerosene-local\sdk\vicehook"
if not defined VSCMD_VER if not defined VCVARS64 (
    for /f "usebackq delims=" %%v in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VCVARS64=%%v\VC\Auxiliary\Build\vcvars64.bat"
)
if not defined VSCMD_VER if not defined VCVARS64 (
    echo Open an x64 developer prompt or set VCVARS64 to vcvars64.bat. 1>&2
    exit /b 1
)
if not defined VSCMD_VER call "%VCVARS64%" || exit /b 1
set "OUT=%ROOT%\build"
set "FIXTURES=%ROOT%\local\fixtures"
set "RUNTIME=%ROOT%\voice-runtime\target\release\carrest_voice.lib"
set "CXX=cl /nologo /EHsc /std:c++17 /O2 /MT"
if not exist "%OUT%" mkdir "%OUT%" || exit /b 1
exit /b 0
