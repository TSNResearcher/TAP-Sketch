@echo off
setlocal EnableExtensions EnableDelayedExpansion
call "%~dp0env_windows.cmd"
set "ROOT=%~dp0.."
cd /d "%ROOT%"

where opp_makemake >nul 2>nul
if errorlevel 1 (
  echo ERROR: opp_makemake not found.
  echo Start an OMNeT++ command shell, or set OMNETPP_ROOT before running this script.
  exit /b 1
)

echo Building TAP-Sketch with OMNeT++ tools from PATH.
cd /d "%ROOT%\src"
del /q *_m.cc *_m.h 2>nul
if exist out rmdir /s /q out
opp_makemake -f -o tapsketchsim

set "MAKECMD="
where mingw32-make >nul 2>nul && set "MAKECMD=mingw32-make"
if "%MAKECMD%"=="" where make >nul 2>nul && set "MAKECMD=make"
if "%MAKECMD%"=="" (
  echo ERROR: neither mingw32-make nor make was found in PATH.
  exit /b 1
)

if "%JOBS%"=="" set "JOBS=4"
%MAKECMD% MODE=release -j%JOBS%
if errorlevel 1 exit /b 1

if exist tapsketchsim.exe (
  echo Build OK: %ROOT%\src\tapsketchsim.exe
) else (
  echo Build completed; executable name may be tapsketchsim depending on shell/toolchain.
)
exit /b 0
