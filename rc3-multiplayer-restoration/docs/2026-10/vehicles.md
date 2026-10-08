# Native vehicle restoration audit

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

Status: first bounded boarding/flight/dismount include written, strict compile checked. No vehicle adapter deployed or claimed working. Vehicle weapons, damage and respawn remain separate audits.

## Authored Metropolis vehicles

Level44 contains exactly two class107E Hoverships, Moby indices43 and44. Their converted pvar records are1104bytes (0x450), at gameplay pvar offsets20992 and22096. Their authored positions are approximately(836.10736,394.55045,342.5517) and(674.76,283.42413,342.5517). There is no authored107C Turboslider or107F tank in this level. The Horizon Forge overlay independently identifies107E,1104-byte pvar, height ceiling/floor at300/304, boundary cuboid3EC, and18barrier references308..34C.

Vita class registry810A1EB6 binds107E to812E21AF,107C to81040D95, and107F to the812E2A33 stub. PS3 registry binds107E to30F90 and107C to28778. The original vehicle manager's large PS3 owner/pool must not be fabricated in Vita memory.

## Retained Hovership behavior

Native812E21AE initializes through812DF06C and continues rendering through812E14B8 in MP. Its local states explicitly skip the campaign entry and driving service when mainctx+C8 is nonzero. Its damage/respawn812E1F1E, sound812E1236, and visual steering812E0EBC are also skipped by the MP tail branch.

The original initialization812DF06C writes only within the authored0x450 pvar, sets movement fields290..2BF, effects3F0..3FF, hit points30/max34, particles350/354, and attachment/velocity fields. It calls native owner attachment8117A2D6, so the genuine class/skeleton prerequisites still apply. Do not call this initializer a second time after the native Moby already initialized.

Native812E0398 is the passive gravity/friction integrator, calling collision solver812DF684. Native812E0456 is the driver integrator. Solver812DF684 explicitly has an MP branch: it skips campaign Hero-render mutation and the campaign class1E6F proxy callbacks at812DF6DE..72C. This makes the solver a promising primitive, but its remaining pvar dependencies, input ABI, boundary references and collision writes still require audit before an adapter calls it.

## Entry and exit evidence

Native campaign entry at812E2528 requests Hero state31 through81141DA6(31,0), selects animation0D through8110F812(0D,0,15), attaches the Hero through812DE9DC, writes fixed-state19E0=vehicle, hides the Hero's ordinary render field9C, assigns stanceF6BC=1D, and sets vehicle state4. The same surrounding callback also calls campaign prompts8119A990, campaign message81104B9A, and mission globals; it is unsuitable as a blanket callback replacement.

812DE9DC copies vehicle velocity290..29C to Hero movement110..11C, obtains native vehicle joint8 directly into the Hero Moby position, copies that pose to the fixed-state position80..8C/orientation90..9C, and sets25E5. It assumes a valid vehicle skeleton and fixed-state25C0 Hero. Joint-count and native animation-record guards are mandatory.

The state31 initializer is81148584, reached by the81141F3A jump table. It sets state-familyF47C=9, input/animation flagsF498/F49E/F49D, and clears the1CE0 motion block. Passing initialize-animation0 matches the native Hovership entry, which immediately requests its own0D animation.

Native campaign exit812DEAB2 clears fixed-state19E0/19E4 and state31, but also invokes class1E6F proxy callbacks and hides the vehicle model while repositioning. It is not a safe direct MP exit. The independently verified native relocation81130D8E(position,orientation,state,cameraReset), used by the respawn/teleport restoration with its exact guards, is the preferred local exit primitive once a collision-safe dismount position is derived from original behavior.

## Shared primitives and remaining dependencies

The turret agent mapped the shared PS3 camera controller:1508E0→Vita810F93A8 initializer,152038→810FA7BE controller,153290→810FBA10 camera application. Its current ABI/lifetime notes are in player-turret-native.md. Camera ownership needs the same explicit local owner preservation already required by crank mode5; no generic acceptance of arbitrary alternate camera records.

Projectile PS3432CE8 maps to Vita812CA94E, allocating native class0EA7 with0x80-byte pvar. Owner+10 and damage+14 survive. Vita argument ABI and model readiness still need validation before vehicle weapons invoke it.

