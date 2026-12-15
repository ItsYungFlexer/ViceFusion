# ViceFusion 0.5.0 preview 2 · Architecture

## Processes and trust boundaries

The trainer and game addon operate on the game thread. The companion handles network traffic and can host an in-process server. A separate executable can host the room instead. The local interface uses session-scoped versioned memory, a zero-wait mutex and plain bounded values. A failed lock acquisition never blocks gameplay. Leave requests take priority over joins, retry until acknowledged and expire after 4.2 seconds. Each companion has a new session epoch. The host drops a missing game heartbeat after 3.5 seconds.

The matching offline trainer exposes a capped nearby-vehicle enumeration and screen projection. The addon resolves only those two functions on the module containing the existing API callback. No peer supplies a module path. The nearby list uses the trainer’s managed vehicle query. Files under src ending in .inc are compiled inside addon.cpp. The trainer’s development lab, startup self-test trigger and updater remain omitted. The embedded SDK and hook remain high-trust native code inside the runtime.

## Session and wire format

The default is TCP with Windows Schannel TLS 1.3, pinned ephemeral server identity and separate 128-bit role secrets. A VF2 ticket includes a canonical IPv4 endpoint, port, pin and role secret. The supported destinations are loopback, private RFC1918 addresses and verified Hamachi IPv4 through the TCP build. Ports range from 1024 to 65535. Limit one owner and one guest. A six-slot transport pool accommodates incomplete connections. Invites remain valid until that server stops. No credentials enter the shared game mapping.

A 25.x.x.x value is only a candidate. The companion uses Windows IP Helper to locate a unique active Hamachi driver and assigned address. Hosting requires an exact local address match. An outbound guest socket uses a matching route, a selected interface index and the adapter's local source address. Hamachi listeners accept only 25.x.x.x peers with a matching route. LAN listeners exclude that range. The owner’s connection to its own host stays local. The optional QUIC build rejects Hamachi. The local bridge uses a new 0502 namespace so the two companion versions cannot be mixed.

VF2 uses little-endian bounded fixed layouts. Ordinary frames are 128 bytes. Only a street frame is 976 bytes. Stream parsing fills the ordinary prefix before accepting a street extension. The type determines the final length. Parsing checks expected length, fields, bounds and a canonical re-encoding. The old VF1 protocol is incompatible. The optional MsQuic source path uses a separate ALPN and stays excluded from these binaries.

| Message | Responsibility |
|---|---|
| Hello, Welcome, Joined, Left | Role, display name, connection ID and lifetime. A duplicate display name gets a suffix. |
| Topology, Movement | Sequenced player and driver poses, time, weather, movement flags, activity, wanted level, last parked identity and vehicle observations. Guest time/weather are cleared. |
| Ping, Pong | Clock offset and measured round trip time. |
| Board | Server-owned votes, current stage, role, winner, time, progress, cooldown and street owner, updated up to 10 Hz. |
| Street | Street generation and 24 bounded 40-byte visual records. No engine pointers, raw model hashes or arbitrary count fields. |

Movement targets 30 Hz and falls toward 10 Hz beyond 220 m. Local captures older than 125 ms are withheld. The replica keeps up to 32 snapshots, uses an adaptive interpolation buffer and shortest-arc rotation, and limits extrapolation to 100 ms. Stale velocity then becomes zero. The remote counterpart expires after 1.5 seconds without accepted data. Large discontinuities and vehicle transitions reset interpolation. The server checks ownership, sequence, time and model consistency and rate-limits relocations. A rejected transition may be retried through a subsequent matching movement.

## World and part replication

Clock and six allowlisted weather presets come from the owner. Only an opted-in guest applies them. Weather persistence can be released. The clock may stay changed. Positions, orientation, driver state and status cues are separate from world sharing.

An empty last-driven car can share its position, orientation, model, part state and existing serial while the driver is on foot. Parked vehicles do not change the active player position for scoring. The sender stops tracking at 120 m, after 90 seconds, upon a new driver or when the handle/model no longer matches. An unrecognized model receives a fallback visual. Exact part capture is disabled for substitutes.

Up to six door indices are sampled, limited by the local vehicle’s door count. Known, fully open and damaged masks are validated. Only transitions call animated open/shut operations on local copies. A broken panel is a status field. Four tire positions and four window observations are bounded. A window animation approximates missing glass. Engine and body readings are informational. Driver vehicle details are sampled about every 60 ms. Ambient detail checks favor the three highest-ranked vehicles and rotate through the remainder over six sweeps.

Shared Streets requires two opted-in participants with fresh positions within 240 m. The player with more stars is preferred. Ties retain the source or initially favor the host. A 2.5-second hold reduces switching. Up to 48 cars enter each scan and occupied cars within 130 m compete for 24 stable slots. Each source sample is capped at 10 Hz. The maximum raw street payload rate is 9,760 bytes/s per leg, before encryption and transport overhead. Movement and scoring have their own smaller frames. Pending TCP output can suppress street updates.

The receiver ranks sirens, distance and retained cars. It rejects distant or stale tracks. One creation job can run at a time. A failed model yields priority for four seconds. New cars must be more than 9 m away. Distant updates run less frequently, and driving close to a copy may expose overlap because the native population is retained. Auto starts at 24 and backs off in steps of four after roughly three seconds below 32 FPS, down to eight. It recovers after roughly six seconds above 52 FPS per step. These are tuning assumptions pending measurement.

## Competitive play

The server advances a shared state machine only when both players pick the same mode. The first start requires a distance within 120 m. The active round permits up to 450 m. Reports older than 350 ms suspend scoring. The client supplies its own aim/sight flag for Lock Duel. The server checks distance, mode, time, vehicle state and ties. A modified client could lie. This is a private friends-only game without anti-cheat guarantees.

See README.md for controls, TESTING.md for validation and RESEARCH.md for external source evidence.
