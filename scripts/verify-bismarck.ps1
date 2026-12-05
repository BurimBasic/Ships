param([int]$Cycles=4770)
$ErrorActionPreference='Stop'
$repoPath=Split-Path $PSScriptRoot -Parent
Set-Location -LiteralPath $repoPath
$emuPath=Join-Path $repoPath 'tools/dosbox-x/mingw-build/mingw-sdl2/dosbox-x.exe'
$folderPath=Join-Path $repoPath 'build/bismarck'
foreach($name in @('TEST.OUT','RESULT.OUT','STAGE.BIN','FULL.BIN')){Remove-Item -LiteralPath (Join-Path $folderPath $name) -ErrorAction SilentlyContinue}
@'
@echo off
BISMARCK.COM /TEST > TEST.OUT
if errorlevel 1 goto fail
echo PASS > RESULT.OUT
BISMARCK.COM /VIS
exit
:fail
echo FAIL > RESULT.OUT
exit
'@ | Set-Content (Join-Path $folderPath 'CHECK.BAT') -Encoding ascii
$argsText='-defaultconf -fastlaunch -exit -nogui -set "machine=cga" -set "cputype=8086" -set "cycles=fixed '+$Cycles+'" -c "mount c ." -c "c:" -c "CHECK.BAT"'
$timer=[Diagnostics.Stopwatch]::StartNew()
$proc=Start-Process -FilePath $emuPath -ArgumentList $argsText -WorkingDirectory $folderPath -WindowStyle Hidden -PassThru
while(-not $proc.WaitForExit(1000)){if($timer.Elapsed.TotalSeconds -gt 300){throw 'Command verification timed out'}}
if(-not (Select-String -LiteralPath (Join-Path $folderPath 'TEST.OUT') -Quiet 'BISMARCK /TEST PASS')){throw 'Command DOS /TEST failed'}
Get-Content (Join-Path $folderPath 'TEST.OUT')
node tools/audit-command.mjs $folderPath
if($LASTEXITCODE){throw 'Command visual audit failed'}
Get-FileHash (Join-Path $folderPath 'BISMARCK.COM')
$evidencePath=Join-Path $repoPath "build/command-visual-$Cycles"
New-Item -ItemType Directory $evidencePath -Force | Out-Null
Get-ChildItem -LiteralPath $folderPath -File | Where-Object {$_.Extension -in @('.BIN','.OUT','.json','.COM')} | Copy-Item -Destination $evidencePath -Force
[PSCustomObject]@{cycles=$Cycles;test='PASS';sha256=(Get-FileHash (Join-Path $folderPath 'BISMARCK.COM')).Hash;wallSeconds=[Math]::Round($timer.Elapsed.TotalSeconds,2);frames=58} | ConvertTo-Json | Set-Content (Join-Path $evidencePath 'verification.json')
