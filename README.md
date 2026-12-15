# ViceFusion 0.5.0 preview 2 · Hamachi

**Two-player private sandbox for Windows x64.** The standalone encrypted localhost test has passed. Two separate PCs, the game and the visual quality of the new features still need testing. Keep your working installation and saves separate. Read [AUDIT.md](AUDIT.md) and [TESTING.md](TESTING.md) before loading game components.

## Upgrading from preview 1

Both PCs need the new addon and companion. Close the game and both old companions. Extract preview 2 into a fresh folder. Keep the old folder for rollback. In an isolated preview 1 test installation, back up the current mods, then replace the three native files in **mods** with the versions from **game/mods** in this ZIP. Leave the Kerosene data folder alone. The loader and named locations are identical to preview 1. Run the new **bin/ViceFusion.exe** from the new folder. For a fresh installation follow TESTING.md.

## A first session

1. Use the same preview on both PCs. A VF2 session cannot mix with 0.1.0. For a controlled installation, follow [the setup checklist](TESTING.md).
2. On the host PC, open **bin/ViceFusion.exe** and press **H**. In the game, open **F4 → Addons → ViceFusion → Network Settings**. For Hamachi, first make sure both PCs are online in the same Hamachi network before opening ViceFusion. Select **Use my Hamachi IP** and verify **Direct Connect** shows this host’s Hamachi IPv4. For a regular LAN, enter the host PC’s private IPv4 manually. The default 127.0.0.1 stays on that PC. Return to ViceFusion, check **Destination** and select **Enter Room**.
3. Privately share the complete **VF2** ticket printed by the host with just one friend. It includes the host address, port, certificate pin and guest credential. Anyone with it can try to use the guest slot until the server stops.
4. On the other PC, open **bin/ViceFusion.exe**, press **J**, paste the complete ticket and press Enter. Input is hidden. Confirm the expected address in the console and game, then select **Enter Room**. Both players may keep the default name.
5. Meet at the same named location. Try **Teleport → Locations → By Region → Vice Beach → Ocean Beach**. Close the menu to see your friend’s distance, wanted stars and activity. If the HUD is missing, check **Show HUD** and the trainer’s clean mode.
6. For the first drive, both select **Shared Streets → Mirror nearby cars**. The guest can independently choose **Follow host time & weather**. Read the status and car count on the same page. Start with Auto.
7. For a match, both select the same **Activities → Your pick** and meet within 120 m. A three-second countdown starts when both are eligible. Either player can select **Return to Free Roam**.

## Hamachi troubleshooting

- **Button missing** — Check **Security & About**. It should show 0.5.0 preview 2. Check the active runtime’s mods folder and restart after changing the files.
- **No adapter found** — Start Hamachi, then reopen the companion and press H. The companion expects one active LogMeIn Hamachi Virtual Ethernet Adapter with a preferred 25.x.x.x IPv4 address.
- **Wrong address** — Use only the host’s IPv4 in Direct Connect. Leave 37941 in the separate Port field. The guest only needs the complete VF2 invite in the companion.
- **See console** — Check the exact message. Confirm that the host can see the friend online in Hamachi and that the guest sees the intended destination. Keep the full invite private. There is no automatic fallback to the public internet.

## Games

| Mode | How to win |
|---|---|
| Free Roam | Explore together. Activity scoring is off. |
| Crown Run | Carry the crown for 45 seconds in total. Come within 3 m on foot or 6 m if either player drives to steal it. Separate by more than 10 m to rearm a tag. |
| Lock Duel | Both on foot. Hold the reticle on a visible rival for 0.7 s at 1.5–55 m. First to five points wins. Simultaneous locks cancel. This is a nonlethal scoring game. |
| Hot Pursuit | Both drive. Catch the runner by staying within 10 m for two seconds, or escape for 90 seconds. The chaser is the other player. |

Rounds pause for stale positions, a teleport, missing vehicles in a chase, driving during a duel, or exceeding the active distance limit. Rematches begin after eight seconds with a new countdown. Roles alternate for Crown Run and Hot Pursuit.

## What your friend sees

| Feature | Scope in this preview |
|---|---|
| Player | Remote stand-in, walk, run, sprint, jump cue and movement status. Climbing, swimming, ducking, falling and entering a car are labels. Exact character likeness and animation poses are local. |
| Vehicle | Position, orientation, velocity and driver state with 160 local model mappings. Unknown types use a substitute. An empty last-driven car can stay visible for up to 90 seconds within 120 m of its driver. |
| Moving parts | Supported models report up to six fully open door bits. The copy plays an open or close animation on a change. A partly open door may never cross that threshold. Flat and repaired tires are replayed. Missing glass uses a reversible window animation. Broken doors and body/engine condition are reported. |
| Street traffic | Up to 24 additional occupied vehicle tracks in either direction, one source at a time. Auto adjusts the receiving limit from 8 to 24. Fixed limits are 8, 16 and 24. Cars arrive gradually, nearby vehicles and sirens first. Local traffic remains active. The visual copies have no collision or replicated occupants. Duplicates and clipping are possible. |
| Police and world | Wanted levels, siren markers, priority for the more wanted player’s traffic, optional host clock and six weather presets. Police dispatch, officer decisions, pedestrians, building doors, collisions, shared passenger seats and story state remain local. |

## Locations, disconnect and rollback

The same 1,414 named places are included under **game/mods/Kerosene/locations.txt**. Use **Teleport → Locations → Reload Locations** and check Total. Waypoint travel uses your own map pin. If the list is empty, check for a nested game directory, doubled extension or missing catalog. Community coordinates can be approximate.

Select **Disconnect** before stopping the companion with Ctrl+C. End the server to invalidate invites. Close the game, retire the entire test copy and restore clean saves. Time and other changes may persist in a save. Keep your previous setup intact.

[Source comparison](RESEARCH.md) · [Test plan](TESTING.md) · [Build](BUILD.md) · [Architecture](ARCHITECTURE.md) · [Security](SECURITY.md) · [Known limits](ROADMAP.md) · [Licenses](THIRD_PARTY.md)
