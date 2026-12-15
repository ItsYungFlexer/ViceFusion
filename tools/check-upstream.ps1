#requires -Version 7.4
[CmdletBinding()]
param([switch]$Offline,[switch]$SelfTest,[string]$PrepareBranch='')
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
$projects=(Get-Content -Raw upstream.lock.json | ConvertFrom-Json).projects
function Get-ReviewAreas([string[]]$Files) {
    $areas=[ordered]@{
        networking='net|protocol|packet|socket|relay|server|multiplayer|world|sync|interpol|glide|client'
        game='addon|vicehook|kerosene|larp|vodka|native|spawn|entity|ped|vehicle|runtime'
        security='install|updat|download|launcher|security|crypto|loader|token|\.github|\.dll|\.exe|\.ps1|\.bat|\.cmd|build'
        license='license|licence|notice|copying|third.party'
        dependencies='cargo|lock|manifest|package.json|cmake|deps|vendor|third.party'
        possibleBreakingAPI='\.h$|\.hpp$|addon|api|proto|wire|sdk|abi|\.def$'
    }
    $out=[ordered]@{};foreach($k in $areas.Keys){$out[$k]=@($Files | Where-Object { $_ -match $areas[$k] })}
    return $out
}
if($SelfTest){
    $r=Get-ReviewAreas @('server/protocol.rs','mods/kerosene_addon.h','scripts/installer.cmd','LICENSE','Cargo.lock')
    foreach($x in $r.Values){if(!$x.Count){throw 'classification test failed'}}
    'PASS all six review categories';return
}
if($PrepareBranch){
    if($PrepareBranch -notmatch '^[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+$' -or $PrepareBranch -notin $projects.repo -or $PrepareBranch -eq 'joeplenty/menyoo-dx12'){throw 'Choose a tracked open-source project'}
    $git='C:\Program Files\Git\cmd\git.exe'
    if((Get-AuthenticodeSignature $git).Status -ne 'Valid'){throw 'Unverified Git'}
    $name="integration/$PrepareBranch-"+(Get-Date -Format yyyyMMdd)
    & $git -c core.hooksPath=NUL branch --no-track $name HEAD
    if($LASTEXITCODE){throw 'Branch creation failed'}
    "Created local $name. No remote checkout, downloads or changes to the worktree.";return
}
$handler=[Net.Http.HttpClientHandler]::new();$handler.AllowAutoRedirect=$false
$client=[Net.Http.HttpClient]::new($handler);$client.Timeout=[TimeSpan]::FromSeconds(15)
$client.DefaultRequestHeaders.UserAgent.ParseAdd('ViceFusion-review/0.1')
function Get-Metadata([string]$Path){
    if($Path -notmatch '^[a-zA-Z0-9_./?=&-]+$' -or $Path.Contains('..')){throw 'bad API path'}
    $resp=$client.GetAsync(('https://api.github.com/repos/'+$Path),[Net.Http.HttpCompletionOption]::ResponseHeadersRead).GetAwaiter().GetResult()
    try{
        if(!$resp.IsSuccessStatusCode){throw "API status $([int]$resp.StatusCode)"}
        $cts=[Threading.CancellationTokenSource]::new(15000)
        try{
            $resp.Content.LoadIntoBufferAsync(8388608,$cts.Token).GetAwaiter().GetResult() | Out-Null
            return ($resp.Content.ReadAsStringAsync().GetAwaiter().GetResult() | ConvertFrom-Json -Depth 50)
        }finally{$cts.Dispose()}
    }finally{$resp.Dispose()}
}
$report=foreach($p in $projects){
    $repo=$p.repo
    if($repo -notmatch '^[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+$'){throw 'Invalid project'}
    $base=if($p.branchSha){$p.branchSha}elseif($p.releaseSha){$p.releaseSha}else{$p.head}
    $branch=if($p.branch){$p.branch}else{'HEAD'}
    if($base -notmatch '^[a-f0-9]{40}$' -or $branch -notmatch '^[A-Za-z0-9_-]+$'){throw 'Invalid revision'}
    $files=@();$advisories=@();$errors=@();$latest=$null;$head=$null;$truncated=$false;$ahead=$null
    if(!$Offline){
        try{$latest=@(Get-Metadata "$repo/releases?per_page=5" | Where-Object {!$_.draft})[0].tag_name}catch{$errors+='release lookup failed'}
        try{
            $head=@(Get-Metadata "$repo/commits?sha=$branch&per_page=1")[0].sha
            if($head -notmatch '^[a-f0-9]{40}$'){throw 'Invalid head'}
            if($head -ne $base){
                $delta=Get-Metadata "$repo/compare/$base...$head"
                $files=@($delta.files | ForEach-Object {$_.filename} | Where-Object {$_ -is [string]})
                $truncated=$files.Count -ge 300;$ahead=$delta.ahead_by
                if($delta.status -ne 'ahead'){$errors+='History diverged. Inspect refs by hand.'}
            }
        }catch{$errors+='commit or comparison unavailable'}
        try{$advisories=@(Get-Metadata "$repo/security-advisories?per_page=30" | ForEach-Object {$_.ghsa_id} | Where-Object {$_ -match '^GHSA-[a-z0-9-]+$'})}catch{$errors+='security advisory lookup unavailable'}
    }else{$errors+='offline inventory only'}
    $areas=Get-ReviewAreas $files
    $review=if($repo -eq 'joeplenty/menyoo-dx12'){'Compare public docs and MIT header only. Create clean implementation tasks.'}
        elseif($areas.license.Count){'Block integration until licenses have been reviewed.'}
        elseif($areas.security.Count -or $advisories.Count){'Prioritize security and build path audit before any compile.'}
        else{'Review text diff and ABI, update isolated branch and pins only after approval.'}
    [ordered]@{repository=$repo;baseline=$base;previousTag=@($p.releases)[0];latestTag=$latest;head=$head;ahead=$ahead
        files=$files;possiblyTruncated=$truncated;reviewAreas=$areas;publicAdvisories=$advisories;unknowns=$errors
        recommendation=$review;tests=@('manifest and source scan','codec mutation suite','simulation and live TLS/QUIC','isolated addon and cleanup')}
}
$client.Dispose()
New-Item -ItemType Directory -Force review-output | Out-Null
# Write data only. No remote prose, filenames or tags enter a command, job output, branch or destination path.
[ordered]@{generated=(Get-Date).ToUniversalTime().ToString('o');projects=@($report);
    manualCrossChecks=@('https://git.gtahub.st/github/skuza-oss--vodka','https://portwatch-vi.xyz/mods/')} |
    ConvertTo-Json -Depth 10 -EscapeHandling EscapeHtml | Set-Content -Encoding utf8 review-output/upstream.json
'Review report written. Unknowns are not passes.'
