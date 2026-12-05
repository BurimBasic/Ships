param([int]$Cycles=4770,[ValidateRange(1,10)][int]$Level=1,[switch]$Tactics)
$ErrorActionPreference='Stop'
$repoPath=Split-Path $PSScriptRoot -Parent
Set-Location -LiteralPath $repoPath
$suffix=if($Tactics){'tactics'}else{"level$Level"}
$folderPath=Join-Path $repoPath "build/command-wave-$Cycles-$suffix"
New-Item -ItemType Directory $folderPath -Force | Out-Null
Copy-Item build/bismarck/BISMARCK.COM (Join-Path $folderPath 'BISMARCK.COM') -Force
$emuPath=Join-Path $repoPath 'tools/dosbox-x/mingw-build/mingw-sdl2/dosbox-x.exe'
$levelArg=if($Tactics){'T'}else{"$Level"}
$argsText='-defaultconf -fastlaunch -exit -nogui -set "machine=cga" -set "cputype=8086" -set "cycles=fixed '+$Cycles+'" -c "mount c ." -c "c:" -c "BISMARCK.COM /AUTO '+$levelArg+'" -c "exit"'
$proc=Start-Process -FilePath $emuPath -ArgumentList $argsText -WorkingDirectory $folderPath -WindowStyle Hidden -PassThru
$timer=[Diagnostics.Stopwatch]::StartNew()
while(-not $proc.WaitForExit(1000)){if($timer.Elapsed.TotalSeconds -gt 600){throw 'Command wave timed out'}}
$b=[IO.File]::ReadAllBytes((Join-Path $folderPath 'WAVE.BIN'))
$result=[PSCustomObject]@{cycles=$Cycles;steps=[BitConverter]::ToUInt16($b,0);sunk=$b[2];hull=$b[3];state=$b[4];spawned=$b[5];wallSeconds=[Math]::Round($timer.Elapsed.TotalSeconds,2);sha256=(Get-FileHash (Join-Path $folderPath 'BISMARCK.COM')).Hash}
$result | ConvertTo-Json | Set-Content (Join-Path $folderPath 'result.json')
$result | Format-List
node tools/audit-command-wave.mjs $folderPath $suffix
if($LASTEXITCODE){throw 'Command full-wave audit failed'}
