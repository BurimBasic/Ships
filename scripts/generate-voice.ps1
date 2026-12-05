$ErrorActionPreference = 'Stop'
$repoPath = Split-Path $PSScriptRoot -Parent
Set-Location -LiteralPath $repoPath
$outputPath = Join-Path $repoPath 'build\voice'
New-Item -ItemType Directory -Path $outputPath -Force | Out-Null
$voice = New-Object -ComObject SAPI.SpVoice
$english = @($voice.GetVoices()) | Where-Object { $_.GetDescription() -like '*Zira*' } | Select-Object -First 1
if (-not $english) { throw 'An English SAPI voice is required to regenerate the embedded recordings' }
$voice.Voice = $english
$phrases = @('Ha! Ha! Ha!','Base under attack!','Screen!','Scout!','Flank!','Attack!','Hit!')
node tools/generate-laugh.mjs
if($LASTEXITCODE){throw 'Laugh synthesis failed'}
for ($i=1;$i -lt $phrases.Count;$i++) {
    $stream = New-Object -ComObject SAPI.SpFileStream
    $stream.Format.Type = 22
    $stream.Open((Join-Path $outputPath "$i.wav"),3,$false)
    $voice.AudioOutputStream = $stream
    $pitch = '0'
    $rate = if ($i -eq 0) { '4' } else { '1' }
    $xml = '<pitch middle="' + $pitch + '"><rate speed="' + $rate + '">' + $phrases[$i] + '</rate></pitch>'
    $null = $voice.Speak($xml,8)
    $stream.Close()
}
node tools/encode-voice.mjs
if ($LASTEXITCODE) { throw 'Voice encoding failed' }
