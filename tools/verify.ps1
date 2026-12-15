#requires -Version 7.4
param([Parameter(Mandatory)][string]$Directory,[Parameter(Mandatory)][string]$ManifestSHA256)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $Directory).Path
if((Get-Item -LiteralPath $root).LinkType -or (Get-ChildItem -LiteralPath $root -Recurse -Force -Attributes ReparsePoint)){throw 'Links rejected'}
$mf=Join-Path $root SHA256SUMS.txt
if($ManifestSHA256 -notmatch '^[0-9A-Fa-f]{64}$' -or (Get-FileHash -LiteralPath $mf).Hash -ne $ManifestSHA256){throw 'Manifest identity mismatch'}
$seen=@{}
foreach($row in Get-Content -LiteralPath $mf){
    if($row -cnotmatch '^([0-9a-f]{64})  ([a-zA-Z0-9_.-]+(?:/[a-zA-Z0-9_.-]+)*)$'){throw 'Bad manifest syntax'}
    $f=$Matches[2];$sha=$Matches[1]
    if($f.Contains('..') -or $f -eq 'SHA256SUMS.txt' -or $seen.ContainsKey($f)){throw 'Bad manifest path'}
    $seen[$f]=$true
    if((Get-FileHash -LiteralPath (Join-Path $root $f)).Hash -ne $sha){throw "Hash mismatch for $f"}
}
if(!$seen.Count -or @(Get-ChildItem -LiteralPath $root -Recurse -File -Force).Count -ne $seen.Count+1){throw 'Unexpected files'}
"Verified $($seen.Count) files"
