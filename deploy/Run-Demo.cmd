@echo off
setlocal
pushd "%~dp0"
flight.exe --hefei --echo < hefei.txt
pause
popd
