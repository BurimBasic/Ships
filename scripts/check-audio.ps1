param([int]$Cycles=4770,[string[]]$Modes=@('pwm','sb','adlib','morse','pwm-scroll','sb-scroll','hit','hit-sb','carrier-scroll'),[switch]$MeasureOnly)
$ErrorActionPreference = 'Stop'
$repoPath = Split-Path $PSScriptRoot -Parent
Set-Location -LiteralPath $repoPath
$emuPath = Join-Path $repoPath 'tools\dosbox-x\mingw-build\mingw-sdl2\dosbox-x.exe'
foreach ($mode in $Modes) {
    $captureLeaf=if($Cycles -eq 4770){"audio-$mode"}else{"audio-$Cycles-$mode"}
    $capturePath = Join-Path $repoPath "build\$captureLeaf"
    New-Item -ItemType Directory -Path $capturePath -Force | Out-Null
    $isSB = $mode -in @('sb','sb-scroll','hit-sb','carrier-scroll')
    $isHit = $mode -like 'hit*'
    $profile = if ($isSB) { '-set "sbtype=sb2" -set "irq=7" -set "dma=1"' } elseif ($mode -eq 'adlib') { '-set "sbtype=none" -set "oplmode=opl2"' } else { '-set "sbtype=none" -set "oplmode=none"' }
    $testArg = if ($mode -eq 'carrier-scroll') { '/AF' } elseif ($mode -like '*-scroll') { '/AR' } elseif ($isHit) { '/AH' } elseif ($mode -eq 'pwm') { '/AP' } elseif ($mode -eq 'morse') { '/AM' } else { '/AS' }
    $argsText = '-defaultconf -fastlaunch -exit -nogui -set "machine=cga" -set "cputype=8086" -set "cycles=fixed '+$Cycles+'" -set "show recorded filename=false" -set "captures=' + $captureLeaf + '" ' + $profile + ' -c "mount c ." -c "c:" -c "DX-CAPTURE /-V /A SHIPS.COM ' + $testArg + '" -c "exit"'
    $statusPath = Join-Path $repoPath 'build\AUDIO.BIN'
    $startedAt = Get-Date
    if (Test-Path -LiteralPath $statusPath) { Remove-Item -LiteralPath $statusPath }
    $proc = Start-Process -FilePath $emuPath -ArgumentList $argsText -WorkingDirectory (Join-Path $repoPath 'build') -WindowStyle Hidden -PassThru
    $timer=[Diagnostics.Stopwatch]::StartNew()
    while(-not $proc.WaitForExit(1000)){if($timer.Elapsed.TotalSeconds -gt 120){throw "Audio test timed out: $mode"}}
    $data = [IO.File]::ReadAllBytes((Join-Path $repoPath 'build\AUDIO.BIN'))
    $result = [PSCustomObject]@{mode=$mode;sbBase=[BitConverter]::ToUInt16($data,0);pwmSamples=[BitConverter]::ToUInt16($data,2);gameTicks=[BitConverter]::ToUInt16($data,4);playerX=[BitConverter]::ToUInt16($data,6);voiceStillActive=[BitConverter]::ToUInt16($data,8);biosTicks=[BitConverter]::ToUInt16($data,10)}
    $result | Add-Member frameTicks ([BitConverter]::ToUInt16($data,12))
    $result | Add-Member renderedFrames ([BitConverter]::ToUInt16($data,14))
    $result | Add-Member cycles $Cycles
    $recording = Get-ChildItem -LiteralPath $capturePath -Filter '*.wav' | Where-Object { $_.LastWriteTime -ge $startedAt } | Sort-Object LastWriteTime -Descending | Select-Object -First 1
    if (-not $recording -or $recording.Length -lt 10000) { throw "Missing real audio capture: $mode" }
    $result | Add-Member binarySHA256 (Get-FileHash build\SHIPS.COM).Hash
    $result | Add-Member recording $recording.Name
    Copy-Item -LiteralPath (Join-Path $repoPath 'build\AUDIO.BIN') -Destination (Join-Path $capturePath 'AUDIO.BIN') -Force
    $result | ConvertTo-Json | Set-Content (Join-Path $capturePath 'result.json')
    $result | Format-List
    $minimumTicks = if ($isHit) { 5 } else { 15 }
    if ($result.voiceStillActive -ne 0) { throw "Audio failed to finish: $mode" }
    if (-not $MeasureOnly -and ($result.gameTicks -lt $minimumTicks -or (-not $isHit -and $result.playerX -le 400))) { throw "Audio blocked gameplay or failed: $mode" }
    if (-not $MeasureOnly -and $result.gameTicks -lt 0.9*$result.biosTicks) { throw "Audio caused skipped simulation ticks: $mode" }
    if (-not $MeasureOnly -and $mode -like '*-scroll' -and $result.renderedFrames -lt 0.9*$result.frameTicks) { throw 'Presentation skipped more than 10% of its frames' }
    if ($isSB -and $result.sbBase -eq 0) { throw 'SB DMA path was not selected' }
    if (-not $isSB -and $result.sbBase -ne 0) { throw 'Expected PC Speaker path' }
    if (-not $isSB -and $mode -ne 'morse') {
        $phraseId=if($isHit){6}else{0}
        $descriptor=Select-String -LiteralPath src\voice-data.inc -Pattern (" .word voice_data_"+$phraseId+",(\d+)")
        $expectedSamples=([int]$descriptor.Matches[0].Groups[1].Value) -band 0x7fff
        if($result.pwmSamples -ne $expectedSamples){throw 'Speech repeated or was truncated'}
    }
}
if($Cycles -eq 4770 -and $Modes.Count -eq 9){node tools/audit-audio.mjs;if($LASTEXITCODE){throw 'Captured audio signal audit failed'}}
