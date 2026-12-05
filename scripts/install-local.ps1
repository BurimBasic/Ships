$ErrorActionPreference = 'Stop'
$repoPath = Split-Path $PSScriptRoot -Parent
$releasePath = Join-Path $repoPath 'dist\SHIPS.COM'
$expectedHash = ((Get-Content -LiteralPath (Join-Path $repoPath 'releases\v0.14\SHA256SUMS') -Raw).Trim() -split '\s+')[0]
if ((Get-FileHash -LiteralPath $releasePath).Hash -ne $expectedHash) { throw 'Release checksum mismatch' }
$playPath = Join-Path $repoPath 'play'
New-Item -ItemType Directory -Path $playPath -Force | Out-Null
$installedPath = Join-Path $playPath 'SHIPS.COM'
if (Test-Path -LiteralPath $installedPath) {
    $backupPath = Join-Path $playPath ('backups\' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
    New-Item -ItemType Directory -Path $backupPath -Force | Out-Null
    Copy-Item -LiteralPath $installedPath -Destination (Join-Path $backupPath 'SHIPS.COM')
}
Copy-Item -LiteralPath $releasePath -Destination $installedPath -Force
$desktopPath = [Environment]::GetFolderPath('Desktop')
$emuPath = Join-Path $desktopPath 'DOSBox-X\dosbox-x.exe'
if (-not (Test-Path -LiteralPath $emuPath)) { throw 'Install DOSBox-X on the desktop first' }
$shortcutPath = Join-Path $desktopPath 'SHIPS.lnk'
$shortcut = (New-Object -ComObject WScript.Shell).CreateShortcut($shortcutPath)
$shortcut.TargetPath = $emuPath
$shortcut.WorkingDirectory = $playPath
$shortcut.Arguments = '-defaultconf -fastlaunch -set "machine=cga" -set "cputype=8086" -set "cycles=fixed 4770" -c "mount c ." -c "c:" -c "SHIPS.COM" -c "exit"'
$shortcut.Description = 'SHIPS v0.14 - normal speed - WASD, Shift: gun/rocket, Ctrl: mine, Tab: bot, F1-F10: levels'
$shortcut.Save()
$resultPath = Join-Path $playPath 'TEST.OUT'
if (Test-Path -LiteralPath $resultPath) { Remove-Item -LiteralPath $resultPath }
$proc = Start-Process -FilePath $emuPath -ArgumentList '-defaultconf -fastlaunch -exit -nogui -set "machine=cga" -set "cputype=8086" -set "cycles=fixed 240" -c "mount c ." -c "c:" -c "SHIPS.COM /TEST > TEST.OUT" -c "exit"' -WorkingDirectory $playPath -WindowStyle Hidden -PassThru
$timer=[Diagnostics.Stopwatch]::StartNew()
while(-not $proc.WaitForExit(1000)){if($timer.Elapsed.TotalSeconds -gt 120){throw 'Installed DOS test did not finish'}}
if (-not (Select-String -Quiet 'SHIPS /TEST PASS' -LiteralPath $resultPath)) { throw 'Installed DOS test failed' }
if ((Get-FileHash -LiteralPath $installedPath).Hash -ne $expectedHash) { throw 'Installed checksum mismatch' }
Write-Output 'Installed SHIPS v0.14: normal launch; installed DOS /TEST at 240 cycles PASS, checksum PASS'
Write-Output $shortcutPath