Implementation priorities: exact live vehicle/model/pvar validation; local entry/dismount lifecycle; retained flight controls and collision; camera/driver attachment; weapon firing; vehicle health and respawn. AI is separate and remains outside this audit. No vehicle implementation is complete merely because its static authored model is visible.

## Collision count audit and scoped implementation

`rc3_arena_vehicles.inc` wraps offset2DF684, signature `2D E9 F0 4F 2D ED 0E 8A` (push9 integer registers, vpush14 floats). ABI is integer return, `(uintptr_t vehicle, int multiplayer_occupant_count)`. All uses of the incoming second integer were audited across812DF684..812E0396:

- 812DF698 stores its byte at frame+7C; SP overwrites this at6E6 and reads it at812E031A for SP Hero render restoration. MP bypasses that restoration.
- 812DF6A0 stores its word at frame+74. The only reads are812E02F6 and812E0302, controlling a loop which dereferences frame+40+i*4 as Moby pointers and restores each model from class+10. The retained MP prelude never constructs this occupant table.
- Retained driver812E0456 calls at812E0920 without supplying a valid count. Passive812E0398 similarly calls at812E0450, leaving r1 as its pvar pointer.

The hook forwards every ordinary caller unchanged. Only the synchronous adapter-owned flight call, exact current ship, exact Hero31 attachment, current match generation, and complete ship preflight permits count0. A failed synchronous ownership preflight returns0 without entering the unsafe solver. It does not patch MP mode or manufacture the absent occupant array. The passive integrator is not invoked by this first slice.

Exact Metropolis dependencies read from converted gameplay: both ships use barriers69..74 followed by12x-1, boundary cuboid20, path43C=-1, ceiling390 and floor320. Native MP initialization sets3BC=1 and auxiliary2. Flight requires these exact values, present barrier class/model pointers, intact ship model, and skeleton joints6/7/8 (engine effects and driver seat). The native model/pvar initializer is never repeated.

Entry uses the retained narrow812E2528..2570 sequence, requiring validated Hero animation13 and idle/current animation records. Its interaction sphere uses native default3.0 privately because native MP init skips the SP pvar444 default and leaves authored-1. This is a bounded local admission policy; it must not be represented as a verified port of the entire PS3 multiplayer vehicle manager. Only the two authored level44 ships are admitted.

Dismount reproduces812DEB30..812DEC50's view-right XY2.5/Z+.7 target, native ray81086A38 and sphere810881CE collision correction, and then independently verified native Hero relocation81130D8E. The ship's model is temporarily removed exactly for the local collision queries/relocation and immediately restored. Camera preflight matches the ordinary native record and first-free-record selection; no alternative camera records are accepted. No campaign class1E6F proxy is called. Teardown clears only the exact owned attachment/render fields, releases the hook, and invokes no world solver after unloading starts.

Integration APIs: `arena_vehicles_service()` on the existing game owner frame after Hero update; `arena_vehicles_release()` before world teardown; `arena_vehicle_active()` and `arena_vehicle_near_interaction(hero)` for modal/selector/turret admission coordination. Triangle must belong to an eligible native interaction before the wheel. Turret coordination remains required before combined testing. Held driving uses the original native pad and physics. First runtime tests must verify admission, camera, acceleration/steering/altitude/collision, release/repress Triangle dismount, death, quit/re-entry, and hook release. Weapon firing is deliberately not wired to an unreviewed projectile path.

## Native weapon readiness audit (read-only, not enabled)

The Hovership uses its own class15A5 projectile, not the generic turret0EA7 projectile. The current converted engine already has15A5 model offset4F4650, alongside0EA7 and107E. Native registry810A6E48..58 binds15A5 to8131D94D. Resident runtime class-map/bound-class/model pointers and ship muzzle joints still must be checked before enabling fire.

