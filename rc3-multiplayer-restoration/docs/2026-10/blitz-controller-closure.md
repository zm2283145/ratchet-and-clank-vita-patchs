# Authentic Blitz Gun controller closure — 2026-10-08

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

Read-only PS3/Vita executable and converted-resource research. No gameplay code, archive, live emulator, physical Vita, inventory or HP was changed. This supersedes older descriptions of `450D78` as a constructor, `27D754` as an ammo helper, or `8BFEF0` as a raw button poll. Shock Blaster39/1863 is not an authentic Blitz replacement.

## Result and implementation boundary

The original base Blitz is a feasible bounded controller port, but it is **not yet a complete implementation-ready native tuple**. The held state machine, shot admission/ammo, twenty-ray spread and damage rules are now recovered. Three concrete dependencies still need closure before exposing the weapon as usable:

1. Translate the original owner/input/held-construction contract into the existing validated Vita local Hero boundary. PS3 owner offsets cannot be copied into the Vita Hero structure. No native gadget tuple for1087 is established; reusing39 silently selects Shock Blaster behavior.
2. Map or port original muzzle, deferred draw and impact effects, including audio handle lifetime. A visible world pickup with callback0/pvar0 cannot run the held controller.
3. Resolve native multiplayer collision proxy/source-team handling for real player hits. Ordinary native hit-event dispatch exists, but that alone does not establish friendly-fire, local-Hero reception or a second player's source attribution.

A source-derived first slice can be local, base-level Blitz only; it must retain the original spread, cadence and damage and explicitly leave upgrades/network replication unavailable. It should not be called complete if effects, authentic owner animation or real damage are omitted.

## Verified resources and identity

PS3 definition `C57120 + 2*80 = C57220`: held class1087, capacity40, definition range80, fire-rate2, base damage4, flags byte+B=2, standing firing animation+C=56, upgrade row17. Actual ray construction below uses32 units, so blindly treating definition range80 as the hitscan distance is incorrect.

Fresh sibling census `blitz-pickup-resources.json`: engine0327CC1A,1087 index52/header006D99F0; animation offsets480/B40/BD0 (three records), six sound descriptors at header+D0. Original PS3 headerB9FBD0. Authored Metropolis1ABD crates are **130,131,132,133**; pvar size90hex, timer+70=30 seconds and enabled+84=1. Class1ABD index93/header72C9F0 has one animation and two sounds. Earlier132..135 shorthand was wrong.

The dropped1087 world child deliberately has no update/pvar and uses animation1/rotation. Held1087 needs private controller state through at least pvar+5C, original owner/aim semantics and correct hand placement. Converted model availability is not controller registration; the legacy Vita callback is stripped.

## Original local admission, events and ammunition

Exact owner routine `33C368(owner, channel)` reads per-slot data at owner+channel*50. Channel0 ordinary weapon path:

- Refuses wrench10, nonzero owner+32E, insufficient held age+470 and global/owner busy conditions. Busy inputs include owner1A6F/70/71, death category20, states66/68 and257C. Additional state-specific animation-age guards remain in the saved disassembly; they must be translated rather than dropped.
- Reads input history via `247DB0(owner+2628)` and masks with slot+460. This routine reads the previous ring entry of the native controller structure; it is not an arbitrary raw Circle edge.
- Uses held-input state slot+458 to enqueue1/2 start/stop events. Only admitted held input proceeds to firing.
- Refuses while owner+334 cooldown is nonzero. For base Blitz flags+B=2, calls `363C04(owner,-1,1)` at33C750. Success enqueues event8 via `8BFA60(owner+1AF0,8,-1,-1,0,0)`; failure enqueues4 at33C814. It then stores native timestamp owner+1AF4[gadget] and cooldown `1 / definition+28 = 0.5` seconds. Dry-fire attempts also take this cooldown path.
- `363C04` checks and subtracts one signed halfword of local ammo at owner+1B34+gadget*2. Nonlocal owners return success without local mutation. Capacity0 means unlimited; the original infinite-ammo option has a separate refill branch. The initial port should not accidentally enable that option.

