@echo off
setlocal EnableExtensions EnableDelayedExpansion
call "%~dp0env_windows.cmd"
set "ROOT=%~dp0.."
cd /d "%ROOT%"
if not exist results mkdir results
if "%REPEAT_COUNT%"=="" set "REPEAT_COUNT=100"
set /a LAST_REP=%REPEAT_COUNT%-1
set "BIN=%ROOT%\src\tapsketchsim.exe"
if not exist "%BIN%" (
  call "%ROOT%\scripts\build_windows.cmd"
  if errorlevel 1 exit /b 1
)
for %%W in (256 512 768 1024 1280) do (
  for /L %%R in (0,1,!LAST_REP!) do (
    set "TAG=memory_w%%W_r%%R"
    echo ==^> !TAG!
    "%BIN%" -u Cmdenv -n ned -f omnetpp.ini -c Base -r %%R ^
      --output-scalar-file="results/!TAG!.sca" ^
      --output-vector-file="results/!TAG!.vec" ^
      --*.manager.flowCount=4000 ^
      --*.manager.jitter=true ^
      --*.manager.multiLinkAnomaly=true ^
      --*.manager.anomalyLinks=4 ^
      --*.manager.sketchDepth=3 ^
      --*.manager.sketchWidth=%%W
    if errorlevel 1 exit /b 1
  )
)
python scripts\summarize_scalars.py results\memory_*.sca > results\memory_summary.csv
echo Wrote results\memory_summary.csv
exit /b 0
