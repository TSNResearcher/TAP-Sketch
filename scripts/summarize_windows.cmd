@echo off
setlocal EnableExtensions
call "%~dp0env_windows.cmd"
set "ROOT=%~dp0.."
cd /d "%ROOT%"
if not exist results mkdir results
python scripts\summarize_scalars.py results > results\summary.csv
python scripts\aggregate_summary.py results\summary.csv > results\summary_agg.csv
echo Wrote results\summary.csv and results\summary_agg.csv
exit /b %ERRORLEVEL%
