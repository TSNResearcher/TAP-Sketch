@echo off
rem Shared Windows environment helper for OMNeT++.
rem Set OMNETPP_ROOT before calling scripts if OMNeT++ tools are not already in PATH.
if "%OMNETPP_ROOT%"=="" goto :done

if exist "%OMNETPP_ROOT%\bin" set "PATH=%OMNETPP_ROOT%\bin;%PATH%"
if exist "%OMNETPP_ROOT%\tools\win32.x86_64\usr\bin" set "PATH=%OMNETPP_ROOT%\tools\win32.x86_64\usr\bin;%PATH%"
if exist "%OMNETPP_ROOT%\tools\win32.x86_64\mingw64\bin" set "PATH=%OMNETPP_ROOT%\tools\win32.x86_64\mingw64\bin;%PATH%"
if exist "%OMNETPP_ROOT%\tools\win64\usr\bin" set "PATH=%OMNETPP_ROOT%\tools\win64\usr\bin;%PATH%"
if exist "%OMNETPP_ROOT%\tools\win64\mingw64\bin" set "PATH=%OMNETPP_ROOT%\tools\win64\mingw64\bin;%PATH%"

:done
exit /b 0