The complete retained fire controller812DE81E reads pad+A0 mask28, enforces pvar37E cooldown and pvar3D4 magazine, generates its aim marker, calls812DDCA4(ship,target,-1), decrements cooldown, and regenerates the original magazine up to8. The projectile constructor8131D2C4 allocates15A5/80-byte pvar. ABI: r0 ship, r1 muzzle point, r2 target vector, r3 target ID, stack0 flags; s0 yaw,s1 pitch,s2 inherited ship speed,s3 damage. In MP812DE71E supplies damage10. MP constructor branch8131D49E skips campaign class1E6F proxy logic and returns the projectile. Native updater8131D94C retains motion and a collision query carrying the original damage record; its MP branch8131E1B8..208 skips the SP proxy path. This supports a future native firing path, but does not prove runtime damage against an opponent.

**Confirmed missing explosion/splash gate:** detonation8131D0C0 builds the effect sphere and invokes811B1A46 at8131D118. The stripped MP wrapper returns-1, causing8131D122 to skip the entire original81190606 call atD19C. That function includes native radius damage via8108B404 at8119079C, as well as explosion particles. Thus enabling fire alone cannot be represented as restored splash damage or original explosion animation. A future repair should be confined to a validated owned-ship detonation, using the original single-view visibility primitive and exact native effect/damage arguments. A blanket global visibility change or MP-mode spoof is unjustified.

No synthetic injury or opponent-damage test was performed. Actual AI/second-player attacks and real projectile impacts remain required evidence. Incoming vehicle damage controller812E1F1E mixes original hit handling with campaign camera/respawn paths and must not be enabled wholesale. Its damage/HP/death sequence still requires a bounded original-MP port.

## Integration review and approach fixture

The parent integrated the service at the end of the game update after the native Hero frame, with release before unloading and selector exclusion. Manual held gun update must be suppressed while mounted: `update_arena_native_gun_visual` invokes the actual handheld weapon callback, so merely suppressing the diagnostic button poll is insufficient. Hide the held gun/wrench during mount and let the ordinary update restore them after dismount. The raw Triangle teleporter path must likewise reject mounted vehicles. Hero-layer inspection is read-only unless its explicit diagnostic mute is enabled.

Optional emulator fixture command `vehicle 0/1` queues the existing native relocation2 units south and1 unit above the exact authored ships43/44. It does not board, change vehicle pose/state, inject input, grant ammo, or change health. Strict canonical-plus-fixture syntax validation and PowerShell parser validation passed. A remaining runtime dependency is settling: native MP leaves auxiliary2 and skips812E0398; if the authored hover height prevents a3-unit admission, use the original passive settling under a separate synchronous validated-ship scope rather than expanding the interaction radius.

## First runtime and user-requested firing/color behavior

On frozen1AB5E37E, approachfixture59vehicle0 settled toground; Triangle289 entered native49/animation13, logged boarding. LeftY0/1200ms input290 moved the vehicle, but camera ended below the world with ship not visible. Triangle291 was refused by dismount preflight. Snapshot60 retained49, health10, HeroXYZ44484F25,43C5302E,43AC8089. Full log vehicle-first-runtime.log. Pause/Quit inputs292..295 returned CreateGame successfully. Boarding is proven; usable flight/camera/dismount is not.

User explicitly reminded that vehicles shoot and may change color when boarded. Both are required followups: exact firing projectile/effect/damage closure and original boarding/team-color behavior must be traced and runtime-tested. Do not call vehicles complete after camera/movement only; don't assume recolor rules without original evidence.


## First runtime1AB5: unresolved camera and exit

Boarding entered native Hero31/animation13 and real flight moved the ship,
but the view moved below the world and dismount preflight rejected. This is
not a successful vehicle restoration. Native world coordinates remained near
the ship, so camera output must be distinguished from actual ship position.
Added bounded read-only observations at board, ticks1/30/120, and up to8 exit
failures: exact camera record/state/type/flags/first-free record, relocation
callback, ship/Hero/view/attachment-anchor XYZ and ship scale/render fields.
No camera check was relaxed without evidence.

PS3 MP Hovership callbacks registered at311A0: initializer29F68,
localdrive2C158, remote/interpolateddrive2C408, driverfire2D71C, visual2E290,
passengercamera2EC30, final2F688. The2EC30 camera explicitly obtains manager
+2DC passenger, so its orbit controls are not a valid driver-camera substitute.
Original generic driver37FE2C does set camera stance1D; simply suppressing
that stance would diverge from the source. Generic37FE44..FC also copies ship
XYZ/Euler/basis into MP owner and calls365188 to publish contact histories.
The campaign attachment812DE9DC copies joint8 HeroXYZ, shipEuler, velocity,
and a camera anchor fixedD0=shipXYZ+(0,0,.5). Exact MP/Vita camera producer
still needs identifying. Native81B53D10 is a scene visibility selection used
by810E04BC, not established as a camera ownership control.

