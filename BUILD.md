# Building ViceFusion 0.5.0 preview 2

Use a short, writable folder in an isolated Windows 11 x64 environment with current security updates. Use a fresh PowerShell 7.7 process for each build. The script adjusts compiler environment variables for that process. No network downloads or game installation are needed.

## Local toolchain

| Requirement | Tested |
|---|---|
| Microsoft Visual Studio Community 18, C++ x64 component | MSVC 14.50.35717, compiler 19.50.35728.0 |
| Microsoft Windows SDK | 10.0.26100.0 |
| PowerShell | 7.7.0 |
| Git for Windows for branch management only | 2.53.0.windows.2 |
| Windows networking and crypto | Schannel TLS 1.3, SSPI, CNG, Winsock, IP Helper |

The script checks the selected compiler tools' Authenticode signatures, validates all 120 vendor files against vendor.sha256 and scans local sources. It invokes signed MSVC tools directly. No Cargo, NuGet, npm, CMake downloads or upstream build scripts are needed. The trainer uses C++17 and MinHook C. ViceFusion uses C++20. Source files are LF text. Preserve that when extracting or checking out. Review all files including BUILD.ps1 itself before executing them.

## Commands from the source root

~~~powershell
pwsh -NoProfile -File .\BUILD.ps1 -Analyze -RunTests -Loopback -Package
~~~

This compiles all modules, runs the offline tests and the standalone localhost test, then creates the private preview archives under dist. The checked-in build workflow also requires a live localhost pass. Package generation includes a second verification after extraction. Local review used the same build with -Analyze -RunTests -Loopback, followed separately by tools/package.ps1. For a compile-only review omit -RunTests, -Loopback and -Package. For narrower checks use -Target Tests, Core, Addon or Trainer. Core includes the two console programs and test binaries.

~~~powershell
pwsh -NoProfile -File .\BUILD.ps1 -Target Tests -RunTests
pwsh -NoProfile -File .\BUILD.ps1 -Target Tests -Loopback
~~~

The test suite uses Windows IP Helper to check for an active Hamachi adapter. If found, the suite checks the route and binds a local source socket without contacting a peer. Loopback is a separate explicit test that binds 127.0.0.1 on port 49181. Do not enable a firewall exception to make this pass. No test loads the trainer, loader or game. The normal binaries use TCP. Explicit -Toolset and -Sdk numbers are for a separately reviewed toolchain port. Other versions are untested.

## Experimental transport

The QUIC implementation is excluded unless both -QuicPath and -QuicSha are explicitly supplied. A reviewed Microsoft Schannel MsQuic build must already be installed in Program Files. The build checks Microsoft signing, the expected SHA-256 and a minimum of 2.5.14 on the 2.5 branch. The loader rehashes the exact pinned file at startup. The default TCP suite tests Schannel even if building the QUIC option. Only the explicit loopback test selects the alternative wire transport. A future port to 2.6 requires fresh review. Do not use any previously built 2.5.12 prototype. Never mix different transports or old output trees. No MsQuic binary is distributed.

## Integrity

Compare both preview archives and the standalone locations.txt to SHA256SUMS-v0.5.0-preview.2.txt. This preview rebuilds the native outputs. The packaging step verifies the pinned catalog in both the source tree and the Windows game layout, including after extraction. Each archive contains a second manifest named SHA256SUMS.txt for all payload files. With a trusted hash for that inner manifest, use the reviewed verifier from a clean source tree.

~~~powershell
Get-FileHash .\ViceFusion-v0.5.0-preview.2-win-x64.zip -Algorithm SHA256
pwsh -NoProfile -File .\tools\verify.ps1 -Directory .\unpacked -ManifestSHA256 <trusted-inner-hash>
~~~

Replace the angle-bracket parameter with the actual trusted hash. A checksum from the same untrusted archive cannot prove origin. The build uses /Brepro, /guard:cf, ASLR, NX and CET compatibility switches. The older r1 build had path-dependent outputs for Kerosene.asi and ViceHook.dll. The new preview was built in one isolated directory. Exact cross-machine reproducibility has not been established. The build workflow contains an optional manual GitHub provenance path, unexecuted here.
