# Genuine attack path for Nanotech acceptance

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

2026-10-08. Read-only review of COPILOT_HANDOFF.md, current canonical plugin source, and local decrypted Vita/PS3 evidence. No emulator input, spawning, damage-event injection, health fixture, game-code edits, or hardware action.

## Emulator5F8B continuation evidence

Ordinary pad-edge movement reproduced native HP10→9 through state56. Ordinary
wrench input broke existing Nanotech crate24 at frame11797 and its emitted
orbs healed HP9→10 with attraction/respawn logs. Only position fixtures were
used. Saved log: reviewed-fixes-runtime/pad-and-nanotech.log. This independently
confirms injured-player collection; final arrival/sound fidelity remains open.

Subsequent primary-code comparison identifies pad damage as a campaign
material1 rule absent from original PS3 multiplayer. Preserve it as evidence
of the reported defect and healing, not restored authentic combat. Prior lethal
log is56→126/HP0/animation88/respawnphase0, beyond the prepared death57 fix.

## Superseding user evidence — physical Vita1F3C

The user now confirms genuine injury beside the vehicle pad/jump pad and subsequent successful Nanotech healing on physical Vita1F3C. This closes injured-player/heal acceptance by user observation without any fixture. The damage source is not yet identified, and exact arrival effect/sound fidelity remains unverified. At zeroHP the user reports running while sinking, with no death presentation or respawn; see death57-respawn-audit.md. Gatling research is parked. The older AI/second-player dependency assessment below remains a separate, unimplemented combat topic and is no longer a prerequisite for Nanotech acceptance.

## Earlier outcome (superseded for Nanotech acceptance)

**Later user evidence supersedes the healing-test blocker:** the user reports
genuine injury near the vehicle/launch pads and successful Nanotech healing on
physical plugin1F3C. No health fixture was involved. The damage source remains
unidentified; at zero HP the user reports missing death/respawn. This establishes
user-observed healing, not complete arrival/sound fidelity or AI restoration.
The attacker inventory and future combat dependencies below remain applicable.

There is **no presently established AI or second-player attack available in the installed one-player level44 build** that can legitimately complete the injured-player Nanotech acceptance test. Native projectile rendering and real crate hits are established; hostile targeting, player collision reception, attribution and nonlethal HP reduction are not. This is an actual missing combat dependency, not a reason to manufacture an injured player.

The least invasive researched next slice is one **existing red Gatling1AD6, authored142 or145**, retaining its original base ownership, acquisition/LOS, aim/spin/cadence and native1B35 projectile. This avoids moving/spawning another actor, inventing navigation, building a second player/network session, or repurposing a player-operated turret as an enemy. It is a proposed bounded original controller restoration, NOT a ready test or a claimed smallest implementation by instruction count.

## Current attacker inventory

Fresh ELF byte checks confirm all seven controller entry points below are `70 47` (`bx lr`). Registration mappings and authored indices were established in siege-ai-restoration.md; the runtime registry lives in mutable memory and was not newly read from the emulator.

| Authored actor | Native update | Present limitation |
|---|---|---|
| Drone109D, objects25..34 |812E9D8C|Empty controller|
| Ranger torso109E |812EA414|Empty controller|
| Ranger feet109F, objects45..56 |812EA418|Empty controller; plugin only creates appearance/torso|
| Controller173D |8139C358|Empty controller|
| Automatic node/base turret1A63, objects95..114 |814C75F2|Empty controller; current node adapter restores color/allegiance presentation, not acquisition/fire|
| Anti-vehicle turret1BBD, objects171..174 |814C75F2|Empty controller and vehicle-target dependencies|
| Gatling1AD6, objects142..145 |814F2FDA|Empty controller; original retained projectile closure exists|

Current10C2 turret service fires only inside its validated selected/mounted local-Hero branch. Empty turret lowering does not provide autonomous hostile fire. Current107E ship fire is likewise confined to the owned local driver. These are not independent attackers against the same one local player.

## Why existing projectiles do not supply a shortcut

EA7 retains genuine native ray and impact radius events:812CA638->81086A38,812CA75C/834->8108B404. Its original MP projectile lifetime is68 scaled frames. No missing global visibility branch was found. However, the Vita collision-proxy helpers81209D6E/90 merely enable four pointers at81FC331C and ignore their ID argument; cleanup812066A8 disables those pointers. The PS3 equivalents select player proxy sets and exclude the requested owner. Second-player registration and shooter/team exclusion cannot be inferred from these reduced helpers.