## Exact camera29 repair and native dismount selection (runtime pending)

FFDB diagnostic proves current camera is819D65B0/type29/flags20 after boarding, sharing ordinary state819DE900; first free type0 is819D6710. The old exit guard incorrectly demanded the current mounted record already be ordinary. Native relocation81130D8E invokes810D9112, which clears the current camera activation and selects the first free type0 itself. Exit now validates exactly this owned29 record/spec vehicle and expected free6710, restores only the installed stance1D to its saved value before relocation exports the Hero view, and lets native camera selection run. It never writes a camera pointer.

The actual29 registry8108FC44..78 binds init810CBA73/update810CC9DF; the earlier CCAC8 rail-camera investigation is not this mode. Update810CC03C zeros its offset then810CC10C skips the107E offset load in MP. PS3 original110F10 instead obtains vehicle manager37E6DC, reads its2FC type and tableC09B70.107E initializer3115C sets r25=1;311C4/311E0 passes1 to37D2AC, and37D314 stores type2FC. Therefore exactMP Hovership offset is tableentry1=(9.5,0,4.5,1), identical to Vita retained SP entry81800F10. The second omission810CC9BA bypasses final Hero collision98 restoration after the unconditional clear atCC086.

Generated private Thumb clone rc3_arena_vehicle_camera_clone.inc retains673 instructions/2466 bytes and all internal branch offsets, substitutes same-width NOPs only at these two omitted-path branches, and relocates7 native BL sites through4 register-preserving aligned PC veneers. Independent compat audit compared object bytes/instructions and found no PC-relative data hazards. Generator tools/generate_vehicle_camera_clone.py rejects unknown widths, external non-call branches and PC operands. Hook dispatch requires base81000000, exact live scene/owner/ship/pvar, currentrecord65B0/type29/flags20/stateE900/view0, configuration spec+20==ownedship, BF8==Hero and valid Hero class. All other calls retain native routine. Hook is released with arena lifecycle. Full canonical object compilation passed. Actual camera position/dismount still await next candidate runtime.

C64E runtime376 dismount PASS: native49->0 restart2,category0,camera819D6710; subsequent fall6 landed0. Thus native firstfree-camera relocation correction works. Camera repair remains unproven: hookready logs exist but no repair-active log; camera remained static/belowship. Exactowned predicate passed at exit, so next bounded hook diagnostics distinguish callback not invoked from ownership differing during native camera update. No claim of corrected flight camera yet.

Camera guard audit found native810D8DAA hides mountedvehicle collision98 at810D8E30..3E before camera callbacks and restores it afterward. Strict ordinary vehicle validation rejected this transient zero duringcamera but passed laterexit. Added camera-only validation mode acceptingzero collision solely within exactowned29 predicate; ordinarydrive/exit still require model collision equality. Next runtime must verify repair-active log/actualcamera.

## Camera runtime success and reviewed native weapons candidate

86D runtime (vehicle-camera-lifecycle-runtime.log) proves the guarded clone is active and restores the original above/behind view: camera845.528,394.597,348.997 against Hero836.107,394.550,344.497 at tick120. Input403 moved/steered toward the bridge;404 dismounted through native state0, fall6, then ground0. Camera/flight/dismount are now runtime-proven for that local authored ship.

The new rc3_arena_vehicle_weapons.inc calls the retained812DE81E controller only for the exact owned local Hovership and validated15A5 resource/callback8131D94D. It retains native aiming marker23, alternating muzzle joints, original projectile constructor, cooldown, magazine8 and regeneration. PS32D5A8..C8's omitted one-round consumption is restored at admitted fire; UnlimitedAmmo remains locked OFF. The original network-manager occupant/+32E eligibility is not reconstructed; admission is narrowly local.

