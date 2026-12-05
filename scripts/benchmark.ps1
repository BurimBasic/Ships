param([int]$Cycles=240,[int]$Steps=100,[int]$Runs=1,[string]$Label='240-baseline',[string]$BaselineVersion='0.13')
$ErrorActionPreference = 'Stop'
$repoPath = Split-Path $PSScriptRoot -Parent
Set-Location -LiteralPath $repoPath
$binPath = Join-Path $repoPath 'tools\binutils\mingw64\bin'
$emuPath = Join-Path $repoPath 'tools\dosbox-x\mingw-build\mingw-sdl2\dosbox-x.exe'
$baselinePath="build/v$($BaselineVersion.Replace('.',''))-source"
Expand-Archive -LiteralPath "releases/v$BaselineVersion/source-backup.zip" -DestinationPath $baselinePath -Force
$env:SHIPS_BENCH_BASE=$baselinePath
$env:SHIPS_BENCH_STEPS="$Steps"
node tools/prepare-benchmark.mjs
if ($LASTEXITCODE) { throw 'Benchmark preparation failed' }
$timings = @()
$sourceHash=(Get-FileHash build\SHIPS.COM).Hash
foreach ($version in @('old','new')) {
    $relativePath = "build/bench-$version"
    $folderPath = Join-Path $repoPath "build\bench-$version"
    & "$binPath\as.exe" --32 -o "$relativePath/ships.o" "$relativePath/ships.S"
    if ($LASTEXITCODE) { throw 'Benchmark assembly failed' }
    & "$binPath\ld.exe" -m i386pe --image-base 0 --section-alignment 1 --file-alignment 1 --disable-reloc-section -T scripts/dos-com.ld -o "$relativePath/ships.exe" "$relativePath/ships.o"
    if ($LASTEXITCODE) { throw 'Benchmark linking failed' }
    & "$binPath\objcopy.exe" -j .text -O binary "$relativePath/ships.exe" "$relativePath/SHIPS.COM"
    if ($LASTEXITCODE) { throw 'Benchmark extraction failed' }
    for ($run=1;$run -le $Runs;$run++) {
        Remove-Item -LiteralPath (Join-Path $folderPath 'BENCH.BIN') -ErrorAction SilentlyContinue
        $timer = [Diagnostics.Stopwatch]::StartNew()
        $emuArgs='-defaultconf -fastlaunch -exit -nogui -set "machine=cga" -set "cputype=8086" -set "cycles=fixed '+$Cycles+'" -c "mount c ." -c "c:" -c "SHIPS.COM /CAP" -c "exit"'
        $proc = Start-Process -FilePath $emuPath -ArgumentList $emuArgs -WorkingDirectory $folderPath -WindowStyle Hidden -PassThru
        while(-not $proc.WaitForExit(1000)){if($timer.Elapsed.TotalSeconds -gt 240){throw 'Benchmark exceeded four minutes'}}
        $timer.Stop()
        $ticks = [BitConverter]::ToUInt16([IO.File]::ReadAllBytes((Join-Path $folderPath 'BENCH.BIN')),0)
        $result = [PSCustomObject]@{version=$version;cycles=$Cycles;run=$run;simulationSteps=$Steps;presentations=2*$Steps;biosTicks=$ticks;millisecondsPerStep=[Math]::Round(1000*$ticks/18.2065/$Steps,3);presentationsPerSecond=[Math]::Round(2*$Steps*18.2065/$ticks,2);processSeconds=[Math]::Round($timer.Elapsed.TotalSeconds,3)}
        $result | Add-Member sourceBinarySHA256 $sourceHash
        $timings += $result
        $result | Select-Object version,cycles,run,biosTicks,millisecondsPerStep,presentationsPerSecond | Format-Table -AutoSize
    }
}
$timings | ConvertTo-Json | Set-Content "build\benchmark-$Label.json"
