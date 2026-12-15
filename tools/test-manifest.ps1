#requires -Version 7.4
$ErrorActionPreference='Stop'
$dir=Join-Path (Split-Path $PSScriptRoot -Parent) ('out/check-'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $dir | Out-Null
$manifest=Join-Path $dir SHA256SUMS.txt
$sample=Join-Path $dir sample.txt
Set-Content $sample 'Fixture'
$ok=(Get-FileHash $sample).Hash.ToLowerInvariant()+'  sample.txt'
Set-Content $manifest $ok
$pin=(Get-FileHash $manifest).Hash
& "$PSScriptRoot/verify.ps1" $dir $pin
function Assert-Rejected([string]$Expected){
    $rejected=$false
    try{& "$PSScriptRoot/verify.ps1" $dir $Expected}catch{$rejected=$true}
    if(!$rejected){throw 'Invalid manifest accepted'}
}
Assert-Rejected ('0'*64)
Set-Content $sample 'Changed'
Assert-Rejected $pin
Set-Content $sample 'Fixture'
Set-Content $manifest @($ok,$ok)
Assert-Rejected (Get-FileHash $manifest).Hash
Set-Content $manifest ($ok.Replace('sample.txt','../sample.txt'))
Assert-Rejected (Get-FileHash $manifest).Hash
Set-Content $manifest $ok
Set-Content (Join-Path $dir 'extra.txt') 'Unexpected'
Assert-Rejected $pin
'PASS manifest identity, content tampering, duplicate, traversal and extra file tests'