Owned constructor8131D2C4 and detonation8131D0C0 hooks track only synchronous ship-created15A5 instances. In-flight ownership survives dismount while exact scene/span/ship+pvar identities remain valid. The native MP visibility stub omits explosion and radius events; the owned repair uses original local-view81022DF8 and81190606 with exact impact vector, original projectile source, squared-distance particle budgets and original constants. Ordinary unrelated calls are forwarded. Release removes hooks and tracking before scene destruction. Independent review completed in projectile-damage-review.md with no concrete blocker; strict full translation-unit syntax passed. Include SHA256 F49C421C25A63938CCED9133E8EF15C95C0BAD70BA28BBAB4CCDCDF470B47534.

This candidate still requires live firing, native explosion and actual target injury verification. Retained radius-event generation does not establish multiplayer recipient/proxy routing or team attribution. No fabricated target damage is used. Vehicle incoming HP/death/respawn and original occupancy color remain separate pending work.

## Original occupancy color evidence (not yet implemented)

PS3 shared vehicle update381CD8 obtains driver manager2D8, else passenger2DC, and reads that owner's team263C. For Hovership type1: blue/team0 RGB(60,60,100) at381D2C..38; red/team1 RGB(120,15,0) at381D50..5C. It invokes EDF58 at381DD4. Exact retained Vita setter810B42F0 takes(moby,r,g,b), preserves the low32 bits atMoby38 and writes packed RGB into high32 at3C; no material pointer or guessed global tint is required.

Unoccupied manager branch381DE8 tests fixed-team flag400. Without it, Hovership receives RGB(128,128,128) at381FC8..FD8. Initializer311B0 passes08000000 to37D2AC, which stores flags2F8 at37D334, so the original authored initialization does not set fixed-team400. Future restored network/team manager mutations must be checked before broadening this rule beyond the two current local ships. Occupancy color is source-proven, but no runtime visual check or implementation is claimed here.

Occupancy color is now implemented in arena_vehicle_hull_color: only a successfully boarded validated local ship receives the original selected-team RGB. Normal exit and lifecycle release restore original neutral128 only if the same code/span/class/callback/pvar remain valid and current highword still equals this adapter's installed color. Ownership is discarded if the bound Moby/pvar changes; another writer's changed color is not overwritten. Teardown uses no camera/world solver and can validate cached object identity after a phase transition. Each actual board/exit/release write logs original/current packed color and RGB; there is no per-frame color write. Strict full-TU compile passed. Runtime visual/color-log acceptance is pending.

## 85FB firing runtime and corrected detonation source identity

Input448 heldCircle5 seconds: original sight/orange muzzle flash visible; first8 constructor logs show tracked15A5 damage10 with alternating muzzle834.484,394.182,344.178 /834.481,394.916,344.178. All observed births reused879A52C0. No detonation log was produced. This establishes original birth/controller, not explosion or injury.

The first reviewed draft had a concrete caller-identity error: at8131E2C6 the updater loads r0 from projectile pvar30 (SHIP OWNER), and r0 remains unchanged until8131E33A calls8131D0C0. Thus detonation firstargument and resulting81190606 event source are the ship, not the projectile. Lookup keyed by the incoming argument as projectile could never match and forwarded the stripped native branch. Prior prose calling the15A5 effect attacker the projectile is incorrect; the separate EA7 event does use its projectile source.

Corrected candidate brackets original15A5 update8131D94C with a tracked-shot scope, then accepts a blast only when that exact shot remains validated and incoming r0 equals its ship owner. Native effect receives the original ship unchanged. Unknown/unowned calls forward normally. This adds a third signature-checked hook with partial-install rollback and lifecycle removal. Bounded visibility-rejection/effect logs distinguish native impact from repair refusal. Ammo diagnostic budgets reserve12 admitted-shot records and4 button-release records separately, including before/after magazine, cooldown, regeneration timer and age.

Native collision query8131E1D2 already passes ship owner as ignoredMoby r3;8131E21C also excludes owner hits unless worldsurface counter qualifies. Pointer reuse alone therefore does not establish a self-collision bug. A real impact/effect log and target acceptance remain required after this correction.

