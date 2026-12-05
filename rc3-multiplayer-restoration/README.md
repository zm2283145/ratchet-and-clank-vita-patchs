# RC3 Vita multiplayer restoration

**October 8, 2026 development snapshot.** This restores original multiplayer systems in the USA Vita release of *Ratchet & Clank 3* (`PCSA00133`) using a taiHEN plugin and converted resources from legally owned games.

The tested target is **one local player in Siege on Metropolis (level 44)**, entered through **Multiplayer → Local Play**. Network play, multiple players, other maps/modes and complete combat are unfinished. This is an experimental source release, not a finished multiplayer mod.

## What works, and on which build?

The source here is newer than the build last tested on physical Vita. Compilation and host tests do not establish correct behavior in the game.

| Checkpoint | Evidence |
|---|---|
| Physical Vita `1F3C4D75…` | Starts with updated traversal/map resources. The tester confirmed injury followed by Nanotech healing. This older build has the traversal, death and wheel issues below. |
| Installed Vita3K `5F8B2E7A…` | Real pad-edge injury and healing observed; a real fall reached the respawn map and returned to a grounded base spawn at full health. Other features were observed in earlier emulator runs. |
| **Published source:** native `4B45D34E…`, emulator `8759C1BA…` | Strict builds, eight actual-source host suites and independent source reviews passed in development. **Neither newest candidate has been installed or runtime tested.** Public host tests report optional native-reference checks separately. |

| System | Implemented / observed in development | Remaining limits |
|---|---|---|
| Menus and player | Native title/local-play path, staging, visible multiplayer character, original camera, movement and double-jump; hold-jump pack behavior removed. | One-player Metropolis scope; rerun movement on newest hardware candidate. |
| Original UI | Health/Siege meters, radar, tactical map, pause, weapon wheel and setup modals render in emulator runs. Newer code centers icons and shows names/ammo. | Older physical build lacks wheel updates. Real base combat is not established. Unsupported advanced options remain locked. |
| Nodes and crates | Native wrench capture/detach, supply unlocking and captured-node respawn observed. Crates respond from four approaches after transform repair. | Red-team recapture, full combat authority; some authored supplies are below the playable floor. |
| Weapons and pickups | Native N60 and Flux controllers; Flux scope and scoped firing. Node-linked Flux crate produces a rotating original drop, grants ownership/ammo without autoequipping and resets next match. Nanotech healing confirmed on Vita. | Other weapons/items, complete pickup effects/sounds and hit attribution. Flux tutorial suppression and exact zoom behavior remain open. |
| Traversal | Jump-pad flight/landing and Swingshot attach/release/reacquire observed in earlier runs. Native Swingshot model/tether restored. | Physical build fails Swingshot acquisition from Flux/wrench and drops off magnetic walls on pause. New fixes need testing. |
| Respawn and quitting | Repeated fall/base/captured-node respawns and Quit/reentry observed in earlier emulator runs; held weapons reconstruct. | Physical lethal damage can leave the player sinking/running. Latest death fixes need acceptance. |
| Hovership | Node unlock, boarding, flight/camera, passive descent, dismount/reboarding, native shots and ammo regeneration observed. | Target damage, destruction/respawn and other vehicles. Hull remains visibly grey despite team-color data reaching draw records. |
| Player turrets | Both authored mounts support aiming, original reticle, alternating projectiles and dismount. | Target damage, secondary sight/lock and automatic defense AI. |

### Newest changes awaiting runtime testing

- Swingshot equipment page: hold **Triangle + R**, select the top entry, release and return controls to neutral. Original icon/name, no ammunition counter; unsupported slots remain unavailable.
- Defer Circle arbitration until the current target scan so wrench input cannot preempt a valid attach request. This does **not yet prove every Flux-origin failure is fixed**.
- Preserve magnetic-boots availability across pause.
- Remove an inappropriate campaign damage-material policy from multiplayer Metropolis. Pad-side injury was not a deliberate damage-test zone.
- Route supported damage deaths into respawn and normalize an unsupported campaign death/animation path.
- Nanotech arrival timing/effect layers and particle ownership/teardown handling.
- Reserve and verify SDK metadata space to avoid the converter crash seen with this larger plugin.

### Still to reverse and implement

- Remaining weapon controllers/models, item pickups, animations/sounds and complete staging options.
- Reliable Swingshot acquisition from every weapon, manual selection, chaining and death cleanup on hardware.
- Every lethal-damage path, countdown/selection/teleport transition and grounded node/base respawn.
- Enemy/base-defense AI, damage attribution, real player/base/vehicle combat and vehicle destruction/respawn.
- Vehicle/pad team visuals, remaining turret behavior, magnetic traversal and unresolved supply placements.
- Node/bridge texture fighting and black flickering lines: **also reported on physical Vita**, not established as emulator-only defects.
- Additional maps/modes, more than one player and networking.

See [current research and checkpoint hashes](docs/2026-10/INDEX.md). Older notes may describe superseded prototypes.

## Build and test on your own Vita

### 1. Requirements

- A taiHEN-capable Vita, VitaShell and the **USA Collection title `PCSA00133`**. Other executable revisions/regions are not validated.
- Your own extracted/decrypted Vita RC3 resources and PS3 RC3 multiplayer resources. No game executable, archive, converted asset pack or SDK is distributed here.
- Windows, PowerShell, Git and VitaSDK including taiHEN headers/import libraries. Set `VITASDK` to your SDK directory; scripts default to `C:\vitasdk`.
- Python and .NET conversion dependencies in [asset setup](docs/ASSET_SETUP.md).

