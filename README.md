![ViceFusion — two-player sandbox](docs/art/vicefusion.svg)

<p align="center">
  <strong>v0.5.0 Preview 2</strong> &nbsp; · &nbsp; Windows x64 &nbsp; · &nbsp; Private LAN &amp; Hamachi
</p>
<p align="center">
  <a href="TESTING.md"><strong>Install &amp; test</strong></a> &nbsp; / &nbsp;
  <a href="#start-a-room">Host &amp; join</a> &nbsp; / &nbsp;
  <a href="#game-modes">Game modes</a> &nbsp; / &nbsp;
  <a href="BUILD.md">Build from source</a> &nbsp; / &nbsp;
  <a href="AUDIT.md">Security review</a>
</p>

Meet a friend at Ocean Beach, cruise the coast, then see who can outrun the other for 90 seconds. ViceFusion adds a private two-player room to Kerosene with shared driving, a live scoreboard and three opt-in competitions.

> [!IMPORTANT]
> **Development preview.** Encrypted localhost tests passed. Two-PC gameplay, visuals and stability still need testing. Use a separate installation and disposable saves. Read the [security review](AUDIT.md) and [setup checklist](TESTING.md) before loading the mods.

## Start a room

Both players need **Preview 2**. Follow the [installation checklist](TESTING.md) first. For Hamachi, get both PCs online in the same Hamachi network before opening ViceFusion.

<details>
<summary><strong>Upgrading from Preview 1?</strong></summary>

Both PCs need the new addon and companion. Close the game and both old companions. Extract preview 2 into a fresh folder. Keep the old folder for rollback. In an isolated preview 1 test installation, back up the current mods, then replace the three native files in **mods** with the versions from **game/mods** in this ZIP. Leave the Kerosene data folder alone. The loader and named locations are identical to preview 1. Run the new **bin/ViceFusion.exe** from the new folder. For a fresh installation follow TESTING.md.

</details>

### Host

1. Open `bin/ViceFusion.exe` and press <kbd>H</kbd>.
2. In the game, open <kbd>F4</kbd> → **Addons → ViceFusion → Network Settings**.
3. Select **Use my Hamachi IP**, or enter your private LAN IPv4 in **Direct Connect**. Leave the port at `37941` unless you’ve changed it. The default `127.0.0.1` only works on your own PC.
4. Go back, check **Destination** and choose **Enter Room**. Send the full **VF2** invite from the console privately to your friend.

> [!CAUTION]
> The invite contains your address, port, certificate pin and guest credential. Anyone with the ticket can try to take the guest slot until the server stops. Keep it out of screenshots and public chats.

### Guest

1. Open `bin/ViceFusion.exe`, press <kbd>J</kbd>, paste the complete invite and press <kbd>Enter</kbd>. Input stays hidden.
2. Check that the destination matches your friend’s address in the console and in the game.
3. Open <kbd>F4</kbd> → **Addons → ViceFusion → Enter Room**. The invite supplies the address. You can both keep the default player name.

<details>
<summary><strong>Hamachi troubleshooting</strong></summary>

- **Button missing** — Check **Security & About**. It should show 0.5.0 preview 2. Check the active runtime’s mods folder and restart after changing the files.
- **No adapter found** — Start Hamachi, then reopen the companion and press H. The companion expects one active LogMeIn Hamachi Virtual Ethernet Adapter with a preferred 25.x.x.x IPv4 address.
- **Wrong address** — Use only the host’s IPv4 in Direct Connect. Leave 37941 in the separate Port field. The guest only needs the complete VF2 invite in the companion.
- **See console** — Check the exact message. Confirm that the host can see the friend online in Hamachi and that the guest sees the intended destination. Keep the full invite private. There is no automatic fallback to the public internet.

</details>

### Meet at Ocean Beach

Choose **Teleport → Locations → By Region → Vice Beach → Ocean Beach** on both PCs. Close the menu to see your friend’s distance, wanted stars and activity. If the overlay is missing, check **Show HUD** and the trainer’s clean mode.

For a shared drive, both select **Shared Streets → Mirror nearby cars**. Start with **Auto** and check the car count on that page. The guest can also enable **Follow host time & weather**.

## Game modes

![Steering wheel, crown, reticle and siren icons for the four modes](docs/art/modes.svg)

Pick the same game under **Activities → Your pick** and meet within **120 m**. When both players are eligible, a three-second countdown begins. Either player can choose **Return to Free Roam** at any time.

| Mode | How to win |
|---|---|
| Free Roam | Explore together. Activity scoring is off. |
| Crown Run | Carry the crown for 45 seconds in total. Come within 3 m on foot or 6 m if either player drives to steal it. Separate by more than 10 m to rearm a tag. |
| Lock Duel | Both on foot. Hold the reticle on a visible rival for 0.7 s at 1.5–55 m. First to five points wins. Simultaneous locks cancel. This is a nonlethal scoring game. |
| Hot Pursuit | Both drive. Catch the runner by staying within 10 m for two seconds, or escape for 90 seconds. The chaser is the other player. |

Rounds pause for stale positions, a teleport, missing vehicles in a chase, driving during a duel, or exceeding the active distance limit. Rematches begin after eight seconds with a new countdown. Roles alternate for Crown Run and Hot Pursuit.

## What syncs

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

---

**Project docs** &nbsp; [Architecture](ARCHITECTURE.md) · [Source comparison](RESEARCH.md) · [Security](SECURITY.md) · [Known limits](ROADMAP.md) · [Changes](CHANGELOG.md) · [Licenses](THIRD_PARTY.md)
