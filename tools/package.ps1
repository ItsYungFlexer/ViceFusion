#requires -Version 7.4
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
$base=$PWD.Path
$release='ViceFusion-v0.5.0-preview.2'
if(!(Select-String -LiteralPath 'out/test-results.txt' -Quiet -Pattern '^PASS 24 simulated paths\.') -or
   !(Select-String -LiteralPath 'out/test-results.txt' -Quiet -Pattern '^PASS Hamachi address policy') -or
   !(Select-String -LiteralPath 'out/test-results.txt' -Quiet -Pattern '^PASS 24-car prioritization')){
    throw 'Current sandbox suite results are required'
}
$catalogSource='vendor/kerosene/data/locations.txt'
$catalogGame='game/mods/Kerosene/locations.txt'
$catalogHash='e24e128e89760bb299c27ea54122e20a9f023222936bbc97633f0160b9efac5d'
function Assert-Catalog([string]$Path){
    if((Get-Item -LiteralPath $Path -Force).LinkType -or (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash -ne $catalogHash){
        throw 'Missing or unreviewed Kerosene locations catalog'
    }
}
Assert-Catalog (Join-Path $base $catalogSource)
$dest=Join-Path $base 'dist'
New-Item -ItemType Directory -Force -Path $dest | Out-Null
if((Get-Item $dest).LinkType){throw 'Unexpected destination'}
$stage=Join-Path $base ('out/package-'+[guid]::NewGuid().ToString('N'))
$source=Join-Path $stage 'source'
$win=Join-Path $stage 'win-x64'
New-Item -ItemType Directory -Path $source,$win | Out-Null
function Copy-Selected([string]$From,[string]$To,[string]$Rel){
    if($Rel -cnotmatch '^[a-zA-Z0-9_./-]+$' -or $Rel.Contains('..') -or $Rel.StartsWith('/')){throw 'Bad name'}
    $file=Join-Path $From $Rel
    if((Get-Item -Force -LiteralPath $file).LinkType){throw 'Refusing link'}
    $target=Join-Path $To $Rel
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($target))
    [IO.File]::Copy($file,$target,$false)
}
foreach($folder in 'src','tests','vendor','tools','.github'){
    foreach($f in Get-ChildItem -LiteralPath $folder -Recurse -Force -File){
        Copy-Selected $base $source ([IO.Path]::GetRelativePath($base,$f.FullName).Replace('\','/'))
    }
}
foreach($f in 'BUILD.ps1','.gitignore','.gitattributes','vendor.sha256','vendor-blobs.json'){
    Copy-Selected $base $source $f
}
foreach($f in 'bin/ViceFusion.exe','bin/ViceFusionServer.exe','game/mods/ViceFusion.asi','game/mods/Kerosene.asi','game/mods/ViceHook.dll','game/xinput1_4.dll','loopback.exe','tests.exe'){
    Copy-Selected "$base/out" $win $f
}
[void][IO.Directory]::CreateDirectory((Join-Path $win 'game/mods/Kerosene'))
[IO.File]::Copy((Join-Path $source $catalogSource),(Join-Path $win $catalogGame),$false)
foreach($f in 'vendor/kerosene/LICENSE','vendor/kerosene/sdk/vicehook/LICENSE','vendor/kerosene/sdk/vicehook/NOTICE.md','vendor/vicehook/NOTICE.md','vendor/vicehook/LICENSE','vendor/vicehook/data/LICENSE-nativedb','vendor/minhook/LICENSE.txt','vendor/quic/LICENSE','vendor/menyoo/NOTICE.txt','tools/verify.ps1'){
    Copy-Selected $base $win $f
}
foreach($path in $source,$win){
    $catalogRel=if($path -eq $source){$catalogSource}else{$catalogGame}
    Assert-Catalog (Join-Path $path $catalogRel)
    foreach($doc in 'README.md','SECURITY.md','THIRD_PARTY.md','ARCHITECTURE.md','THREAT-MODEL.md','CHANGELOG.md','ROADMAP.md','BUILD.md','TESTING.md','UPSTREAM.md','RESEARCH.md','AGENTS.md','CONTRIBUTING.md','AUDIT.md','LICENSE','upstream.lock.json'){
        Copy-Selected $base $path $doc
    }
    Copy-Selected "$base/out" $path 'test-results.txt'
    $entries=Get-ChildItem -LiteralPath $path -Force -Recurse -File | Sort-Object FullName
    $sums=foreach($e in $entries){(Get-FileHash -LiteralPath $e.FullName).Hash.ToLowerInvariant()+'  '+[IO.Path]::GetRelativePath($path,$e.FullName).Replace('\','/')}
    $mf=Join-Path $path SHA256SUMS.txt
    [IO.File]::WriteAllText($mf,($sums -join [char]10)+[char]10,[Text.UTF8Encoding]::new($false))
    $pin=(Get-FileHash $mf).Hash
    & "$PSScriptRoot/verify.ps1" $path $pin
    $name=$release+'-'+(Split-Path $path -Leaf)+'.zip'
    $file=Join-Path $stage $name
    [IO.Compression.ZipFile]::CreateFromDirectory($path,$file,[IO.Compression.CompressionLevel]::Optimal,$false)
    $verify=Join-Path $stage ('check-'+(Split-Path $path -Leaf))
    [IO.Compression.ZipFile]::ExtractToDirectory($file,$verify)
    & "$PSScriptRoot/verify.ps1" $verify $pin
    Assert-Catalog (Join-Path $verify $catalogRel)
    [IO.File]::Copy($file,(Join-Path $dest $name),$true)
    "$name internal manifest $pin"
}
$standalone=Join-Path $dest 'locations.txt'
[IO.File]::Copy((Join-Path $win $catalogGame),$standalone,$true)
Assert-Catalog $standalone
$rows=foreach($name in "$release-source.zip","$release-win-x64.zip",'locations.txt'){
    (Get-FileHash -LiteralPath (Join-Path $dest $name)).Hash.ToLowerInvariant()+'  '+$name
}
$rows | Set-Content (Join-Path $dest 'SHA256SUMS-v0.5.0-preview.2.txt') -Encoding ascii
$rows
