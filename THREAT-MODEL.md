# Threat model

| Boundary | Defenses | Residual exposure |
|---|---|---|
| Untrusted remote peer | TLS 1.3 certificate pin, distinct random role invites, bounded parser, server-assigned IDs, per-connection rates | Stolen bearer code remains valid until server restart. Network denial of service and gameplay cheating remain possible. |
| Server or host | Local model allowlist, distance gate, opt-in clock/weather, no script or plugin messages | A malicious host can misstate its world values or cause distracting motion. Game engine native calls can still crash. |
| Local machine | Session-local shared memory, default token DACL, bounded plain structures, no invite in IPC | Same-user programs can tamper with IPC, console or files. The host process is not a sandbox. |
| Native loader | Isolated directory and exact expected file set, disabled updater and lab | ViceHook loads sibling ASIs with full process privileges. Untrusted adjacent files invalidate the review. |
| Supply chain | Pinned source, SHA-256 checks, signed local compiler checks, no scripts from upstream | A compromised compiler, modified verification script or substituted manifest can defeat local integrity checks. |
| Malicious upstream text | Data-only JSON reports, fixed API domain, bounded downloads, no patch execution, no merges | Reviewers must treat issue titles, code comments and generated summaries as untrusted. Pattern checks cannot prove safety. |

Traffic requires mutual opt-in, fresh state and one selected source. Only bounded local slots, vehicle observations and model indexes cross the network. A bad source can still cause distracting copies and model requests. One creation job at a time, a retry delay, a cap of 24 visual cars and a local off switch limit that load. An occupied proxy and a recycled game handle remain important cleanup tests.

No credentials, secrets, saves or installed games are needed for offline testing. A private test network is still untrusted. The threat model excludes a compromised Windows kernel or an administrator already controlling either endpoint.