`8BFEF0(owner+1AF0,0,1,scratch50)` is a linked-list **event consumer**. It selects channel0 events with flag bits0C, checks timestamp/session ordering, unlinks a node, verifies its gadget against the held slot, optionally copies50bytes and returns event byte3. Remote events have extra sequence handling. Its remote event8 call to363C04 does not duplicate local ammo subtraction, because that helper returns early for nonlocal owners.

Thus the correct local contract is one round per accepted queued shot, not per rendered pellet/effect, and no ammo subtraction on release. The existing private inventory should be changed only at the equivalent admitted-shot boundary. Do not fabricate an entire PS3 owner block to satisfy pointer reads.

## Held callback/state and timer contract

`44FA20(Moby *held)` uses held+68 pvar and pvar+50 original player owner. State0 initializes state1, timers and sound handle=-1, resolving the owner through33D4A4. The owner object here is not simply the Hero Moby.

| Trigger/state | Original action |
|---|---|
| Event8 | Select base/upgrade definition; initialize timer6,8,A and mode48; start owner-associated sound handle; set state2; randomize effect fields; set held animation2. |
| Event4 | Class sound4 (empty/dry action). |
| State2, timer6 expires | Set state3; fetch held joint0; emit muzzle44F288; save firing direction; queue450D78 draw; class sound0; apply local camera feedback. No ray damage in this stage. |
| State3, next timer-expired update | Set state6; start recovery timer4; execute near query and twenty rays; set pvar0 to1/rate. |
| State6, timer4 reaches0 | Class sound2, state1. |
| Effect timers8/A active | Queue original deferred draw descriptorBE2F28 through1350F0. |

The usual matching-fire-animation/nonzero-category/alternate-aim branch uses `trunc(ticks*(5+0.5))` for timer6; the other branch uses `trunc(ticks*2.5)`. Timers8/A use `trunc(ticks*(2+0.5))` / `trunc(ticks*(8+0.5))`. Recovery timer4 uses `trunc(ticks*28.5)`. Preserve the branch, signed-width and native tick scaling; do not replace these with wall-clock guesses. The distinct owner half-second gate still applies.

When animation completion is observed, the callback returns to animation1. The owner animation/category check is a separate dependency from held animation2. Event absence or owner release condition stops handle4C through11BBFC and sets it back to-1.

## Muzzle, hitscan and damage

`44F288(held, muzzle)` is a particle/effect stage, not the complete shot. It uses owner aim vectors and random/native billboard factories. `450D78(held)` is a **deferred draw callback**, not a spawn constructor: it validates the live Moby/pvar/owner, projects the stored muzzle and emits the original screen/beam geometry. The initial file named `blitz-constructor-450D78.txt` is a stale filename; use the full `blitz-draw-450D78.txt`.

State3 builds a real hit descriptor: source held Moby, mask10001, bytes3/2, class1087, base close-range damage8. It queries radius1.5 around held position minus1.35*heldD0 plus0.275*heldC0, excluding the Hero. The original near-query pair is2B86AC / ADFF0 /2B8618, followed by207DCC for each target. Native radius-event dispatch8108B404 must not be substituted for ADFF0 merely because both have radius arguments; exact query/list ABI remains to map.

Twenty rays use held joint0 and the original owner firing basis. Ray index `i=0..19` gives angular offset `i*0.32724923/20`; the second rotation accumulates random angle in `[0.52359879,1.57079637]`. Ray distance is32. Retain the original axis construction, ordering and RNG calls for faithful spread.

`44EC68(held,start,end,unused_r6,descriptor,angle_f1)` normalizes the ray direction into the hit descriptor, selects the shooter collision proxy, runs rayA7120(mask10,ignoreHero,0), restores proxies, emits original impact/tracer45EF48 and dispatches207DCC. A target with null+98 is not damaged. For each successful ray, caller saves that target's+98 and temporarily clears it; after all twenty rays it restores every saved pointer. This suppresses repeated hits on one Moby in a single shot. An adapter must perform this synchronously with bounded20 storage and unconditional restoration; it cannot leave fields cleared across frames or apply twenty full damage events to one enemy.

Recovered base damage formula from44F030..134:

