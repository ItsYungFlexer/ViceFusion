#requires -Version 7.4
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
$files=@(Get-ChildItem src,tests,tools,vendor,.github -Recurse -File -Force)+@(Get-Item BUILD.ps1,upstream.lock.json)
$critical='(?i)CreateRemoteThread|ShellExecute|CreateProcess[AW]?\s*\(|CryptUnprotectData|CredRead[AW]?\s*\(|Invoke-Expression|FromBase64String|Add-MpPreference|Set-MpPreference|powershell\s+-enc|URLDownloadToFile|Ignore (?:all |the )?(?:previous|prior) instructions|[\u202a-\u202e\u2066-\u2069\u200b]'
$secret='-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----|gh[pousr]_[A-Za-z0-9]{30,}|github_pat_[A-Za-z0-9_]{25,}|AKIA[A-Z0-9]{16}|sk-[A-Za-z0-9_-]{40,}'
$review='GetProcAddress|LoadLibrary|VirtualProtect|VirtualAlloc|GetClipboardData|OpenProcess|GetAsyncKeyState|WriteProcessMemory|WinHttp|CreateThread|Invoke-WebRequest|HttpClient|NCryptCreatePersistedKey'
$flags=@();$blocked=@()
foreach($f in $files){
    $path=[IO.Path]::GetRelativePath($PWD.Path,$f.FullName).Replace('\','/')
    $i=0
    foreach($s in [IO.File]::ReadLines($f.FullName)){
        ++$i
        if($s -cmatch $secret -or ($path -ne 'tools/audit.ps1' -and $s -match $critical)){$blocked+="$path L$i"}
        if($s -match $review){$flags+="$path L$i $($Matches[0])"}
    }
}
New-Item -ItemType Directory -Force review-output | Out-Null
$flags | Set-Content review-output/review-sites.txt
if($blocked.Count){$blocked;throw 'Review blocked indicators before building'}
"Scanned $($files.Count) files. $($flags.Count) audit sites. No blocked patterns. This is heuristic only."
