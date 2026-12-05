$ErrorActionPreference = 'Stop'
$repoPath = Split-Path $PSScriptRoot -Parent
Set-Location -LiteralPath $repoPath
$emuPath = Join-Path $repoPath 'tools\dosbox-x\mingw-build\mingw-sdl2\dosbox-x.exe'
$failures = @()
foreach ($level in @(7,8,9,5,10)) {
    $folderPath = Join-Path $repoPath "build\qa-level$level"
    New-Item -ItemType Directory -Path $folderPath -Force | Out-Null
    Copy-Item -LiteralPath build\SHIPS.COM -Destination (Join-Path $folderPath 'SHIPS.COM') -Force
    Remove-Item -LiteralPath (Join-Path $folderPath 'TRACE.BIN') -ErrorAction SilentlyContinue
    $mode = if ($level -eq 10) { '/CX' } else { "/C$level" }
    $argsText = '-defaultconf -fastlaunch -exit -nogui -set "machine=cga" -set "cputype=8086" -set "cycles=fixed 8000" -c "mount c ." -c "c:" -c "SHIPS.COM ' + $mode + '" -c "exit"'
    $proc = Start-Process -FilePath $emuPath -ArgumentList $argsText -WorkingDirectory $folderPath -WindowStyle Hidden -PassThru
    if (-not $proc.WaitForExit(45000)) { throw "Navigation test timed out: level $level" }
    $auditOutput = node tools/audit-campaign.mjs "build/qa-level$level" $level
    $auditExit = $LASTEXITCODE
    $audit = Get-Content (Join-Path $folderPath 'audit.json') -Raw | ConvertFrom-Json
    [PSCustomObject]@{level=$level;frames=$audit.frames;ships=$audit.maxConcurrent;overlaps=$audit.overlaps;terrain=$audit.terrainIntrusions;longestStop=($audit.movement.longestStop | Measure-Object -Maximum).Maximum} | Format-Table -AutoSize
    if ($auditExit) { $failures += $level }
}
if ($failures.Count) { throw ('Campaign navigation failed: ' + ($failures -join ',')) }
