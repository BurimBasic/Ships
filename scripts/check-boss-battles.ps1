$ErrorActionPreference='Stop'
$repoPath=Split-Path $PSScriptRoot -Parent
Set-Location -LiteralPath $repoPath
$emuPath=Join-Path $repoPath 'tools\dosbox-x\mingw-build\mingw-sdl2\dosbox-x.exe'
foreach($levelNumber in @(5,10)){
    $folderPath=Join-Path $repoPath "build\battle-level$levelNumber"
    New-Item -ItemType Directory $folderPath -Force | Out-Null
    Copy-Item build\SHIPS.COM (Join-Path $folderPath 'SHIPS.COM') -Force
    $mode=if($levelNumber -eq 5){'/B5'}else{'/BX'}
    $argsText='-defaultconf -fastlaunch -exit -nogui -set "machine=cga" -set "cputype=8086" -set "cycles=fixed 8000" -c "mount c ." -c "c:" -c "SHIPS.COM '+$mode+'" -c "exit"'
    $proc=Start-Process -FilePath $emuPath -ArgumentList $argsText -WorkingDirectory $folderPath -WindowStyle Hidden -PassThru
    if(-not $proc.WaitForExit(45000)){throw 'Boss battle timed out'}
    $data=[IO.File]::ReadAllBytes((Join-Path $folderPath 'PILOT.BIN'))
    $result=[PSCustomObject]@{level=$data[12];ticks=[BitConverter]::ToUInt16($data,0);sunk=$data[2];lives=$data[3];base=$data[4];state=$data[5];bossHP=$data[13];sha256=(Get-FileHash (Join-Path $folderPath 'SHIPS.COM')).Hash}
    $result | ConvertTo-Json | Set-Content (Join-Path $folderPath 'result.json')
    $result | Format-List
}
