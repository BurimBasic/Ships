$ErrorActionPreference='Stop'
$repoPath=Split-Path $PSScriptRoot -Parent
$releasePath=Join-Path $repoPath 'releases/bismarck-v0.6'
$expectedHash=((Get-Content -LiteralPath (Join-Path $releasePath 'SHA256SUMS') -Raw).Trim() -split '\s+')[0]
$sourcePath=Join-Path $releasePath 'BISMARCK.COM'
if((Get-FileHash $sourcePath).Hash -ne $expectedHash){throw 'Command release checksum mismatch'}
$playPath=Join-Path $repoPath 'play'
New-Item -ItemType Directory $playPath -Force | Out-Null
$installedPath=Join-Path $playPath 'BISMARCK.COM'
if(Test-Path -LiteralPath $installedPath){
    $backupPath=Join-Path $playPath ('backups/command-'+(Get-Date -Format 'yyyyMMdd-HHmmss'))
    New-Item -ItemType Directory $backupPath -Force | Out-Null
    Copy-Item -LiteralPath $installedPath -Destination (Join-Path $backupPath 'BISMARCK.COM')
}
Copy-Item -LiteralPath $sourcePath -Destination $installedPath -Force
$desktopPath=[Environment]::GetFolderPath('Desktop')
$emuPath=Join-Path $desktopPath 'DOSBox-X/dosbox-x.exe'
if(-not(Test-Path -LiteralPath $emuPath)){throw 'Desktop DOSBox-X missing'}
$shortcutPath=Join-Path $desktopPath 'BISMARCK.lnk'
$shortcut=(New-Object -ComObject WScript.Shell).CreateShortcut($shortcutPath)
$shortcut.TargetPath=$emuPath
$shortcut.WorkingDirectory=$playPath
$shortcut.Arguments='-defaultconf -fastlaunch -set "machine=cga" -set "cputype=8086" -set "cycles=fixed 4770" -c "mount c ." -c "c:" -c "BISMARCK.COM" -c "exit"'
$shortcut.Description='Bismarck Command 0.6 - arrows: aim, Tab: weapon, Enter/Shift: fire, F1-F10: sector, R: retry'
$shortcut.Save()
Remove-Item -LiteralPath (Join-Path $playPath 'COMMAND.OUT') -ErrorAction SilentlyContinue
$proc=Start-Process -FilePath $emuPath -ArgumentList '-defaultconf -fastlaunch -exit -nogui -set "machine=cga" -set "cputype=8086" -set "cycles=fixed 240" -c "mount c ." -c "c:" -c "BISMARCK.COM /TEST > COMMAND.OUT" -c "exit"' -WorkingDirectory $playPath -WindowStyle Hidden -PassThru
$timer=[Diagnostics.Stopwatch]::StartNew()
while(-not $proc.WaitForExit(1000)){if($timer.Elapsed.TotalSeconds -gt 180){throw 'Installed command DOS test timed out'}}
if(-not(Select-String -Quiet 'BISMARCK /TEST PASS' -LiteralPath (Join-Path $playPath 'COMMAND.OUT'))){throw 'Installed command DOS /TEST failed'}
if((Get-FileHash $installedPath).Hash -ne $expectedHash){throw 'Installed command checksum mismatch'}
[PSCustomObject]@{version='Bismarck Command v0.6';sha256=$expectedHash;installedTest='PASS';testCycles=240;launchCycles=4770;shortcut=$shortcutPath} | ConvertTo-Json | Set-Content (Join-Path $playPath 'COMMAND-INSTALL.json')
Write-Output 'Bismarck Command installed, DOS /TEST at 240 PASS; normal launch 4770'
Write-Output $shortcutPath
