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

for %%F in (1000 2000 3000 4000) do (
  for %%J in (false true) do (
    for %%M in (false true) do (
      set "LINKS=1"
      if "%%M"=="true" set "LINKS=4"
      for /L %%R in (0,1,!LAST_REP!) do (
        set "TAG=tap_f%%F_j%%J_m%%M_r%%R"
        echo ==^> !TAG!
        "%BIN%" -u Cmdenv -n ned -f omnetpp.ini -c Base -r %%R ^
          --output-scalar-file="results/!TAG!.sca" ^
          --output-vector-file="results/!TAG!.vec" ^
          --*.manager.flowCount=%%F ^
          --*.manager.jitter=%%J ^
          --*.manager.multiLinkAnomaly=%%M ^
          --*.manager.anomalyLinks=!LINKS!
        if errorlevel 1 exit /b 1
      )
    )
  )
)
python scripts\summarize_scalars.py results > results\summary.csv
python scripts\aggregate_summary.py results\summary.csv > results\summary_agg.csv
echo Wrote results\summary.csv and results\summary_agg.csv
exit /b 0
