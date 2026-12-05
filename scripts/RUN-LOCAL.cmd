@echo off
setlocal
cd /d "%~dp0..\play"
set "EMU=%USERPROFILE%\Desktop\DOSBox-X\dosbox-x.exe"
if not exist "%EMU%" set "EMU=%~dp0..\tools\dosbox-x\mingw-build\mingw-sdl2\dosbox-x.exe"
if not exist "%EMU%" (echo DOSBox-X not found & exit /b 1)
"%EMU%" -defaultconf -fastlaunch -set "machine=cga" -set "cputype=8086" -set "cycles=fixed 4770" -c "mount c ." -c "c:" -c "SHIPS.COM" -c "exit"
