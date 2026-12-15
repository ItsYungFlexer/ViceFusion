#requires -Version 7.4
[CmdletBinding()]
param([ValidateSet('All','Trainer','Core','Tests','Addon')][string]$Target='All',
      [switch]$RunTests,[switch]$Package,[switch]$Analyze,[switch]$Loopback,
      [string]$Toolset='14.50.35717',[string]$Sdk='10.0.26100.0',
      [string]$QuicPath='',[string]$QuicSha='')
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
Set-Location -LiteralPath $PSScriptRoot
& "$PSScriptRoot/tools/audit.ps1"
& "$PSScriptRoot/tools/check-upstream.ps1" -SelfTest
if($Toolset -notmatch '^\d+\.\d+\.\d+$' -or $Sdk -notmatch '^\d+\.\d+\.\d+\.\d+$'){throw 'Invalid SDK selector'}
if($Package -and ($Target -ne 'All' -or !$RunTests)){throw 'Packaging requires All and RunTests'}
$vc=@(Get-Item -Path "C:\Program Files\Microsoft Visual Studio\*\*\VC\Tools\MSVC\$Toolset","C:\Program Files (x86)\Microsoft Visual Studio\*\*\VC\Tools\MSVC\$Toolset" -ErrorAction SilentlyContinue | Sort-Object FullName -Descending)
if(!$vc.Count){throw "Missing MSVC $Toolset"}
$vc=$vc[0].FullName
$kits="C:\Program Files (x86)\Windows Kits\10"
$bin="$vc\bin\Hostx64\x64"
function Assert-MicrosoftTool([string]$File){
    $sig=Get-AuthenticodeSignature -LiteralPath $File
    if($sig.Status -ne 'Valid' -or $sig.SignerCertificate.Subject -notmatch 'CN=Microsoft Corporation,'){throw "Untrusted tool $File"}
}
foreach($file in 'cl.exe','link.exe','lib.exe','dumpbin.exe'){Assert-MicrosoftTool "$bin\$file"}
if(!(Test-Path "$kits\Include\$Sdk\um\Windows.h")){throw 'Missing Windows SDK'}
$env:INCLUDE="$vc\include;$kits\Include\$Sdk\ucrt;$kits\Include\$Sdk\shared;$kits\Include\$Sdk\um;$kits\Include\$Sdk\winrt"
$env:LIB="$vc\lib\x64;$kits\Lib\$Sdk\ucrt\x64;$kits\Lib\$Sdk\um\x64"
$env:PATH="$bin;$env:SystemRoot\System32;$env:SystemRoot"
$env:CL=$env:_CL_=$env:LINK=$env:_LINK_=$env:LIBPATH=$null
$lock=@(Get-Content vendor.sha256)
$actual=@(Get-ChildItem vendor -Force -Recurse -File)
if($actual.Count -ne $lock.Count){throw 'Unexpected dependency tree'}
foreach($line in $lock){
    if($line -cnotmatch '^([a-f0-9]{64})  (vendor/[a-zA-Z0-9_./-]+)$' -or $line.Contains('..')){throw 'Bad dependency record'}
    $p=$Matches[2];$expected=$Matches[1]
    if((Get-FileHash -LiteralPath $p).Hash -ne $expected){throw "Changed source $p"}
}
foreach($path in 'src','vendor','out','tests','tools'){
    if(Test-Path -LiteralPath $path){
        if((Get-Item $path).LinkType -or (Get-ChildItem $path -Recurse -Force -Attributes ReparsePoint)){throw "Unexpected links under $path"}
    }
}
New-Item -ItemType Directory -Force out,out/obj,out/bin,out/game,out/game/mods | Out-Null
$common=@('/nologo','/std:c++20','/O2','/MT','/EHsc','/utf-8','/W4','/permissive-','/Zc:__cplusplus','/Brepro','/bigobj','/guard:cf','/DNOMINMAX','/DWIN32_LEAN_AND_MEAN','/Ivendor/quic','/Ivendor/kerosene/include','/Ivendor/kerosene/sdk/vicehook/inc','/Isrc','/Iout','/Foout\obj\')
$ld=@('/link','/Brepro','/guard:cf','/DYNAMICBASE','/NXCOMPAT','/HIGHENTROPYVA','/CETCOMPAT')
function Invoke-Compiler([string[]]$Flags){
    & "$bin\cl.exe" @Flags
    if($LASTEXITCODE){throw "Compiler failed $LASTEXITCODE"}
}
if($Target -in 'All','Trainer'){
    $mh='vendor/minhook/src'
    Invoke-Compiler (@('/nologo','/MT','/O2','/Brepro','/guard:cf','/c','/Ivendor/minhook/include','/Foout\obj\',"$mh/buffer.c","$mh/hook.c","$mh/trampoline.c","$mh/hde/hde64.c"))
    $vh='vendor/vicehook/src'
    $base=@('/nologo','/std:c++17','/MT','/O2','/Brepro','/guard:cf','/utf-8','/LD','/W3','/bigobj','/Foout\obj\')
    Invoke-Compiler ($base+@('/EHa','/DNOMINMAX','/DWIN32_LEAN_AND_MEAN','/Ivendor/minhook/include',"/I$vh","$vh/core.cpp","$vh/overlay.cpp","$vh/input.cpp","$vh/console.cpp","$vh/trace.cpp","$vh/spawn.cpp",'out/obj/buffer.obj','out/obj/hook.obj','out/obj/hde64.obj','out/obj/trampoline.obj','psapi.lib','user32.lib','gdi32.lib','ole32.lib','advapi32.lib','shell32.lib','uuid.lib','shlwapi.lib')+$ld+@('/OUT:out/game/mods/ViceHook.dll','/IMPLIB:out/ViceHook.lib'))
    Invoke-Compiler ($base+@('/EHsc','/DNOMINMAX','/DWIN32_LEAN_AND_MEAN',"/I$vh",'vendor/vicehook/loader/xinput1_4.cpp','user32.lib')+$ld+@('/DEF:vendor/vicehook/loader/xinput1_4.def','/OUT:out/game/xinput1_4.dll','/IMPLIB:out/loader.lib'))
    $sources=@(Get-ChildItem vendor/kerosene/src -File -Filter *.cpp | Where-Object Name -ne 'selftest.cpp' | Sort-Object Name | ForEach-Object {"vendor/kerosene/src/$($_.Name)"})
    Invoke-Compiler ($base+@('/MP4','/EHsc','/D_CRT_SECURE_NO_WARNINGS','/Ivendor/kerosene/sdk/vicehook/inc','/Ivendor/kerosene/src','src/trainer_offline.cpp')+$sources+@('out/ViceHook.lib','user32.lib','gdi32.lib')+$ld+@('/OUT:out/game/mods/Kerosene.asi','/IMPLIB:out/Kerosene.lib'))
}
if($Analyze){$common+='/analyze'}
if($Target -in 'All','Core','Tests'){
    if($QuicPath -or $QuicSha){
    if($QuicPath -cnotmatch '^C:\\Program Files\\[A-Za-z0-9_. \\-]+\\msquic\.dll$' -or $QuicPath.Contains('..') -or $QuicSha -notmatch '^[0-9A-Fa-f]{64}$'){throw 'Use a reviewed, pinned system runtime'}
    Assert-MicrosoftTool $QuicPath
    if((Get-FileHash -LiteralPath $QuicPath).Hash -ne $QuicSha){throw 'MsQuic hash mismatch'}
    $v=[version](Get-Item -LiteralPath $QuicPath).VersionInfo.FileVersion
    if($v.Major -ne 2 -or $v.Minor -ne 5 -or $v.Build -lt 14){throw "Unapproved MsQuic $v. Requires a reviewed 2.5.14 or newer 2.5.x patch."}
    $lan=1
    $common+='/DVF_QUIC'
    @("#define VF_RUNTIME LR""($QuicPath)""","#define VF_HASH ""$($QuicSha.ToLowerInvariant())""","#define VF_LAN $lan") | Set-Content -Encoding ascii out/runtime.hpp
    }
    $libs=@('ws2_32.lib','iphlpapi.lib','bcrypt.lib','ncrypt.lib','crypt32.lib','advapi32.lib','user32.lib','psapi.lib','secur32.lib')
    if($Target -ne 'Tests'){
        Invoke-Compiler ($common+@('src/main.cpp')+$libs+$ld+@('/OUT:out/bin/ViceFusion.exe'))
        Invoke-Compiler ($common+@('/DVF_SERVER','src/main.cpp')+$libs+$ld+@('/OUT:out/bin/ViceFusionServer.exe'))
    }
    Invoke-Compiler ($common+@('tests/loopback.cpp')+$libs+$ld+@('/OUT:out/loopback.exe'))
    Invoke-Compiler ($common+@('tests/suite.cpp')+$libs+$ld+@('/OUT:out/tests.exe'))
    foreach($test in 'out/tests.exe','out/loopback.exe'){
        $imports=& "$bin\dumpbin.exe" /imports $test
        if($LASTEXITCODE -or !$imports -or ($imports -match 'Create(RemoteThread|Process[AW])|Shell(Execute)|WinHttp|InternetOpen|Cred(Read)|OpenClipboard|WriteProcessMemory|RegSetValue|URL(DownloadToFile)')){throw "Review unexpected test imports in $test"}
        foreach($dll in ($imports | Where-Object {$_ -match '^\s+[A-Za-z0-9_.-]+\.dll$'})){
            if($dll.Trim() -notin 'ws2_32.dll','iphlpapi.dll','secur32.dll','kernel32.dll','ncrypt.dll','bcrypt.dll','crypt32.dll','advapi32.dll','user32.dll','psapi.dll'){throw "Review unexpected DLL $dll"}
        }
    }
    if($RunTests){
        & "$PSScriptRoot/tools/test-manifest.ps1"
        & "$PSScriptRoot\out\tests.exe" | Tee-Object -FilePath out/test-results.txt
        if($LASTEXITCODE){throw 'Test failure'}
    }
    if($Loopback){
        & "$PSScriptRoot\out\loopback.exe"
        if($LASTEXITCODE){throw 'Live loopback test failed'}
    }
}
if($Target -in 'All','Addon'){
    & "$bin\lib.exe" /nologo /machine:x64 /def:vendor/kerosene/sdk/vicehook/ViceHook.def /out:out/sdk.lib
    if($LASTEXITCODE){throw 'SDK import library failed'}
    Invoke-Compiler ($common+@('/LD','src/addon.cpp','out/sdk.lib','user32.lib','advapi32.lib')+$ld+@('/OUT:out/game/mods/ViceFusion.asi','/IMPLIB:out/addon.lib'))
    $exports=& "$bin\dumpbin.exe" /exports out/game/mods/ViceFusion.asi
    foreach($symbol in 'kerosene_addon_init','kerosene_addon_info','kerosene_addon_shutdown'){
        if(!($exports -match $symbol)){throw "Missing export $symbol"}
    }
}
if($Package){& "$PSScriptRoot\tools\package.ps1"}
