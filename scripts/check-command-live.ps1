param([int]$Cycles=4770,[switch]$Ended,[switch]$RecordAudio)
$ErrorActionPreference='Stop'
$repoPath=Split-Path $PSScriptRoot -Parent
Set-Location -LiteralPath $repoPath
$env:BISMARCK_LIVE_ENDED=if($Ended){'1'}else{'0'}
node tools/prepare-command-live.mjs
if($LASTEXITCODE){throw 'Live fixture preparation failed'}
$binPath=Join-Path $repoPath 'tools/binutils/mingw64/bin'
& "$binPath/as.exe" --32 -o build/command-live/bismarck.o build/command-live/bismarck.S
if($LASTEXITCODE){throw 'Live fixture assembly failed'}
& "$binPath/ld.exe" -m i386pe --image-base 0 --section-alignment 1 --file-alignment 1 --disable-reloc-section -T scripts/dos-com.ld -o build/command-live/bismarck.exe build/command-live/bismarck.o
if($LASTEXITCODE){throw 'Live fixture link failed'}
& "$binPath/objcopy.exe" -j .text -O binary build/command-live/bismarck.exe build/command-live/BISMARCK.COM
if($LASTEXITCODE){throw 'Live fixture extraction failed'}
$folderPath=Join-Path $repoPath 'build/command-live'
foreach($file in @('REAL.TRK','REAL.B8','SHOT.B8')){Remove-Item -LiteralPath (Join-Path $folderPath $file) -ErrorAction SilentlyContinue}
$emuPath=Join-Path $repoPath 'tools/dosbox-x/mingw-build/mingw-sdl2/dosbox-x.exe'
$gameCommand=if($RecordAudio){'DX-CAPTURE /-V /A BISMARCK.COM'}else{'BISMARCK.COM'}
New-Item -ItemType Directory (Join-Path $folderPath 'sound') -Force | Out-Null
$argsText='-defaultconf -fastlaunch -exit -nogui -set "machine=cga" -set "cputype=8086" -set "cycles=fixed '+$Cycles+'" -set "sbtype=none" -set "oplmode=none" -set "captures=sound" -set "show recorded filename=false" -c "mount c ." -c "c:" -c "autotype -list > KEYS.TXT" -c "autotype -w 3 -p 4 enter lshift enter rshift enter esc" -c "'+$gameCommand+'" -c "exit"'
$proc=Start-Process -FilePath $emuPath -ArgumentList $argsText -WorkingDirectory $folderPath -WindowStyle Hidden -PassThru
$timer=[Diagnostics.Stopwatch]::StartNew()
while(-not $proc.WaitForExit(1000)){
    $framePath=Join-Path $folderPath 'REAL.B8'
    if((Test-Path $framePath) -and (Get-Item $framePath).Length -eq 16384){
        if(-not $proc.WaitForExit(1000)){Stop-Process -Id $proc.Id -ErrorAction SilentlyContinue}
        break
    }
    if($timer.Elapsed.TotalSeconds -gt 120){throw 'Live timer/keyboard test timed out'}
}
node tools/audit-command-live.mjs $Cycles $env:BISMARCK_LIVE_ENDED
if($LASTEXITCODE){throw 'Live timer/keyboard test failed'}
$suffix=if($Ended){"$Cycles-ended"}else{"$Cycles"}
$resultPath=Join-Path $folderPath "result-$suffix.json"
Copy-Item (Join-Path $folderPath 'result.json') $resultPath -Force
Copy-Item (Join-Path $folderPath 'REAL.TRK') (Join-Path $folderPath "REAL-$suffix.TRK") -Force
Copy-Item (Join-Path $folderPath 'REAL.B8') (Join-Path $folderPath "REAL-$suffix.B8") -Force
