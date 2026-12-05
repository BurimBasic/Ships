param([int]$Cycles=8000)
$ErrorActionPreference = 'Stop'
$repoPath = Split-Path $PSScriptRoot -Parent
Set-Location -LiteralPath $repoPath
$emuPath = Join-Path $repoPath 'tools\dosbox-x\mingw-build\mingw-sdl2\dosbox-x.exe'
if (-not (Test-Path $emuPath)) { throw 'DOSBox-X portable tools are not installed' }
foreach ($name in @('TEST.OUT','RESULT.OUT','STAGE.BIN','DIRTY.BIN','FULL.BIN')) {
    $resultPath = Join-Path $repoPath "build\$name"
    if (Test-Path -LiteralPath $resultPath) { Remove-Item -LiteralPath $resultPath }
}
@'
@echo off
SHIPS.COM /TEST > TEST.OUT
if errorlevel 1 goto fail
echo PASS > RESULT.OUT
SHIPS.COM /VIS
exit
:fail
echo FAIL > RESULT.OUT
exit
'@ | Set-Content build\CHECK.BAT -Encoding ascii
$argsText='-defaultconf -fastlaunch -exit -nogui -set "machine=cga" -set "cputype=8086" -set "cycles=fixed '+$Cycles+'" -c "mount c ." -c "c:" -c "CHECK.BAT"'
$proc = Start-Process -FilePath $emuPath -ArgumentList $argsText -WorkingDirectory (Join-Path $repoPath 'build') -WindowStyle Hidden -PassThru
$timer=[Diagnostics.Stopwatch]::StartNew()
while(-not $proc.WaitForExit(1000)){if($timer.Elapsed.TotalSeconds -gt 600){throw 'DOSBox-X verification exceeded ten minutes'}}
if ((Get-Content build\RESULT.OUT -Raw).Trim() -ne 'PASS') { throw 'DOS /TEST failed' }
if (-not (Select-String -Quiet 'SHIPS /TEST PASS' build\TEST.OUT)) { throw 'Missing current /TEST PASS' }
node tools/audit-campaign-visual.mjs
if ($LASTEXITCODE) { throw 'CGA/AI audit failed' }
Get-FileHash build/SHIPS.COM
$frameCount=((Get-Content build/visual-audit.json -Raw | ConvertFrom-Json).frames.PSObject.Properties | Measure-Object).Count
Write-Output "DOSBox-X CGA/8086 fixed ${Cycles}: /TEST and $frameCount captures PASS"
