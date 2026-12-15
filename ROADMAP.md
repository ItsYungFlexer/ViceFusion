# After 0.5 preview 2

## First measure the current build

Use the two-PC test card in TESTING.md. Record side-by-side footage of doors, a shared drive, a change of wanted priority and a competitive rematch. Compare a baseline with traffic off against Auto, 8, 16 and 24. Keep frame times and hitch counts separate from network delay. Reject a build that loses control of a local car, leaves stale actors, crashes or keeps scoring after withdrawal.

## Highest-value next work

| Priority | Next improvement | Evidence required |
|---|---|---|
| 1 | Reduce duplicate and empty-looking traffic | Identify a reversible, local population control and a reliable way to distinguish mission cars and real occupants. Prove restoration after disconnect and failure. |
| 2 | Improve door, entry and passenger motion | Confirm stable per-model door indexing, continuous hinge readings, safe seat arbitration and cancellation without taking control of the local player. |
| 3 | Build a shared police encounter | Verify ownership and handoff of patrol units, occupants, pursuit targets, lights and cleanup. Compare both screens during a role swap. |
| 4 | Synchronize building doors and moving world objects | Verify stable matching door IDs and a reversible motion setter. Treat story and mission doors as protected. An open/closed query alone is insufficient. |
| 5 | Add shared pedestrians and appearance | Require safe enumeration during loading, actor tagging, pose playback and tested cleanup. Benchmark these before increasing entity limits. |
| 6 | Consider more players | Replace the two-role assumptions in admission, traffic ownership, UI, scoring, interest management and private testing first. |

No public matchmaking, scripts received from peers or automatic upstream installs are planned for this preview. The experimental QUIC source path needs its own review and end-to-end test before distribution.
