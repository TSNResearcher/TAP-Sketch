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
for %%T in (500 1000 1500 2000 2500 3000 3500 4000 4500 5000) do (
  for /L %%R in (0,1,!LAST_REP!) do (
    set "TAG=threshold_%%T_r%%R"
    echo ==^> !TAG!
    "%BIN%" -u Cmdenv -n ned -f omnetpp.ini -c Base -r %%R ^
      --output-scalar-file="results/!TAG!.sca" ^
      --output-vector-file="results/!TAG!.vec" ^
      --*.manager.flowCount=4000 ^
      --*.manager.jitter=true ^
      --*.manager.multiLinkAnomaly=true ^
      --*.manager.anomalyLinks=4 ^
      --*.manager.anomalyThresholdUs=%%T
    if errorlevel 1 exit /b 1
  )
)
python scripts\summarize_scalars.py results\threshold_*.sca > results\threshold_summary.csv
echo Wrote results\threshold_summary.csv
exit /b 0