Corrected normal-impact implementation independently reviewed PASS. Direct native8131D0C0 callers are updater8131E33A (ship source) and constructor8131D63C (zero-radius/zero-damage failure effect using new projectile r6, followed by destruction). The constructor failure call is outside the owned update scope and remains native/unmodified. Full canonical object compile with -O2 -Wall -Wextra -Werror passed. Corrected vehicle-weapons include SHA256 DA5708F82F654FAA4433E8774E3BC55CB81372E1D880D1BF8371A56A162C16B5; hull-color vehicles include1C8B878B8096A2D08DCD8F89A4C3377F4287AF57E8561CB43F1815BE6E429B67. Both normal-impact behavior and hull color await runtime acceptance.

19B2 runtime (parent report, vehicle-impact-runtime.log pending save at analysis time):8 original effect calls radius1.5/damage10; magazine8->0, subsequent regeneration/fire1->0, release0. Blue hullRGB60,60,100 visible. These prove native effect invocation, consumption/regeneration and occupied color, not recipient injury. Same-pointer reuse/short flight remains under observation. No firing behavior was changed in response.

Read-only target audit:812DE81E uses shipXYZ plus native viewforward819D4B80+380 multiplied250, passing the resulting worldpoint to812DDCA4. MP branch812DDF1A consumes that explicitpoint; no pvar3BC or3C0 reads appear in812DDCA4..812DE81E. Therefore those fields are not a proven near-impact cause. Added bounded diagnostics record target/yaw/pitch/inheritedspeed/nativeSpeedLimit8207B228 atbirth and age/nativeupdatecount/muzzle/impact/hitMoby/worldcounter atnative impact. Collision results are captured before visibility/effectcalls can reuse them. Original15A5 initializer8131E380 sets speedlimit90*dt; the diagnostic distinguishes a missing initializer from nearbygeometry without speculative writes. Strictcanonical compile passed. Diagnostic-only weaponsinclude hashCA7D526B326DADD50AA6409E23A3B6E9801A46954193F0C00B4F2F7099638F6F.

## Original capture, spawn placement, passive flight and destruction rules

Offline audit after user noticed buried/ungated ships. No emulator/UI input is used.

* Authoring:1981 pad79 pvar4 references ship43; pad80 references ship44. Node93 attaches79 and node92 attaches80; coordinator order makes these node3/ship0 and node2/ship1. Both ships have authored3D0=0, so PS331240..54 starts BC8. Shared manager3822A4..BC removes collision98 and sets flags34|41 while BC8. Current Vita omits that manager and the initial state write, incorrectly showing ships before capture.
* Capture:PS3686858 consumes padC request4, selects pvar4 when Hovership rule249 is enabled, then clearsC. E stores captureteam. It selects the exact ship manager, sets team flags100/200; sets fixed-team400 if distance-to-home squared<0.2 or BC7/8/A. BC8 becomesBC7 with timer1 at686A94..AC. Native retained capture callback8146CBBC already writesC4/Eteam; the consuming update is stripped.
* Spawn clearance:BC7 counts down, then382124..164 queries home position with radius2.5*1.75=4.375, mask1 and no ignored Moby. Spawn waits unless count0 or count1 whose only object class is1981. It restores home XYZ/Euler, invokes the registered initializer (29F68 ->296C0; retained812DF06C), clears hitA8, restores modelcollision and flags&~41, BC0. No proximity-based invented unlock is appropriate.
* Initial home ground:PS331128 calls37F3D8 which raycasts authoredXY/Z+10 toZ-10 with flags4, ignoring that ship. It uses the hit point, or lower endpoint if no hit. Then3117C adds exactly1.0 toZ before native296C0 initialization and manager home recording. The Vita initial branch812E2204..2360 lacks this MP portion. The correct repair is the source ray and offset, not an arbitrary visual lift.
* Empty vehicle flight:original2C158 selects driver2B580 only for a real locally controlled driver, otherwise passive2B350. With no occupants,2B350 applies XY damping and twice gravity, then native collision2A048. Retained812E0398 has the exact empty-local counterpart and invokes812DF684, but the current adapter only services an occupied ship. A separately validated synchronous unoccupied solver scope is required; do not relax occupied Hero31 guards globally. Thus an empty ship should descend/settle, not freeze in midair.
* Color:captured at home is team-tinted through fixed-team400. Driver boarding37DBC4..E4 clears~42E, including400; occupied color follows driverteam. Afterdismount it is neutral. Current neutral-on-exit remains correct; newlycaptured parked tint must be added.
* Original Hovership MP health is60, stored manager30C/310 by29F90/94. Campaign pvar30/34 currently150 is not the authoritative MP budget. Damage manager37F4E0 obtains the real hit, applies receiver damage209438 and allegiance362890, scales some non15A5 heavy impacts2.2, and requests network health/death events. It clears A8 after consumption. Native campaign812E1F1E cannot replace this wholesale.
* Death/respawn:managerBC9/B damage sequence hides collision/render and runs original destruction; BC10 waits180.5 scaledframes, thenBC7 with configured timer2F4. Hovership initialization passes3600.5 scaledframes for that timer. BC7 uses the same home occupancy check before reset/spawn. Abandoned empty vehicles farther than squared10 from home count7200.5 scaledframes before requesting death/return. Exact death event callback/state timing, remaining effects ABI, attacker resolution and local driver death handling must be completed before damage/destruction can be represented as restored.

