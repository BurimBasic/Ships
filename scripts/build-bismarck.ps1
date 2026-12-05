$ErrorActionPreference='Stop'
$repoPath=Split-Path $PSScriptRoot -Parent
Set-Location -LiteralPath $repoPath
New-Item -ItemType Directory build/bismarck -Force | Out-Null
node tools/generate-command.mjs
if($LASTEXITCODE){throw 'Command asset generation failed'}
$binPath=Join-Path $repoPath 'tools/binutils/mingw64/bin'
& "$binPath/as.exe" --32 -o build/bismarck/bismarck.o src/bismarck.S
if($LASTEXITCODE){throw '8086 assembly failed'}
& "$binPath/ld.exe" -m i386pe --image-base 0 --section-alignment 1 --file-alignment 1 --disable-reloc-section -T scripts/dos-com.ld -o build/bismarck/bismarck.exe build/bismarck/bismarck.o
if($LASTEXITCODE){throw 'Link failed'}
& "$binPath/objcopy.exe" -j .text -O binary build/bismarck/bismarck.exe build/bismarck/BISMARCK.COM
if($LASTEXITCODE){throw 'COM extraction failed'}
$endLine=& "$binPath/nm.exe" build/bismarck/bismarck.exe | Select-String ' T image_end$'
$imageLength=[Convert]::ToInt32(($endLine.ToString() -split '\s+')[0],16)-0x100
if($imageLength -ge 57344){throw 'Command COM exceeds 56 KiB'}
$path=Join-Path $repoPath 'build/bismarck/BISMARCK.COM'
$b=[IO.File]::ReadAllBytes($path);[IO.File]::WriteAllBytes($path,[byte[]]$b[0..($imageLength-1)])
Get-FileHash $path
Write-Output "BISMARCK 8086 COM: $imageLength bytes"
