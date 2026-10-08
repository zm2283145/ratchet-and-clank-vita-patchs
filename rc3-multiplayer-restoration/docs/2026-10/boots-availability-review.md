# Gravity Boots native gates and bounded arena availability

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

Read-only review, 2026-10-07. Parent owns `rc3_arena_traversal.inc`, native Hero-frame callouts, and runtime validation. No boots implementation or deployment performed by this reviewer.

## Availability is acquired state, not a per-frame mirror

`81A0FDAC[gadget]` is the native acquired/available byte used by equipment and movement. `81100344(gadget)` checks it, sets this byte and `81A0FE48[gadget]` to one, invokes `811774C8`, may initialize ammo, and updates quickselect arrays. It is therefore unsuitable as an arena-only grant function. `81174B36` clears the 0x9C-byte FDAC array at reset. The serializers at `811D7D90` and `8122C21C` read FDAC into output records. The interpretation that FDAC is automatically rebuilt every Hero update is unsupported.

`81A0FB70` is a per-gadget bitfield array. Native constructors set individual flags (for example bit5 at `8125342E`, `812A6A7A`, and `812C63E2`); this array is not a substitute boolean for FDAC. Do not alter either array permanently or call the acquired-item function for temporary multiplayer equipment.

The scoped approach is to preserve FDAC[11]/FDAC[13], set only the needed bytes during the validated local arena Hero-owner call, and restore them immediately afterwards. The parent moved this boundary around `81124126`, which covers the actual retained equipment and movement logic. Resource readiness and exact gadget/class identity checks remain necessary. The temporary availability must not overlap a save operation; no serialization call appears directly in the audited Hero-owner routine, but a complete transitive save audit has not been performed.

## Exact Gravity Boots behavior

Gadget13 is the Gravity Boots row, class00AD, locale53. The Hero's collision material is recovered by `8108DD34`: low five bits of collision result `81B53E80+1C`, or -1 for invalid/31. `81107294` copies this material to `81A0E320`.

`81111ED6` resets the transient surface flags and fixed Hero state `81A0CEB0+368`. Materials **2, 0x11, or 0x12** pass the magnetic-surface branch at `81111F70..7A`, subject to the retained movement cooldown checks. It sets `81A0E329=1`. Normal Hero mode (`81A0F494==0`) plus FDAC[13] then sets `+368=1` at `81111FDE`.

`8111368A..E8` requires both E329 and FDAC[13], checks native equipped gadget/controller state, requests gadget13 through `81A0F4AC`, and queues its native equipment transition. `81119016`, `811191B8`, and `81137B90` also check FDAC[13] in the retained movement paths. The adapter should never force the material, E329, +368, Hero orientation, or velocity.

The scoped `81124126` Hero owner calls surface detection `81111ED6` at `8112418A`, then the retained state/equipment updates, and camera routine `81120992` at `81124690`. The latter checks +368 and derives its down direction from the native Hero orientation basis. `81122622` suppresses the ordinary terrain-tilt response while boots are attached. These retained paths provide the actual surface attachment and camera behavior; no replacement gravity simulation is needed.

## Runtime validation still required

Confirm class00AD is present in the current gadget stream before exposing gadget13. Check the native class/remap identity and current local live-Hero/level44/multiplayer ownership conditions. Walk onto an authored material2/17/18 surface and verify E329, +368, gadget13 selection, camera rotation and continued walking. Walk off and verify the original detach path. Confirm both temporary FDAC bytes restore after every call, after death, and before quitting, and that inventory does not gain either item.

Useful bounded diagnostics: collision material E320; E329; +368; selected/requested gadget CE8C/F4AC; FDAC[11]/[13] outside the override; gadget stream readiness and class slots. Actual wall-walking remains unverified until that runtime test.
