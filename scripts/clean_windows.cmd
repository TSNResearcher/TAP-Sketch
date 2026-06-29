@echo off
setlocal EnableExtensions
call "%~dp0env_windows.cmd"
set "ROOT=%~dp0.."
cd /d "%ROOT%"
set "MAKECMD="
where mingw32-make >nul 2>nul && set "MAKECMD=mingw32-make"
if "%MAKECMD%"=="" where make >nul 2>nul && set "MAKECMD=make"
if exist src\Makefile if not "%MAKECMD%"=="" %MAKECMD% -C src clean
if exist src\Makefile del /q src\Makefile
if exist src\Makefile.inc del /q src\Makefile.inc
if exist src\*_m.cc del /q src\*_m.cc
if exist src\*_m.h del /q src\*_m.h
if exist src\tapsketchsim.exe del /q src\tapsketchsim.exe
if exist src\tapsketchsim_dbg.exe del /q src\tapsketchsim_dbg.exe
if exist src\tapsketchsim del /q src\tapsketchsim
if exist src\tapsketchsim_dbg del /q src\tapsketchsim_dbg
echo Clean finished.
exit /b 0
