param([string]$Version='bismarck-v0.6')
$ErrorActionPreference='Stop'
$repoPath=Split-Path $PSScriptRoot -Parent
Set-Location -LiteralPath $repoPath
if($Version -notmatch '^bismarck-v\d+\.\d+$'){throw 'Invalid release version'}
node tools/report-command-release.mjs
if($LASTEXITCODE){throw 'Release proof incomplete'}
$releasePath=Join-Path $repoPath "releases/$Version"
New-Item -ItemType Directory $releasePath -Force | Out-Null
Copy-Item build/bismarck/BISMARCK.COM (Join-Path $releasePath 'BISMARCK.COM') -Force
$digest=(Get-FileHash (Join-Path $releasePath 'BISMARCK.COM')).Hash.ToLowerInvariant()
"$digest  BISMARCK.COM" | Set-Content (Join-Path $releasePath 'SHA256SUMS') -Encoding ascii
Copy-Item docs/BISMARCK.md (Join-Path $releasePath 'README.md') -Force
$releaseReadme=(Get-Content docs/BISMARCK.md -Raw).Replace('(screenshots/','(../../docs/screenshots/').Replace('(BISMARCK-TESTING.md)','(TESTING.md)')
$releaseReadme | Set-Content (Join-Path $releasePath 'README.md') -Encoding utf8
Copy-Item docs/BISMARCK-TESTING.md (Join-Path $releasePath 'TESTING.md') -Force
foreach($cycles in @(240,4770)){
    Copy-Item "build/command-campaign-$cycles.json" (Join-Path $releasePath "campaign-$cycles.json") -Force
    Copy-Item "build/command-benchmark-$cycles.json" (Join-Path $releasePath "benchmark-$cycles.json") -Force
}
Copy-Item build/command-build.json (Join-Path $releasePath 'build.json') -Force
Copy-Item build/bismarck/visual-audit.json (Join-Path $releasePath 'visual-audit.json') -Force
$sourceStage=Join-Path $repoPath "build/$Version-source"
New-Item -ItemType Directory $sourceStage -Force | Out-Null
foreach($item in @('src','scripts','tests','.github')){Copy-Item -LiteralPath $item -Destination $sourceStage -Recurse -Force}
New-Item -ItemType Directory (Join-Path $sourceStage 'tools') -Force | Out-Null
Get-ChildItem tools -Filter '*.mjs' -File | Copy-Item -Destination (Join-Path $sourceStage 'tools') -Force
foreach($item in @('README.md','Makefile','.gitignore','.gitattributes','AGENTS.md')){Copy-Item -LiteralPath $item -Destination $sourceStage -Force}
New-Item -ItemType Directory (Join-Path $sourceStage 'docs') -Force | Out-Null
Get-ChildItem docs -Filter '*.md' | Copy-Item -Destination (Join-Path $sourceStage 'docs') -Force
New-Item -ItemType Directory (Join-Path $sourceStage 'docs/screenshots') -Force | Out-Null
Copy-Item docs/screenshots/bismarck-v06 (Join-Path $sourceStage 'docs/screenshots') -Recurse -Force
$sourceFiles=Get-ChildItem $sourceStage -Force | ForEach-Object FullName
Compress-Archive -LiteralPath $sourceFiles -DestinationPath (Join-Path $releasePath 'source-backup.zip') -Force
$evidenceStage=Join-Path $repoPath "build/$Version-evidence"
New-Item -ItemType Directory $evidenceStage -Force | Out-Null
foreach($cycles in @(240,4770)){
    Copy-Item "build/command-visual-$cycles" $evidenceStage -Recurse -Force
    foreach($levelNumber in 1..10){Copy-Item "build/command-wave-$cycles-level$levelNumber" $evidenceStage -Recurse -Force}
    Copy-Item "build/command-wave-$cycles-tactics" $evidenceStage -Recurse -Force
    foreach($mode in @('dirty','full')){Copy-Item "build/command-bench-$cycles-$mode" $evidenceStage -Recurse -Force}
}
$liveStage=Join-Path $evidenceStage 'live'
New-Item -ItemType Directory $liveStage -Force | Out-Null
Get-ChildItem build/command-live -File | Where-Object {$_.Extension -in @('.json','.TRK','.B8','.inc','.S')} | Copy-Item -Destination $liveStage -Force
Copy-Item docs/audio/bismarck-v06/morse.wav $liveStage -Force
$installed=Join-Path $repoPath 'play/COMMAND-INSTALL.json'
if(Test-Path $installed){
    $installation=Get-Content $installed -Raw | ConvertFrom-Json
    if($installation.sha256.ToLowerInvariant() -eq $digest -and $installation.installedTest -eq 'PASS'){
        Copy-Item $installed (Join-Path $releasePath 'installation.json') -Force
        Copy-Item $installed $evidenceStage -Force
    }
}
$evidenceFiles=Get-ChildItem $evidenceStage -Force | ForEach-Object FullName
Compress-Archive -LiteralPath $evidenceFiles -DestinationPath (Join-Path $releasePath 'dosbox-evidence.zip') -Force
$checksumNames=@('BISMARCK.COM')+@(Get-ChildItem $releasePath -File | Where-Object {$_.Name -notin @('BISMARCK.COM','SHA256SUMS')} | Sort-Object Name | ForEach-Object Name)
$checksumLines=foreach($name in $checksumNames){"$((Get-FileHash (Join-Path $releasePath $name)).Hash.ToLowerInvariant())  $name"}
$checksumLines | Set-Content (Join-Path $releasePath 'SHA256SUMS') -Encoding ascii
Write-Output "Packaged $Version / $digest"
