# Isolated validation checklist

## Before opening the game

1. Preserve the existing installation and a clean save. Use two authorized Windows 11 x64 test PCs and disposable offline saves. Review the source, dependencies, checksums and unsigned native outputs. Do not change security protections.
2. Match the ZIP hash to a trusted copy. Verify each extracted file against the inner manifest. See BUILD.md. Run the reviewed standalone tests.exe and loopback.exe from the test folder. Stop if either fails. The suite checks for an active Hamachi adapter and may bind a temporary client socket locally without contacting a peer. The separate loopback program uses only TCP 127.0.0.1 on port 49181. A binding failure or access denial needs investigation. No firewall changes are part of the test.
3. Use an isolated clean copy of the intended VODKA 0.7.3 configuration and game build 1.0.2.1. Exit the runtime. Do not combine releases, proxy loaders, old settings or other ASI files. The package contains no game or runtime.
4. Copy only the contents of the package’s **game** folder beside **vodka.exe**. Check for these paths relative to the isolated runtime.

| Path | Expected role |
|---|---|
| xinput1_4.dll | Local loader |
| mods/ViceHook.dll | Hook 0.3.5 |
| mods/Kerosene.asi | Matching offline 0.12.0-alpha trainer with two local exports |
| mods/ViceFusion.asi | Multiplayer addon |
| mods/Kerosene/locations.txt | Named locations |

Keep bin, test files and documentation outside the runtime. The user starts the game manually. Kerosene documents F4 or RB + D-pad left. If the trainer fails to open, stop and inspect the current mods/ViceHook.log before trying multiplayer. Verify the loaded directory and version guard. A populated Locations list should report 1,414 entries, five regions and twelve categories.

## Two-PC test card

Use the host and join flow in README.md. Use either a directly reachable private LAN IPv4 or the host’s active Hamachi IPv4 on the same Hamachi network. For Hamachi, confirm **Use my Hamachi IP** selects the host address, recheck the destination on the guest, then test both roles. Try a wrong host address and an inactive adapter and verify that each fails without a public connection. No matchmaking service or automatic network changes are provided. For a dedicated test server, open bin/ViceFusionServer.exe with the local LAN or Hamachi IP and optional port. Each companion uses J with its own role ticket. Keep both tickets private.

| Order | Check | Expected result before promotion |
|---|---|---|
| 1 | Wrong ticket, wrong role, occupied role, matching display names | Reject unauthorized joins. Names resolve distinctly. Leaving and rejoining starts cleanly. |
| 2 | Meet at Ocean Beach, walk, sprint, jump and turn. Try short and long teleports from each PC. | One remote player. No permanent freeze or repeated backward correction. HUD hides with menus and clean mode. |
| 3 | Use a matching supported sedan. Drive, stop, leave the driver seat, open and shut one door at a time, then enter again. | Observe the same door index on the other PC. Check time to animate, tire changes, condition reporting and removal at timeout. Record partially open doors separately. |
| 4 | Enable street sharing on only one PC, then both. Drive side by side through dense streets for five minutes per setting. | No visual copies until both agree. Compare Auto, 8, 16 and 24. Count local duplicates, missing models, hitching, incorrect close spawns and lingering cars. Record frame times and number of visible copies, including zero. |
| 5 | Change which player has more wanted stars, cross 240 m and reconnect. | Authority can change after the hold period. Siren markers follow received cars. No forced wanted-level change. No orphan copies after either player opts out. |
| 6 | Test all games, ties, death or loading, distance, driver exit, rematch and cancellation. | Identical scores, compatible timers and clear reasons for pauses. Both players can leave without waiting for the other. |
| 7 | Move the guest clock and weather toggle, then disable it. | The host stays unaffected. Weather persistence clears. Check save effects separately. |
| 8 | Repeat ten joins and departures. Interrupt the companion. Try moving into a remote car in the isolated copy. | No forced changes to a player-occupied car. Stop on leaked or stuck actors, a crash, security alert or unexpected network activity. |

Record the two package hashes, build versions, route, role, frame rates, median and 95th percentile frame time, snapshot gaps, jitter, corrections and entity counts. Keep test recordings private and redact connection details. A two-PC session is still required. Synthetic coordinates and a successful localhost test cannot establish visual quality in traffic.

## Reproducible checks

The source build supports -RunTests for in-memory tests and -Loopback for the separate socket test. test-results.txt records the suite and movement simulations. The simulated delayed-path error is relative to the buffered target. The final column compares with the live path. These figures exclude game rendering and are unsuitable as game benchmarks.