- Angular multiplier `a = 1 - 0.5 * 4.16696596 * max(angle - 0.08726646, 0)`.
- Target classification342F24 selects thresholds `(near, middle, far)=(4,7,11.5)` for its qualifying player-like record, otherwise `(7,15,33)`.
- Distance below near: `8*a`; near <= distance < middle: `4*a`; middle <= distance < far: `4*0.6`; distance >= far: `4*0.3`.
- Exact classification type nibble, distance boundaries and event source must be preserved. This is not a flat damage4 shotgun and does not accumulate all twenty rays onto one target.

## Native helper ledger

| Purpose | Original PS3 | Vita status |
|---|---|---|
| Allocate/delete Moby |1F8220 /1F83D8|811789C4 /81178AAC already established. Functional owner/pvar construction still private port work.|
| Joint0 world position |1FA7DC|8117A4B6, established by functional wrench/turret work; validate skeleton and held joint first.|
| Class sound(index,flags,Moby) |27D754|811DEDC4, confirmed. This is not ammo consumption.1087 six sound descriptors exist.|
| Real ray(start,end,mask,ignore,event) |A7120|81086A38; native hit payload81B53E80+18/+20 corresponds to target/point.|
| Publish hit(target,descriptor) |207DCC|810861C2, structurally verified ring/event accumulation. Target+ A8 and highest damage/merged flags behavior match; descriptor layout and receiver remain to validate for this port.|
| Native animation |1FF2A8 /1FF520|Existing81181316 family usable only after exact argument/extended-variant confirmation. Preserve held and Hero animation distinctions.|
| MP proxy admission/restore |2B86AC /2B8618|Existing81209D90 /812066A8 research exposes limited Vita MP proxies; exact shooter/team parity unresolved.|
| Nearby hit list |ADFF0|Not freshly mapped.8108B404 is not asserted equivalent.|
| Impact/tracer |45EF48|Not mapped/ported in this pass.|
| Muzzle and deferred draw |44F288 /450D78|Need own bounded port and exact native draw/texture helper mappings.|
| Owner sound handle begin/end |11B804 /11BBFC|Not mapped here; separate from class sound. Must release on switch/death/scene teardown.|
| Owner firing/recoil transition |3583F0|Not assigned a semantic/native equivalent yet; direct call with(owner,-1) is retained evidence.|

## Bounded implementation sequence and acceptance

First finish the owner admission/animation mapping and choose an arena-owned identity contract that does not mutate a campaign weapon into a different one. Keep the existing UI-only request queue and stream teardown transaction: no callback can outlive its model/sound resources. Use resident1087 only after exact class/model/animation/sound validation, and keep its functional held instance distinct from dropped crate art. Resource cleanup must stop sound handles, clear queued draws through native lifetime rules, restore any temporary hit admission fields and remove only the owned object.

Then implement the complete base state machine and original effect closure in a separate include, with explicit live owner, phase, modal, mount, death, scene-span and generation guards. Translate semantic owner fields from actual Vita producers; do not fill guessed PS3 offsets or globally enable stripped MP paths. Do not broaden wheel/setup availability until functional admission, rendering and teardown pass.

Offline tests should compare timer scaling, state2→3→6 ordering, one-round event8 admission, dry event4, angular/distance damage boundaries and duplicate-target restoration against this source. Runtime acceptance must use ordinary input and real scene targets: authentic held/pickup art and sounds,20-ray wall spread, real crate/contact response, partial/empty ammo switching, death/reconstruction, Quit/reentry. Actual player damage/team filtering requires real hostile/second-player attacks; no HP fixtures or manually injected damage events count.

Evidence: local PS3 ELF; `blitz-update-44FA20.txt`, `blitz-fire-44F288.txt`, `blitz-hit-44EC68.txt`, `blitz-draw-450D78.txt`, `blitz-owner-admission-33C358.txt` (actual entry33C368), `blitz-event-consumer-8BFEF0.txt`, `blitz-ammo-363C04.txt`, `blitz-constants-and-ammo-xrefs.json`, and sibling `blitz-pickup-resources.json`. Constant JSON includes both raw uint32 and float interpretations because several C71D40..50 entries are integer timer constants, not tiny floating values.
