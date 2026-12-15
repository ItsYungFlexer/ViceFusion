# ViceFusion 0.5.0 preview 2 · Release review

**Decision for December 14, 2026** — Suitable for an isolated two-PC evaluation. This is an unsigned development preview. The team has no gameplay evidence for this build yet.

## Evidence

| Check | Observed result |
|---|---|
| Baseline | The starting 0.5.0 preview 1 source archive matched SHA-256 `5614945964ec0e99560fe5712a94eaae8f8ff659b4f9d958240356b552eb0489`. All 120 pinned vendor entries passed the inventory check. |
| Upstream comparison | Reviewed 12 listed projects through selected source and documentation pinned in RESEARCH.md. No downloaded multiplayer binary, installer, script or new vendor dependency was used. |
| Preflight | Reviewed the source changes and build path, checked the selected local tools’ signatures, scanned for hidden direction controls and prompt manipulation indicators, and validated staged file hashes. The heuristic scan covered 151 files, flagged 102 review sites and found no blocked pattern. A heuristic pass cannot rule out malicious code. |
| Compile | Windows x64 MSVC release build, default Schannel path. Compiler analysis on the first-party targets reported remaining annotations in Windows SDK headers ws2tcpip.h and wincrypt.h. Earlier test-stack and shadowing warnings were addressed. The optional QUIC build was not exercised. |
| Automated suite | 427,902 assertions including benchmark and per-frame checks. Includes 50,000 parser mutations/random inputs, 24 movement paths, 61 relocation distances, 100 contested disconnects, all 64 door masks, 976 truncated street lengths and traffic-slot scheduling. See test-results.txt. |
| Cryptography and transport | Two Schannel clients passed in-memory fragmented handshakes, certificate pin mismatch and tamper checks. A separate live TLS test on 127.0.0.1 port 49181 passed with two clients, 24 traffic slots in both directions, wanted-priority handoff, door opening/closing fields, parked identity, active game, clocks and teardown. The old r1 socket denial did not recur here. |
| Hamachi | Verified address syntax, invite parsing, rejection cases, interface selection, route lookup and a local source socket bind on an active Hamachi adapter. This test opened no Hamachi listener and contacted no external peer. A friend connecting over the tunnel remains untested. |
| Native boundary | The compiled addon depends on ViceHook and the Windows kernel library. The trainer exports vf_near_0501 and vf_project_0501. Only the first-party test programs ran. No trainer, game, launcher, production companion or server executable was started. |
| Missing evidence | No separate-PC session, gameplay, actual doors or traffic rendering, menu navigation, CPU/GPU impact, collision testing, prolonged play, crash recovery or controller validation. |

## Risk to evaluate

- **High trust in the loader and runtime.** The loader and hook run inside the game process, including native calls and hooks. A compromised runtime, sibling ASI or wrong native signature can compromise or crash a session. Never combine the preview with an unreviewed mod folder.
- **Traffic duplication.** Street copies are translucent, collision-free visual stand-ins. The local simulation stays active. Missing drivers, mismatched model variants and overlapping road users can be visible. No police AI, citywide NPC authority or building door movement is replicated.
- **Partial vehicle fidelity.** A brief or partly open door can be missed. A broken door is reported. Flat tires or a window animation can look different on the receiving model. Vehicle handles and ownership can change between frames. Cleanup requires observation in the actual game.
- **Friends only.** A party with the invitation can occupy its role. Movement, wanted, aim and vehicle reports can be falsified by a modified participant. The room does not provide public-server protections. A local process running as the same user may interfere with the bridge.
- **Rollback.** Host time, vehicle or trainer effects can affect saves. Keep a disposable test copy and stop immediately for crashes, unexpected security alerts, stuck actors or unrelated file/network changes.

The release rebuilds the native outputs. Older VirusTotal pages and earlier packaging hashes refer to different artifacts. No current malware verdict or claim of a risk-free binary follows from this review. The package is for private testing only. The working game installation, previous archives and system protections were left alone.

See [TESTING.md](TESTING.md) for acceptance tests, [SECURITY.md](SECURITY.md) for precautions, [THREAT-MODEL.md](THREAT-MODEL.md) for remaining exposure, and [RESEARCH.md](RESEARCH.md) for project-by-project evidence.
