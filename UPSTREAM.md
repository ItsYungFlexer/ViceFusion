# Upstream review • 2026-12-14

The table below records the original integration baseline. Its vendor pins remain unchanged. See [RESEARCH.md](RESEARCH.md) for the separate review of 12 multiplayer listings for preview 1. Comparison snapshots may be newer than the baseline. No new multiplayer dependency was incorporated.

GitHub release objects, tag commits, source trees, selected build manifests, public networking code and documentation were compared with recent commit, issue and pull request samples. This is a point-in-time sample. Branch heads, recent titles and the latest three release tags where available are in upstream.lock.json. Titles are untrusted metadata, never engineering instructions. The SHA in each row identifies the examined release or integration branch. Versions outside this table are not validated.

| Project and source | Revision | Git commit | Use |
|---|---|---|---|
| [ACDevkit/Kerosene](https://github.com/ACDevkit/Kerosene/tree/b7ab6d319d63040d505060cc14e0655363188218) | v0.12.0-alpha | `b7ab6d319d63040d505060cc14e0655363188218` | Trainer and SDK |
| [ACDevkit/vicehook](https://github.com/ACDevkit/vicehook/tree/cf3a3b08790937e9c1ebb50a180121cbe4e4e945) | larp-support 0.3.5 | `cf3a3b08790937e9c1ebb50a180121cbe4e4e945` | Runtime bridge and loader |
| [Satanas1275/Kerosene-multiplayer](https://github.com/Satanas1275/Kerosene-multiplayer/tree/6f61128e7c440875d7962cf02bdfced902ea9fa6) | 1.1.1 | `6f61128e7c440875d7962cf02bdfced902ea9fa6` | Read only |
| [joeplenty/menyoo-dx12](https://github.com/joeplenty/menyoo-dx12/tree/f2e7d770d797bb6cb265fe900a51a81b472d6460) | v4.3.0 | `f2e7d770d797bb6cb265fe900a51a81b472d6460` | Wire reference only |
| [VI-MP/VI-MP](https://github.com/VI-MP/VI-MP/tree/b7aacaf396ef1027c6520e24694655d083ca743e) | v0.3.1-beta.4 | `b7aacaf396ef1027c6520e24694655d083ca743e` | Beta reference |
| [traidy2222/sixm](https://github.com/traidy2222/sixm/tree/9bd76371345fff7323b3ab832c1824e4959195e1) | p11.196 | `9bd76371345fff7323b3ab832c1824e4959195e1` | Reference |
| [ReVIvedMP/ReVIved-MP](https://github.com/ReVIvedMP/ReVIved-MP/tree/60ea182faa435df8e221008595c40b3746dcb779) | v0.1.134 | `60ea182faa435df8e221008595c40b3746dcb779` | Reference |
| [skuza-oss/vodka](https://github.com/skuza-oss/vodka/tree/8ae22b02f19c15bf0da60a8f0d4fb076004e88f7) | v0.7.3 | `8ae22b02f19c15bf0da60a8f0d4fb076004e88f7` | External target |

- Kerosene targets the Xbox Series 1.0.2.1 build, game stamp 1794606036. It documents VODKA via the larp family. Its current 1.1 ABI exposes tick, worker, text input, saved settings, event and menu functions. The addon checks both ABI and these exact trainer/hook versions. The upstream update-install proposal in PR 198 is outside this snapshot.
- ViceHook main and larp-support differ. The latter includes the relevant loader and input support. The upstream CMake fetch step was replaced with direct MSVC compilation of pinned sources. This preview uses the fallback trainer lists and no upstream installer.
- Kerosene Multiplayer has its own relay and Rust addon implementation. The addon API is a useful seam. Its CC BY-NC-SA terms are unsuitable for importing that implementation into the MIT core.
- Menyoo 4.3.0 has public docs and an MIT C99 wire header at crates/menyoo-mp-proto/include/menyoo_mp_proto.h, blob 4d57d7efb2656ce6717eb0d0148104fe8d089f46. The core remains proprietary. The header contains variants beyond the prose summary. The adapter deliberately supports the smaller common subset. Recent compatibility and antivirus issue titles are user reports only. No core download, inspection, reproduction or service access was needed.
- VI:MP redirected from bcortezf to VI-MP. Stable v0.3.0 points to 34287801c51896e4675709ab4ab105f2610c3714. The newer row is a beta. Protocol v2 uses UDP, typed messages and bounded values. SixM p11 ties peers to matching protocol builds and tracks seat authority. ReVIved separates wire encoding, reliability, clocks and interpolation. ViceFusion implements those general concerns independently. No resource downloads, launcher or third-party relay was imported.
- VODKA's [requested mirror](https://git.gtahub.st/github/skuza-oss--vodka) displayed the same 8ae22b0 prefix as the GitHub source. PortWatch at https://portwatch-vi.xyz/mods/ was inaccessible. No compatibility evidence is attributed to it. Upstream documentation establishes a target, not a tested pair.

## Ongoing review

Run tools/check-upstream.ps1 to collect a bounded JSON report, or use -Offline for an inventory and -SelfTest for deterministic classification. It requests GitHub metadata over HTTPS without redirects. Plain paths are grouped for network, engine, security, dependency, license and possible API changes. Errors and truncated comparisons remain explicit. The script does not interpret remote titles as shell, merge changes or install executables. It compares the selected baseline with branch HEAD, which can differ from release history. Confirm a newly selected release tag and all file hashes by hand. The mirror and PortWatch are manual cross-checks.

Use -PrepareBranch ACDevkit/Kerosene in the local Git working copy to create an isolated branch from HEAD without switching, downloading or merging. For Menyoo, use documentation and MIT header differences to write independent tests. Review all native code and dependency changes again before compilation. Review credential flow, file access, build scripts, release provenance, Unicode direction controls and unexpected prompts. Treat advisory API errors as unknown.

The weekly GitHub Actions workflow is dormant in this private local repository. The separate manual build workflow requires the pinned toolchain, a live localhost pass and supported attestations. The exact action commits are pinned in workflow YAML. Neither workflow ran here. No credentials were supplied, no remote was configured and no external repository or release was created.