Hovership15A5 native impacts now reach the scoped native explosion/radius pipeline. Original normal impact passes the **ship**, not the projectile, as source.81190606 dispatches8108B404(position,mask10,sourceShip,event,radius). Restored effect emission is not proof of Hero receipt or valid self/friendly damage. Campaign vehicle damage code and PS3 manager37F4E0 have different ownership/health rules; the latter explicitly checks event attacker against driver/passenger via362890. No self-hit or friendly-fire acceptance path has been proven, and self-fired splash would not satisfy the requested real AI/second-player attack criterion anyway.

Enabling another gamepad or setting player count2 is not an existing second-player path: current adapters explicitly depend on one local Hero/camera and ACTIVE_PLAYER_COUNT==1; original multiple player collision/owner/render/input lifecycles remain absent. No network setup is required for the proposed single existing enemy slice, but its local authority must faithfully represent original behavior rather than create fake PS3 manager records.

## Exact next implementation dependencies (not performed)

1. Resolve red base41 through config106A+44 and the existing reciprocal authored graph. Gatling142/145 parent238 points to41; blue143/144 point to42. Respect configured Base Defenses, state and destroyed ownership. Do not trust stripped lightpvar1C initialized0 as team.
2. Port original hostile acquisition/LOS helpers PS3744550/744750/744940 and aiming7456E8, spin/fire sequence746DB8..746ED8. First diagnostic phase should demonstrate native-range/LOS decisions against the actual local Hero with no shots; never replace these with proximity damage or forced targets.
3. Validate converted consumed fields: authored Gatling274 is ~.001;278 has a proven conversion error (original3C23D70A versus converted0AD7233C). Safely decode the exact field before using original timing/math. Validate class1B35 model, callback and native constructor ABI.
4. Use retained8151B4E4(position,velocity,owner,visualWords...,threshold,damage) from authentic admitted fire. Native callback8151BFD6 owns real ray movement, collision and impact. It builds event mask10001 using81188C4C and ray81086A38(mask10,ignoreowner). Do not invoke constructor independently as an acceptance fixture.
5. Prove actual player collision and receiver integration: native radius query only publishes to targets with flags34&4000;810861C2 stores the event and targetA8, without subtracting HP. Hero hit consumers include81129104,811429C0,81146D40 and eventually81108B92. Fresh inspection confirms81129104 loads real event2C, converts via81022CBE and calls81108B92;81108D08..24 subtracts/clamps81A0F700. It still uses native armor/difficulty/receiver gates. No direct invocation or bypass is acceptance.
6. Trace source/team resolution and invulnerability through that real hit path, then prove nonlethal damage in runtime. Avoid altering shot damage merely to produce a desired health number; use the original configured values. Keep teardown tied to exact authored generation/owner.

## Acceptance sequence after those dependencies are restored

Prepare a normal broken health crate while full HP; current8228 already proves visible unconsumed orbs. Walk into the existing hostile defense's original engagement area. Record its autonomous acquisition, original aim/spin, visible native projectile, genuine collision/hit record, normal injury/invulnerability and native HP dropping to a positive value below max. A miss or occluding wall must not damage the player; a friendly defense must not select them.

Leave the firing line through ordinary movement, then approach the existing Nanotech. Currentpickup code requires0<current<max, live owned Hero, original childstate2 and emitted sprites, actual proximity, and successful attraction start. Observe one full heal, original attraction/arrival presentation, pickup cleanup and respawn timer. The test must distinguish health recovery from complete arrival-effect parity. Repeat ordinary Quit/reentry to establish no stale hostile target or projectile ownership.

A lethal fall is already a real death/respawn test but cannot establish injured-living Nanotech: currentpickup rejects HP<=0; normal respawn restores maximum. A direct HP fixture, manual damage event, arbitrary projectile spawn, forced turret target, or altered friendliness would not close this acceptance gap.

## Evidence and limits

Primary files: app/PCSA00133/rc3.self.elf; ps3_reference/RC3_PPU.elf; canonical rc3_native_menu.c and rc3_arena_{pickups,turrets,vehicle_weapons,nodes}.inc. Existing detailed source reports: siege-ai-restoration.md, projectile-damage-review.md, vehicle-combat-source.md and base_health_feed.md under ../20261007-subsystems. Handoff8228 is the installed reference; no fresh live-state claim is made here.
