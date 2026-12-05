param([int]$Cycles=240,[int]$Runs=1)
$ErrorActionPreference='Stop'
$repoPath=Split-Path $PSScriptRoot -Parent
Set-Location -LiteralPath $repoPath
$emuPath=Join-Path $repoPath 'tools/dosbox-x/mingw-build/mingw-sdl2/dosbox-x.exe'
$results=@()
foreach($mode in @('dirty','full')){
    $folderPath=Join-Path $repoPath "build/command-bench-$Cycles-$mode"
    New-Item -ItemType Directory $folderPath -Force | Out-Null
    Copy-Item build/bismarck/BISMARCK.COM (Join-Path $folderPath 'BISMARCK.COM') -Force
    for($run=1;$run -le $Runs;$run++){
        Remove-Item -LiteralPath (Join-Path $folderPath 'BENCH.BIN') -ErrorAction SilentlyContinue
        $commandOption=if($mode -eq 'full'){'/PF'}else{'/P'}
        $argsText='-defaultconf -fastlaunch -exit -nogui -set "machine=cga" -set "cputype=8086" -set "cycles=fixed '+$Cycles+'" -c "mount c ." -c "c:" -c "BISMARCK.COM '+$commandOption+'" -c "exit"'
        $proc=Start-Process -FilePath $emuPath -ArgumentList $argsText -WorkingDirectory $folderPath -WindowStyle Hidden -PassThru
        $timer=[Diagnostics.Stopwatch]::StartNew()
        while(-not $proc.WaitForExit(1000)){if($timer.Elapsed.TotalSeconds -gt 300){throw 'Command benchmark timed out'}}
        $ticks=[BitConverter]::ToUInt16([IO.File]::ReadAllBytes((Join-Path $folderPath 'BENCH.BIN')),0)
        $results += [PSCustomObject]@{mode=$mode;cycles=$Cycles;run=$run;steps=200;presentations=200;biosTicks=$ticks;msPerFrame=[Math]::Round(1000*$ticks/18.2065/200,3);fps=[Math]::Round(200*18.2065/$ticks,2);sha256=(Get-FileHash (Join-Path $folderPath 'BISMARCK.COM')).Hash}
    }
}
$dirtyHash=(Get-FileHash "build/command-bench-$Cycles-dirty/BENCH.B8").Hash
$fullHash=(Get-FileHash "build/command-bench-$Cycles-full/BENCH.B8").Hash
if($dirtyHash -ne $fullHash){throw 'Dirty/full benchmark frames differ'}
$results | ConvertTo-Json | Set-Content "build/command-benchmark-$Cycles.json"
$results | Format-Table mode,cycles,run,biosTicks,msPerFrame,fps