Implementable first correction: private pad/node availability, source ground-sampled home, exact capture event consumption/spawn clearance and retained native passive flight. Remaining combat blockers are exact event acceptance/allegiance and death/effect event dispatch, not missing mesh assets. No fabricated PS3 manager pointer or guessed countdown is justified.

## Capture/ground/passive implementation checkpoint

The local authored lifecycle correction is implemented in rc3_arena_vehicles.inc. It validates node class1A47 (node3/Moby93 -> pad79 -> ship43, node2/Moby92 -> pad80 -> ship44), initializes private ground-sampled home, hides initial BC8 ships, and consumes only native padC4/Eteam events corroborated by the node owner. Original BC7 clearance and native reset order are retained. Boarding requires lifecycle_ready; hidden BC7/8 objects remain ineligible. The fixture must reject MobyBC>=7 while preserving existing slot0->43/slot1->44 mapping.

Independent review confirmed ground ray ABI, lower-endpoint miss fallback (PS337F450 branches to37F47C..498), home-before-reset ordering and exact clearance predicate. The separately scoped passive native collision call substitutes zero only for the exact validated unoccupied ship; it does not relax the existing mounted guard. Camera clone and firing implementation are unchanged.

Player death/loss of a mounted attachment now clears only the owned attachment/render/stance/tint and selection. It preserves private home, consumed capture state, spawn state and hooks for that same arena. Full scene-generation release still clears all state and hooks. This avoids requiring another capture event after an already consumed unlock.

Static review and strict full-TU object compilation pass. Runtime acceptance is still required for hidden initial state, node3->ship0 and node2->ship1 capture activation, unobstructed and blocked spawn clearance, original ground placement, empty settling after dismount, and player death without loss of unlock. The native campaign HP field remains150; authoritative MP health60, destruction and timed respawn are NOT restored by this change. Do not interpret source-reviewed activation/passive movement as complete vehicle combat lifecycle.

## Original MP boarding correction after0EFA

Runtime0EFA proved node3 capture, native pad request consumption, spawn and unoccupied settling without fault; the ship rests above the platform. Boarding then failed because the earlier adapter used the campaign three-dimensional radius3 default. Original MP driver admission37FC48 at3800DC..124 instead requires HeroZ in the inclusive interval shipZ-2.5 through shipZ+3.0 and horizontal XY distance squared strictly below20.0 for Hovership initial managerflags08000000. Specialflag01000000 uses squared8.0 at380090..D4, which is not set here. Constants37FC34/38/3C/40 are2.5,3.0,8.0,20.0. The source-proven MP predicate now replaces the campaign sphere. Original fixed-team400 checks380028..64 also prevent the opposing team from boarding a newly captured parked ship; driver entry clears this flag as already implemented.

Bounded Triangle diagnostics report actual Hero/shipXYZ, XY squared distance, signedZ difference, aux/BC/team, playerstate and UI gate. Passive solver reports only its first,30th and120th completed updates. Parent measured shipZ344.4996/HeroZ342.497, so the original vertical interval admits this actual placement. Runtime boarding after this correction remains pending. Capture RGB logs prove native color writes only; visible hull recoloring remains under independent material/render review.
