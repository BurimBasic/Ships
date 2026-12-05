param([string]$ToolchainPath = '')
$ErrorActionPreference = 'Stop'
$repoPath = Split-Path $PSScriptRoot -Parent
Set-Location -LiteralPath $repoPath
$binPath = Join-Path $repoPath 'tools\binutils\mingw64\bin'
if ($ToolchainPath) { $binPath = $ToolchainPath }
New-Item -ItemType Directory build -Force | Out-Null
if (Test-Path -LiteralPath build\SHIPS.COM) { Remove-Item -LiteralPath build\SHIPS.COM }
& "$binPath\as.exe" --32 -o build/ships.o src/ships.S
if ($LASTEXITCODE) { throw 'Assembly failed' }
& "$binPath\ld.exe" -m i386pe --image-base 0 --section-alignment 1 --file-alignment 1 --disable-reloc-section -T scripts/dos-com.ld -o build/ships.exe build/ships.o
if ($LASTEXITCODE) { throw 'Link failed' }
& "$binPath\objcopy.exe" -j .text -O binary build/ships.exe build/SHIPS.COM
if ($LASTEXITCODE) { throw 'COM extraction failed' }
# The PE linker rounds .text to an even size; the explicit end label excludes padding.
$endLine = & "$binPath\nm.exe" build/ships.exe | Select-String ' T image_end$'
if (-not $endLine) { throw 'Missing image_end symbol' }
$imageLength = [Convert]::ToInt32(($endLine.ToString() -split '\s+')[0],16) - 0x100
$bytes = [IO.File]::ReadAllBytes((Join-Path $repoPath 'build\SHIPS.COM'))
if ($imageLength -ge 57344 -or $imageLength -le 0) { throw 'COM exceeds 56 KiB budget' }
[IO.File]::WriteAllBytes((Join-Path $repoPath 'build\SHIPS.COM'),[byte[]]$bytes[0..($imageLength-1)])
Get-FileHash build/SHIPS.COM -Algorithm SHA256
Write-Output "8086 COM: $imageLength bytes"
