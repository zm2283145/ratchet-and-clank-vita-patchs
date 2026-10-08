# PS3 crate semantics for the Vita adapter

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

Read-only executable research, 2026-10-07. Evidence: `ps3_reference/RC3_PPU.elf`, `analysis_v23/ps3_lin.pkl`, current `rc3_native_menu.c`, and the verified N60 capacity report. No plugin edits or runtime tests.

## Immediate implementation boundary

**Respect authored pvar +0x84. Zero means hidden/disabled until an explicit conditional enable, not an available crate and not an ordinary respawn countdown.** PS3 update `0x73BA18` initializes zero-availability crates at `0x73BD34` by hiding flags (`|0x41`, clear `0x1000`), clearing Moby +0x98, stopping sounds, and setting state6. Authority callback `0x73B290` refuses state6 respawn when +0x84 is zero. External helper `0x73A144` explicitly sets +0x84=1, then resets through `0x73A024`; it assigns default 30 seconds before initialization or 30000 milliseconds after initialization. Callers of this external enable remain unresolved in this pass; do not invent capture/node conditions.

**No class in the proven crate mapping awards the N60 (PS3 MP weapon1 / Vita campaign gadget47).** Consequently there is no authentic existing N60-specific crate grant to implement from this mapping. Giving 500 N60 rounds for any weapon crate is a custom rule, not reconstruction. The smallest accurate next change is availability gating, followed by a health pickup or a specifically supported streamed weapon. Current plugin streaming/equip support is concretely proved only for gadget47/class0x18BE/projectile0x1851.

## Class and capacity data

`0x73A2C8(class)` maps crate classes to PS3 MP weapon IDs:

| Class | MP ID | Base max ammo at table +0x1E |
|---|---:|---:|
| 0x1ABA | 5 | 8 |
| 0x1ABB | 4 | 15 |
| 0x1ABC | 3 | 8 |
| 0x1ABD | 2 | 40 |
| 0x1ABE | 7 | 250 |
| 0x1ABF | 12 | 8 |
| 0x1AC0 | 9 | 0 |
| 0x1AC1 | 6 | 6 |
| 0x1B09 | 15 | 0 |
| 0x1B0A | 12 | 8 |

Unmatched classes return -1. Inverse `0x73A384` supports only IDs2,3,4,5,6,7,9. These IDs are not Vita gadget IDs; zero capacity does not prove an unusable item. Weapon definitions start at `0xC57120`, stride0x80. Halfword+0x1E is capacity; signed byte+0x21 selects upgraded row. Base N60 row1 has500, upgrading to row16. Do not infer campaign IDs from this table. Pickup-model mapping `0x739C14` is separate (e.g. IDs2/3/4/5/6/7/9 map to classes1087/1096/1089/108A/1098/10A4/10A7).

## Break, pickup, respawn are separate stages

Main update is `0x73BA18`, authority callback `0x73B290`, replicated event receiver `0x73ACEC`.

1. State0 initializes +0x70 authored seconds to milliseconds and +0x7C from class mapping. Availability nonzero enters state1; zero enters hidden state6.
2. State1 consumes hit event index+A8, mask0x0B030001, ignores type0x02000000, requires signed word hit+0x2C>0. Hit attacker Moby+0x20 resolves through `0x33DC88` to PS3 owner. Local owner drives predicted break; authority handles nonlocal/unresolved attribution. Both deduplicate event0 with `0x341D90`.
3. `0x73AF70(crate,owner)` **sends event0**, not an inventory award. Near attacker (distance squared<4) with no other owner nearby (distance squared<20 from attacker) gives zero delay; otherwise delay250 via `0x341CC8`. Random class1F1E adds a one-byte weapon ID payload.
4. Predicted state2 hides crate and waits. After counter exceeds integer(90.5 * global float0xC1DE68), it rolls back to state1 if confirmation did not arrive. Initialized multiplier1 means91 updates. This is not the30-second respawn.
5. Event0 receiver accepts states1/2, breaks/hides, advances through state3 into state4, and spawns appropriate pickup child through `0x739DA8`. State4 detects player proximity (distance squared<4) and eligibility; local prediction stores owner ID at pvar+0x88 and enters state5.
6. Authority callback in state4/5 sends event1 with four-byte owner ID and delay250. Event1 receiver resolves owner through `0x33CB60`, calls give `0x73A438` when state4/5, hides crate, destroys/cleans pickup child, records network time (`[0xC55C24+0x2C0]`) at pvar+0x74, and enters state6. Local state5 also has a91-update fallback give path.
7. State6 authority requires +0x84!=0 and +0x70>0, then elapsed network milliseconds>+0x70. It schedules deduplicated event2 with delay250. Event2 resets via `0x73A024`, plays sound ID0x15 through `0x27DB88(0x15,0,crate,0)`, and respawns health child as appropriate.

## Award semantics

`0x73A438(crate,owner)` rejects null owner, nonpositive health at owner+0x2568, and owner state+0x19EC==0x14. For mapped weapons it invokes `0x8C0318(owner+0x1AF0,id,0)` then **sets full ammo**, rather than adding a fixed amount. Capacity uses upgrade bit in owner+0x1AF2 to choose base/upgraded row. It stores the capacity halfword into owner+0x1B34+2*id (`0x73A56C..70`). Local notification uses definition signed halfword+0 and `0x21EB90`.

For health class0x1AF2, it updates/consumes child through `0x769288`, clears pvar+0x78, and copies max-health float owner+0x2648 to current-health float+0x2568 (`0x73A72C..34`): **full heal**. Local auxiliary timer is integer(90.5*multiplier); notification/status uses `0x34408C/0x3441CC(owner,15)` or text0x1250. These PS3 owner offsets must never be copied into Vita.

For locally owned pickups, sound index1 is dispatched through `0x27D828(1,0,crate,0x1ABA)` at `0x73A49C..AC`, then modified by `0x27DDD0` using vector(0,0,0.5,0). The exact vector semantics were not established. Preserve distinction between pickup sound1 and respawn generic sound0x15.

## Proven Vita reuse and limits

Retained helpers: hit lookup0x81189B0A, break effect0x814ECA68, set state0x8118189C, class sound0x811DEDC4. Current adapter predicts break then waits authored seconds and restores; it does not yet implement the dropped-pickup stage or an inventory award. The native crate update0x814EC94F is a stub.

Vita native `0x81135C26(gadget,amount)` adds ammo and clamps to mapped capacity. For a proven future full-refill award it can clamp a validated maximum amount, but it does not establish ownership, mapping, or asset readiness. N60 ammo is word `0x81A0F900+47*4`; v126 independently validates/saves/restores its capacity500. Replenishment must preserve selection; current equip helper intentionally no longer refills on ordinary weapon switching.

Implementation order: gate availability first; model available/dropped/consumed separately; resolve local valid attacker/pickup ownership; grant only supported, correctly mapped inventory; start respawn after successful consumption; restore authored presentation on expiry. Do not fabricate grants for unsupported weapons or force hidden +84-zero crates active. A single-player offline adapter may replace replication delays with a documented deterministic local transaction, but that is an explicit simplification.
