param([int[]]$Cycles=@(240,4770))
$ErrorActionPreference='Stop'
$repoPath=Split-Path $PSScriptRoot -Parent
Set-Location -LiteralPath $repoPath
$emuPath=Join-Path $repoPath 'tools\dosbox-x\mingw-build\mingw-sdl2\dosbox-x.exe'
foreach($cycleCount in $Cycles){
    $folderPath=Join-Path $repoPath "build\sfx-check-$cycleCount"
    $capturePath=Join-Path $folderPath 'sound'
    New-Item -ItemType Directory -Path $capturePath -Force | Out-Null
    Copy-Item build\SHIPS.COM (Join-Path $folderPath 'SHIPS.COM') -Force
    $startedAt=Get-Date
    $argsText='-defaultconf -fastlaunch -exit -nogui -set "machine=cga" -set "cputype=8086" -set "cycles=fixed '+$cycleCount+'" -set "sbtype=none" -set "oplmode=none" -set "captures=sound" -set "show recorded filename=false" -c "mount c ." -c "c:" -c "DX-CAPTURE /-V /A SHIPS.COM /AE" -c "exit"'
    $proc=Start-Process -FilePath $emuPath -ArgumentList $argsText -WorkingDirectory $folderPath -WindowStyle Hidden -PassThru
    $timer=[Diagnostics.Stopwatch]::StartNew()
    while(-not $proc.WaitForExit(1000)){if($timer.Elapsed.TotalSeconds -gt 120){throw 'SFX capture timed out'}}
    $b=[IO.File]::ReadAllBytes((Join-Path $folderPath 'SFX.BIN'))
    $recording=Get-ChildItem $capturePath -Filter '*.wav' | Where-Object LastWriteTime -ge $startedAt | Sort-Object LastWriteTime -Descending | Select-Object -First 1
    if(-not $recording -or $recording.Length -lt 10000){throw 'Missing actual SFX capture'}
    $result=[PSCustomObject]@{cycles=$cycleCount;frameTicks=[BitConverter]::ToUInt16($b,0);gameTicks=[BitConverter]::ToUInt16($b,2);events=$b[4];pending=$b[5];effectSteps=[BitConverter]::ToUInt16($b,6);biosTicks=[BitConverter]::ToUInt16($b,8);playerX=[BitConverter]::ToUInt16($b,10);renderedFrames=[BitConverter]::ToUInt16($b,12);recording=$recording.Name;sha256=(Get-FileHash (Join-Path $folderPath 'SHIPS.COM')).Hash}
    $result | ConvertTo-Json | Set-Content (Join-Path $folderPath 'result.json')
    $result | Format-List
    if($result.events -ne 9 -or $result.pending -ne 0 -or $result.effectSteps -ne 54 -or $result.playerX -le 400){throw 'SFX event/timer/movement check failed'}
    if([Math]::Abs($result.frameTicks-2*$result.biosTicks) -gt 3){throw 'SFX changed frame/BIOS timing'}
}
if($Cycles -contains 240 -and $Cycles -contains 4770){node tools/audit-sfx.mjs;if($LASTEXITCODE){throw 'SFX signal audit failed'}}
