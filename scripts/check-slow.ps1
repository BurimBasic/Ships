param([int]$Cycles=240)
$ErrorActionPreference='Stop'
$repoPath=Split-Path $PSScriptRoot -Parent
Set-Location -LiteralPath $repoPath
$emuPath=Join-Path $repoPath 'tools\dosbox-x\mingw-build\mingw-sdl2\dosbox-x.exe'
$folderPath=Join-Path $repoPath "build\slow-$Cycles"
New-Item -ItemType Directory $folderPath -Force | Out-Null
Copy-Item build\SHIPS.COM (Join-Path $folderPath 'SHIPS.COM') -Force
$argsText='-defaultconf -fastlaunch -exit -nogui -set "machine=cga" -set "cputype=8086" -set "cycles=fixed '+$Cycles+'" -c "mount c ." -c "c:" -c "SHIPS.COM /BOT" -c "exit"'
$timer=[Diagnostics.Stopwatch]::StartNew()
$proc=Start-Process -FilePath $emuPath -ArgumentList $argsText -WorkingDirectory $folderPath -WindowStyle Hidden -PassThru
while(-not $proc.WaitForExit(1000)){if($timer.Elapsed.TotalSeconds -gt 900){throw '240-cycle full wave exceeded 15 minutes'}}
$b=[IO.File]::ReadAllBytes((Join-Path $folderPath 'PILOT.BIN'))
$result=[PSCustomObject]@{cycles=$Cycles;ticks=[BitConverter]::ToUInt16($b,0);sunk=$b[2];lives=$b[3];base=$b[4];state=$b[5];wallSeconds=[Math]::Round($timer.Elapsed.TotalSeconds,2);binarySHA256=(Get-FileHash (Join-Path $folderPath 'SHIPS.COM')).Hash}
$result | ConvertTo-Json | Set-Content (Join-Path $folderPath 'result.json')
$result | Format-List
if($result.state -ne 2 -or $result.sunk -ne 6 -or $result.lives -eq 0 -or $result.base -eq 0){throw 'Real first wave failed at 240 cycles'}
