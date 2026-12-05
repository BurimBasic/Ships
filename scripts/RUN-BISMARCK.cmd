@echo off
cd /d "%~dp0..\play"
"%USERPROFILE%\Desktop\DOSBox-X\dosbox-x.exe" -defaultconf -fastlaunch -set "machine=cga" -set "cputype=8086" -set "cycles=fixed 4770" -c "mount c ." -c "c:" -c "BISMARCK.COM" -c "exit"
