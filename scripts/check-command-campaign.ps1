param([int]$Cycles=4770)
$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path $PSScriptRoot -Parent)
$results=@()
foreach($sectorNumber in 1..10){
    & "$PSScriptRoot/check-command-wave.ps1" -Cycles $Cycles -Level $sectorNumber
    if(-not $?){throw "Sector $sectorNumber failed"}
    $results+=Get-Content "build/command-wave-$Cycles-level$sectorNumber/wave-audit.json" -Raw | ConvertFrom-Json
}
$results | ConvertTo-Json -Depth 6 | Set-Content "build/command-campaign-$Cycles.json"
Write-Output "All ten sectors at $Cycles passed full-wave audits"