**Read asset setup before installing. The plugin alone cannot supply missing levels/models/UI.** The documented conversion pipeline reproduced all 22 files in the tested resource set; the guide lists exact required inputs and hashes.

The existing automated draft-release workflow builds the **Collection audio/override plugin only**. It does not supply the RC3 restoration plugin or a ready-to-install resource pack.

### 2. Get and build the source

```powershell
git clone https://github.com/zm2283145/ratchet-and-clank-vita-patchs.git
Set-Location ratchet-and-clank-vita-patchs
$env:VITASDK = 'C:\vitasdk' # change to your SDK directory
.\build_collection_fixes.ps1
.\rc3-multiplayer-restoration\plugin\build_rc3_native_menu_lobby_test.ps1
Get-FileHash .\rc_collection_fixes.suprx -Algorithm SHA256
Get-FileHash .\rc3-multiplayer-restoration\rc3_native_menu_lobby_test.suprx -Algorithm SHA256
```

Both builds stop on errors. Keep the printed hashes with your report; different toolchains can produce different hashes. Native plugin output is one directory above `plugin/`. See [host regression tests](tools/README.md) for optional developer checks; these do not emulate native rendering or physics.

### 3. Prepare resources

Follow [ASSET_SETUP.md](docs/ASSET_SETUP.md), including its required inputs and reproduction limits. It covers converters, traversal grafts, UI/map resources and overlay layout. The old donor-only conversion is not the complete current resource set.

Physical Vita uses loose replacements under `ux0:data/rc_override/rc3/`, preserving the documented `psp2data/...` paths. Hardware setup does not require replacing your original `rc3.psarc`.

### 4. Install the plugin layers

Fully close the game and back up active configuration, plugins and overlay files being replaced. Transfer using VitaShell USB or its displayed FTP address.

1. Install [`ioplus.skprx`](https://github.com/TeamFAPS/PSVita-RE-tools/blob/master/ioPlus/ioPlus-0.2/release/ioplus.skprx) under `ur0:tai/`.
2. Copy the built Collection plugin to `ur0:tai/rc_collection_fixes.suprx`. It supplies the RC3 loose-file overrides. Earlier versions were named `rc1_audio_fixes.suprx`; replace that entry rather than loading both.
3. Copy the built **native** `rc3_native_menu_lobby_test.suprx` to `ur0:tai/rc3_restored_menu_test.suprx`.
4. Merge this excerpt into the active taiHEN configuration, preserving unrelated entries and avoiding duplicates:

```text
*KERNEL
ur0:tai/ioplus.skprx

*PCSA00133
ur0:tai/rc_collection_fixes.suprx
ur0:tai/rc3_restored_menu_test.suprx
```

Keep the Collection override plugin before RC3. Copy generated resources into the overlay tree, read them back and compare SHA-256, then reboot and relaunch. Select RC3 → **Multiplayer → Local Play**, and use **Metropolis / Siege**. A map name appearing in a menu does not establish that the map is supported.

**Never install `rc3_emulator.suprx`, emulator hooks or test helpers on hardware.** [Vita3K notes](docs/EMULATOR.md) describe the separate developer build.

### 5. Controls and acceptance tests

| Input | Action |
|---|---|
| Cross | Jump; press again for eligible double-jump. Confirm respawn after countdown. |
| Square | Wrench. Face a node crank, engage, then turn with the stick. |
| Triangle | Nearby eligible vehicle/turret interaction takes precedence; otherwise hold for wheel, choose direction and release. |
| Triangle + R | New, untested equipment page; top Swingshot entry. |
| Circle | Fire, or hold to attach/swing at a valid target; release to detach and press again for the next target. |
| L with Flux | Scope; L + R zooms inward with default controls. Rear-touch zoom-out is source-mapped but unverified in game. |
| Select | Tactical map; D-pad chooses eligible owned base/captured node during respawn. |
| Start | Pause; use Quit/reentry for lifecycle checks. |

Start a fresh match and inspect HUD/wheel, movement and double-jump. Capture a node, open crates from different sides and acquire Flux. Check manual Swingshot selection and automatic acquisition from N60, Flux and wrench; release and chain targets. Pause/resume on a magnetic wall. Check jump-pad launch/landing and unwanted injury. Collect Nanotech after genuine injury and observe arrival effects. Test a fall, base respawn, captured-node respawn, rebuilt weapon and Quit/reentry. Check vehicle/turret controls; projectiles alone do not prove target damage.

If zero health leaves you sinking/running, that is a failed death test. A forced position change is not evidence of a successful respawn.

### Logs and rollback

The append-only log is `ux0:data/rc3mp/native_menu.log`; start at the newest startup/arena section. Reports should include platform, Git commit, plugin SHA-256, resource-generation details, exact inputs, expected/actual behavior and a small relevant log excerpt. Remove personal paths/network details.

To roll back, fully close the game and restore the previous RC3 plugin and matching changed resources/configuration. To disable restoration, remove its title entry and restore/remove its overlays as appropriate, preserving unrelated Collection settings. Reboot before testing. Keep your own known-good copy: historical research builds are not all safe fallback versions.

## Layout and provenance

- `plugin/`: current native source, subsystems and build metadata.
- `tools/`: converters/research utilities, emulator adapter and tests.
- `docs/ASSET_SETUP.md`: resource preparation and reproducibility limits.
- `docs/2026-10/`: latest reverse-engineering findings.
- `tools/Replanetizer/`: modified GPL Replanetizer snapshot; preserve its included licenses and attribution.

Only authored source/tools/documentation are published. Supply legal inputs locally; do not commit game dumps, converted resources, device logs, private configuration or SDK files.
