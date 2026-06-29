@echo off
setlocal EnableExtensions EnableDelayedExpansion
call "%~dp0env_windows.cmd"
set "ROOT=%~dp0.."
cd /d "%ROOT%"
if not exist results mkdir results

if "%CONFIG%"=="" set "CONFIG=Base"
if "%FLOWS%"=="" set "FLOWS=1000"
if "%JITTER%"=="" set "JITTER=false"
if "%MULTI%"=="" set "MULTI=false"
if "%ANOMALY_LINKS%"=="" set "ANOMALY_LINKS=1"
if "%REPETITION%"=="" set "REPETITION=0"

set "BIN=%ROOT%\src\tapsketchsim.exe"
if not exist "%BIN%" (
  call "%ROOT%\scripts\build_windows.cmd"
  if errorlevel 1 exit /b 1
)
set "OUTTAG=tap_f%FLOWS%_j%JITTER%_m%MULTI%_r%REPETITION%"
"%BIN%" -u Cmdenv -n ned -f omnetpp.ini -c "%CONFIG%" -r %REPETITION% ^
  --output-scalar-file="results/%OUTTAG%.sca" ^
  --output-vector-file="results/%OUTTAG%.vec" ^
  --*.manager.flowCount=%FLOWS% ^
  --*.manager.jitter=%JITTER% ^
  --*.manager.multiLinkAnomaly=%MULTI% ^
  --*.manager.anomalyLinks=%ANOMALY_LINKS%
exit /b %ERRORLEVEL%
