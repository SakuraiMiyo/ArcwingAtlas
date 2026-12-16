@echo off
setlocal
pushd "%~dp0"
echo Open http://127.0.0.1:8820/ in a browser. Keep this terminal open.
flight_server.exe www/data/flight.sqlite www 8820
if errorlevel 1 pause
popd
