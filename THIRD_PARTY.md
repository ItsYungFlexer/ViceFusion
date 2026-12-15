# Third-party inventory

Original ViceFusion source is MIT licensed. Each vendor directory retains its own license and attribution. See UPSTREAM.md for game integration and comparison revisions. The source ZIP includes vendor-blobs.json with the Git object IDs of imported files and vendor.sha256 for all 120 vendor files retained unchanged from r1. The aggregate is not offered as a relicensed copy of upstream software.

| Component | Version or source | Rights and scope |
|---|---|---|
| Kerosene | v0.12.0-alpha, b7ab6d319d63040d505060cc14e0655363188218 | MIT, ACDevkit and contributors. Retain vendor/kerosene/LICENSE. Addon ABI by NaVAWU. Production code subset plus offline updater, lab and self-test stubs, and local exports for managed vehicle enumeration and projection. |
| [GTA VI Landmarks Data](https://map.gtadb.org) | [Kerosene locations.txt](https://github.com/ACDevkit/Kerosene/blob/b7ab6d319d63040d505060cc14e0655363188218/data/locations.txt) | gtadb.org and contributors, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Kerosene reformatted the data, added regions and categories and kept entries with positions. ViceFusion distributes that file unchanged with its header. |
| ViceHook | larp-support 0.3.5, cf3a3b08790937e9c1ebb50a180121cbe4e4e945 | MIT, Ethan Aldrich. See vendor/vicehook/LICENSE and NOTICE.md, plus the Kerosene SDK notices. |
| MinHook | v1.3.3, 9fbd087432700d73fc571118d6a9697a36443d88 | BSD-style terms including HDE notices in vendor/minhook/LICENSE.txt. Only the x64 parts required by ViceHook are built. v1.3.4 exists and needs a separate integration review. |
| GTA VI NativeDB | ScriptHook VI database revision 505c54a cited by ViceHook | CC BY 4.0. Attribution and adaptation details in vendor/vicehook/NOTICE.md and data/LICENSE-nativedb. The generated wrappers and native name table are used. No raw game image or game assets are supplied. |
| Menyoo public specification | v4.3.0 | Independent offline field codec. See vendor/menyoo/NOTICE.txt for the upstream dual notice and MIT terms. No proprietary code or binary included. |
| Microsoft MsQuic headers | v2.5.12, 95fb33d11402272ef81082591212e5324cc9a647 | MIT declarations and inline SDK helpers from vendor/quic, kept for optional compilation. No transport DLL or vulnerable runtime code is packaged. Runtime requires separate patch review. |
| Microsoft Windows and build environment | See BUILD.md | Windows APIs and Microsoft compiler runtime under their platform and toolchain licenses. System DLLs and compiler tools are not redistributed. |

VI:MP, SixM, ReVIved MP and VODKA have GPL-family terms and are external references only. Kerosene Multiplayer is CC BY-NC-SA 4.0 and is excluded. Kerosene's other external content packs, copyrighted game assets, private binaries, user configurations and unrelated credentials are excluded. Review all retained notices and applicable platform terms before redistribution.
