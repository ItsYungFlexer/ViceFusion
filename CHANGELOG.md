# Change log

## 0.5.0 preview 2 · Hamachi

- Added **Use my Hamachi IP** to Network Settings. The host’s adapter address is detected when the companion starts.
- Added Hamachi host, dedicated server, invite and guest support to the default TLS/TCP build. A matching Windows adapter is required. LAN sessions retain separate peer checks.
- Added Windows route and local source binding tests. No external connection is made by the adapter check.
- Updated the local bridge version. Install the matching addon and companion on both PCs.

## 0.5.0 preview 1 · December 14, 2026

- Added one-ticket private sessions, distinct default display names, a corner HUD and opt-in Crown Run, Lock Duel and Hot Pursuit.
- Added 24 visual street tracks, siren priority, adaptive traffic detail, wanted-priority handoff, 160 model mappings and driver movement status.
- Added parked identity, animated fully open and shut door transitions, tire and window cues and vehicle condition reporting.
- Fixed stale capture forwarding, persistent extrapolated velocity, blocked leave requests and the midrange teleport gap. Added movement, framing, contention and activity regressions.
- Added end-to-end local TCP checks for full traffic reports, source changes, doors, parked identity and the round state. Retained the offline named-location catalog.
- Changed the protocol, shared-memory layout and local trainer interface. Do not combine files with r1. The older release remains separate.

## 0.1.0 r1 packaging revision, 2026-12-14

- Restored the offline named-location catalog and added a checksum check before and after packing both archives. The original release omitted the file and the trainer loaded zero places.
- Added a standalone locations.txt for existing installs and documented the reload step. All native files and the multiplayer protocol are unchanged.

## 0.1.0 • 2026-12-14 • development preview

- Introduced a Windows x64 Kerosene 1.1 addon and separate companion and dedicated server.
- Added authenticated private player roles, bounded player and driver replication, six weather presets, host time, range-based update rates, jitter buffering and diagnostics.
- Selected Windows TLS 1.3 as the default after the MsQuic advisory review. Retained a separately gated QUIC source path.
- Disabled the trainer's online update, lab and file-triggered self-test code paths.
- Added an offline Menyoo format adapter, two-client encrypted test harness, motion matrix, parser mutations, upstream monitoring and SHA-256 verification.

No stable gameplay release has passed the acceptance criteria.
