@echo off
setlocal
set "CR_NATIVE_A="
set "CR_ENHANCED="
set "CR_CHAT="
set "CR_PAIR="
set "CR_REVERSE="
set "CR_LEFT="
set "CR_CHANGED="
set "CR_STRANGER="
set "CR_MISSING="
set "CR_BIKE="
set "CR_BMX="
set "CR_SCOOTER="
set "CR_NORMAL="
set "CR_QUIET="
set "CR_RETRY="
set "CR_NOCLAIM="
set "CR_BAYS="
set "CR_LOST="
set "CR_OWNED="
set "CR_PROJECT="
set "CR_NONE="
set "CR_THIN="
set "CR_SURFACE="
set "CR_STREAM="
set "CR_BENCH="
set "CR_REFUSE="
set "CR_VISIBLE="
set "CR_TIMEOUT="
set "CR_UNAVAILABLE="
set "CARREST_OVERNIGHT="
set "CARREST_PARTIAL_HUD="
set "CARREST_MIDNIGHT="
set "CARREST_MENU="
set "CARREST_FAST="
set "CARREST_DROP="
set "CARREST_EVENING="
set "CARREST_LAPSE="
set "CARREST_PREVIEW="
set "CARREST_FAIL="
set "CARREST_SIM_AGE="
set "CR_PUBLIC=1"
sim.exe "%GAME_ROOT%\game_scarlett_master.exe" || exit /b 1
set "CARREST_MENU="
set "CR_PUBLIC="
set "CARREST_RETURN_FAIL=1"
sim.exe "%GAME_ROOT%\game_scarlett_master.exe" || exit /b 1
set "CARREST_RETURN_FAIL="
sim.exe "%GAME_ROOT%\game_scarlett_master.exe" || exit /b 1
set "CARREST_SIM_AGE=1"
sim.exe "%GAME_ROOT%\game_scarlett_master.exe" || exit /b 1

set "CARREST_SIM_AGE="
set "CARREST_PREVIEW=1"
sim.exe "%GAME_ROOT%\game_scarlett_master.exe" || exit /b 1
set "CARREST_PREVIEW="
set "CARREST_FAIL=1"
sim.exe "%GAME_ROOT%\game_scarlett_master.exe" || exit /b 1

set "CARREST_FAIL="
set "CARREST_PREVIEW=1"
set "CARREST_LAPSE=1"
sim.exe "%GAME_ROOT%\game_scarlett_master.exe" || exit /b 1

set "CARREST_LAPSE="
set "CARREST_PREVIEW="
set "CARREST_EVENING=1"
sim.exe "%GAME_ROOT%\game_scarlett_master.exe" || exit /b 1

set "CARREST_EVENING="
set "CARREST_DROP=1"
sim.exe "%GAME_ROOT%\game_scarlett_master.exe" || exit /b 1

set "CARREST_DROP="
set "CARREST_FAST=1"
sim.exe "%GAME_ROOT%\game_scarlett_master.exe" || exit /b 1

set "CARREST_FAST="
for %%i in (1 2 3 4 5 6) do (
    set "CARREST_MENU=%%i"
    sim.exe "%GAME_ROOT%\game_scarlett_master.exe" || exit /b 1
)

set "CARREST_MENU=4"
set "CARREST_MIDNIGHT=1"
sim.exe "%GAME_ROOT%\game_scarlett_master.exe" || exit /b 1

set "CARREST_MIDNIGHT="
set "CARREST_MENU=1"
set "CARREST_PARTIAL_HUD=1"
sim.exe "%GAME_ROOT%\game_scarlett_master.exe" || exit /b 1

set "CARREST_PARTIAL_HUD="
set "CARREST_MENU=3"
set "CARREST_OVERNIGHT=1"
sim.exe "%GAME_ROOT%\game_scarlett_master.exe" || exit /b 1

for %%i in (CR_VISIBLE CR_TIMEOUT CR_UNAVAILABLE CR_REFUSE CR_NONE CR_SURFACE CR_THIN CR_STREAM CR_BENCH CR_BAYS CR_LOST CR_PROJECT CR_OWNED CR_RETRY CR_NOCLAIM CR_QUIET CR_NORMAL) do (
    set "%%i=1"
    sim.exe "%GAME_ROOT%\game_scarlett_master.exe"
    if not errorlevel 0 exit /b 1
    if errorlevel 1 exit /b 1
    set "%%i="
)

set "CARREST_MENU="
set "CARREST_OVERNIGHT="
for %%i in (CR_BIKE CR_BMX CR_SCOOTER) do (
    set "%%i=1"
    sim.exe "%GAME_ROOT%\game_scarlett_master.exe"
    if not errorlevel 0 exit /b 1
    if errorlevel 1 exit /b 1
    set "%%i="
)

set "CARREST_MENU=3"
for %%i in (CR_CHAT CR_PAIR CR_REVERSE CR_LEFT CR_CHANGED CR_STRANGER CR_MISSING) do (
    set "%%i=1"
    sim.exe "%GAME_ROOT%\game_scarlett_master.exe"
    if not errorlevel 0 exit /b 1
    if errorlevel 1 exit /b 1
    set "%%i="
)

set "CR_PAIR=1"
set "CARREST_RETURN_FAIL=1"
sim.exe "%GAME_ROOT%\game_scarlett_master.exe"
if not errorlevel 0 exit /b 1
if errorlevel 1 exit /b 1


set "CARREST_RETURN_FAIL="
set "CR_PAIR="
set "CR_NATIVE_A=1"
for %%i in (1 2 3 4 5 6) do (
    set "CARREST_MENU=%%i"
    sim.exe "%GAME_ROOT%\game_scarlett_master.exe"
    if not errorlevel 0 exit /b 1
    if errorlevel 1 exit /b 1
)
exit /b 0
