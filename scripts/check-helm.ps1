$ErrorActionPreference = 'Stop'
$repoPath = Split-Path $PSScriptRoot -Parent
Set-Location -LiteralPath $repoPath
$emuPath = Join-Path $repoPath 'tools\dosbox-x\mingw-build\mingw-sdl2\dosbox-x.exe'
foreach($name in @('PILOT.BIN','PILOT.TRK','SCROLL.TRK','PHASE2.BIN')) { Remove-Item -LiteralPath (Join-Path $repoPath "build\$name") -ErrorAction SilentlyContinue }
$proc=Start-Process -FilePath $emuPath -ArgumentList '-defaultconf -fastlaunch -exit -nogui -set "machine=cga" -set "cputype=8086" -set "cycles=fixed 8000" -c "mount c ." -c "c:" -c "SHIPS.COM /BOT" -c "SHIPS.COM /SCROLL" -c "exit"' -WorkingDirectory (Join-Path $repoPath 'build') -WindowStyle Hidden -PassThru
if(-not $proc.WaitForExit(45000)){throw 'Pilot/scroll diagnostic timed out'}
node tools/audit-helm.mjs
if($LASTEXITCODE){throw 'Pilot/camera audit failed'}
