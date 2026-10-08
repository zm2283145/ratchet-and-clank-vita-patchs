# Native respawn and teleport correction, 2026-10-07

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

## Proven cause

The previous relocation helper copied one target vector into fixed Hero state+60/+70/+80/+90/+B0 and unrelated view state+60/+70/+80/+90/+B0, slot+0, slot+190, record+30 and record+64, both before and after the camera update. Those fields do not share semantics. Native8110591C consumes fixed+40..70 as a matrix. Fixed+80 is world position; fixed+90 is orientation (81107F1E /81107F72). 81104E60 maps fixed+80 to view slot+190 and fixed+90 to slot+1A0. Camera update810BA9AE derives its offset/history vectors from slot+190. Forcing every vector to Hero feet both corrupts orientation and bypasses the native camera offset computation.

## Original PS3 camera relocation

PS3 local relocation358DE8 writes owner+A0 and Hero+10 position, owner+B0 orientation, rebuilds matrices, and ends with camera reset122340(view index,1) at3594DC. Vita810D9112 is the exact retained counterpart: same460 view slots, old record cleanup, first record with signed+86==0 among48 records strideB0, fixed state binding, type initializer, view/history snapshots, reset454 and native placement.

Candidate writes only XYZ to fixed81A0CF30 and the current Hero+10, preserving W/orientation/matrices. After existing respawn state recovery it calls810D9112(0,1), then lets the original controller update run. No post-update recommit remains. It does not reconstruct Hero/camera allocation via81108644.

Preflight requires RUNNING, no transition, verified MP owner chain, record819D6710, state819DE900, slot50 identity, first free native selection exactly that record, type0 and exact ordinary type initializer810BD399 in table819A8BD4. Destination must contain finite bounded XYZ. Failure consumes the queued relocation without world writes, logs it, and leaves respawn waiting for another Cross. Source initializers8108F824 and810BD398 independently prove that callback binds state140 to the live slot240 Hero and rebuilds the camera parameters. Runtime existing logs show record819D6710/state819DE900/type00010000, matching the preflight.

## Original death countdown and UI

PS3 death348648 calls40EAF8 at3487C0 and stores its result in owner halfword32A. Constants40EAE8/EC/F0 are60.0,1.5,2.0; C1DE68 starts1.0. Base wait is90 native-scaled frames. Siege conditionally adds2-second penalties from the player's own config-linked base light stateB8 and flag40. This candidate uses the proven base1.5-second delay only: live ownership and semantic publication of those penalty fields is not yet integrated.

State93 at373C40 decrements32A, then373C5C checks controller+A4 bit40 (Cross) before368024 cleanup and359944 respawn. Automatic respawn was therefore incorrect. Candidate waits for a fresh Cross edge after the delay; holding Cross during countdown does not trigger an accidental respawn.

Original tactical-map producer2D7994 displays widget50023. Positive timer renders `%.1f %s` (AF6104) with locale12BD, `SECONDS TO RESPAWN`; zero renders locale12A5, `PRESS [glyph10] TO RESPAWN`. Single-view scale is1.0 from2D7710. Retained Vita constructor8161502C already creates exactly50023 at(.5,.9), color8066CCFF, flag40. Candidate feeds that existing widget and presents the original tactical map while dead; no substitute panel or new font/art. Map/modal input ownership blocks game input, plugin raw Cross remains available, and release quarantine prevents the respawn press becoming a jump. Map cleanup clears the death-visible state and persistent text buffer.

The inherited campaign Hero state121 calls checkpoint8111252C after native-scaled120 frames at8114CE3E. While, and only while, the valid local MP owner is in121, the candidate caps fixed state+1B8 at threshold-2 before the manually owned native Hero frame. Animation/physics continue; no campaign code or callback is patched. Outside RUNNING/MP/same live owner the coordinator performs no writes.

Respawn target is the actual captured grounded start point, removing the previous artificial+2Z drop. Existing destination-pad+1.5Z convention is unchanged. Respawn restores live max health into current (same source as native8106081C), then existing completed-respawn N60 refill runs once. Ordinary teleport preserves health and loadout. The source retains the older hardcoded team-cuboid fallback if no grounded start was captured; that fallback is not a complete native spawn resolver.

## Scope and validation

Edited only respawn globals/reset, respawn/relocation functions and their existing controller call, plus coordinated death feed in rc3_arena_minimap.inc. No new hook, thread, UI constructor, camera allocation, physical-console write or emulator input. Quit/re-entry logic is unchanged. Static rewrite checks confirm blanket transform writes and post-update recommit are removed, and source region diff is recorded in respawn-main.patch. Parent owns both builds and runtime validation.

Runtime pending: repeated base teleport preserves sensible camera height; fall produces1.5s original countdown and Cross prompt; waiting beyond12 seconds does not enter campaign checkpoint; Cross restores grounded Hero/health and native camera; repeated death and early Quit return cleanly; second match remains operational. This candidate currently coordinates retained fall/death state121 only; other damage-death states and exact Siege penalty publication need separate proof before claiming complete MP respawn parity. Original authored spawn scoring/ground collision and destination orientation are not fully restored.


## Superseding runtime correction: full native relocation

The camera-only fix was insufficient. D329 runtime captured the transient initial state0 position (Z43A7A5B4) before true ground settlement (Z43A7AE00); reinsertion could place the Hero below its collider. Runtime also exposed Cross leaking into native jump state8. Do not treat the earlier stable-ground/quarantine claims above as verified; the following source supersedes them.

Exact retained Vita relocation81130D8E(position,orientation,state,cameraReset) matches PS3358DE8: sets position/orientation, rebuilds fixed and Moby matrices, clears velocity accumulators and contact histories, clears native input history via811BA9E2(0), resets contact structures81196876, transitions state if requested, synchronizes animation through81105876, runs ground solver81107022 at81131052, adopts solved contact position fixed+2F0 when within1unit, and resets camera810D9112 if requested. It finally refreshes native aim context and Moby sector8117EA1E. Existing narrow preflight is retained; current/idle animation frame buffers must additionally be valid before invocation. No raw Hero position writes or separate camera reset remain in the coordinator. Respawn calls state0/reset1, normal teleport calls state-1/reset1 and preserves current orientation.

Ground capture now requires8 consecutive unchanged-position samples (within.002 units), live idle state, and native supported-contact counter fixed+36E==0. Solver81107022 increments36E initially;811076E4 clears it only on qualifying ground contact. The previous state0-only test is no longer called grounded. Capture uses fixed+80 after the previous native solve, without adding height.

A dedicated respawn input quarantine is armed immediately when raw Cross queues relocation and is part of the existing shared game-pad gate. It persists through RECOVERING/ALIVE until raw Cross releases, independent of tactical map creation or visibility. Level lifecycle clears quarantine and the capture sample count.

Source changes are not runtime verified yet. Parent owns builds/tests. Desired evidence: stable8 capture, full native relocation log targetZ/solvedZ/contact/state, no same-press state8, standing position maintained, repeat teleports and two deaths, then Quit/re-entry. Base/captured-node selection is separate work; node agent is tracing original spawn producer. No guessed node coordinates were added.

Static validation after correction: strict native syntax check (`-DRC3_LOBBY_TEST -O2 -Wall -Wextra -Werror -fsyntax-only`) passed. No emulator or physical deployment by this agent.


## Original spawn-choice controls (read-only follow-up)

Node agent proved PS3335EC8/3366D0 resolves local session selectedbase88C or selectednode890, validates config88/base ownership or configA8/node ownership, and takes spawn cuboid fromconfig00/base orconfig20/node. Metropolis basecuboids[1,0], nodecuboids[3,51,53,55,9,57]. Live Vita cuboid pointer819D49A8,stride80, position+30/orientation+70. No selection code added yet.

PS3 tactical-map controller2D6C78 reads controller+C4 directional repeat mask. Bit4000 gives mapY+1,1000 gives mapY-1; bit8000 gives mapX-1,2000 gives mapX+1. It validates current selectednode ownership at2D6E1C; invalid/missing node clears890=-1 and selects own base at2D6EB8. It projects that current marker with2D5A08, normalizes requested direction, then enumerates up to8 nodes and2 bases. Nodes requireconfig60 authored marker>=0, configA8 team match and33DDD8 eligibility. The next candidate must lie in requested direction. Score is squared projected distance*100*(1+100*abs(angle)), using the game's approximate acos; smallest wins. Writes node890/base88C exclusively at2D7630..7658. This is spatial directional selection, not a cyclic menu.

2D7748 initializes missing selection to ownedbase at2D792C. While tactical map selection is active, native repeat countdown is decremented and2D6C78 called when it expires(2D7954..796C). Successful directional selection arms native-scaled12.5frame repeat interval(2D6F38..68). Node capture publication is now available viaarena_node_team(slot), but exact spawn-choice widgets and selectedmarker presentation still need mapping before implementation.

## Superseding runtime correction: death category blocks full relocation

Parent runtime548 showed full relocation requested state0/restart2 but retained state121, solvedZ unchanged/contact2. This is a native permission rejection, not the plugin held-L/throw policies. State121 constructor81143FC8 writes category2, then its121 branch81143FFE..81144008 writes category20 at81A0F47C. Permission811324A2 permits restart3 immediately; otherwise category20 rejects every transition except state101/restart2. Full relocation81130FDA unconditionally requests its supplied state with restart2.

The offline coordinator now arms a synchronous one-shot flag only around its already owner/animation-validated respawn relocation. The existing transition hook consumes it exclusively for state0/restart2 while currentstate121/category20, live restored health, RUNNING MP and valid native owner; it passes restart3 to the original routine. State0 constructor811420C6 owns resetting the category. No direct state/category writes, new hooks, or ordinary teleport policy changes. The scope is cleared after the helper returns and on arena release. A postcondition keeps DEATH_WAIT instead of falsely claiming RECOVERING if state121 persists. Cross quarantine remains.

This is an explicit adaptation of the retained campaign Hero to the missing MP respawn coordinator, using the native forced-transition API; it is not claimed as an identical PS3 MP owner implementation. Strict -Wall -Wextra -Werror native syntax check passes. Runtime verification belongs to parent; no deployment performed. Spawn selection implementation remains pending this blocking correction.

## Authored Siege spawn selection candidate (not runtime verified)

Main arena_respawn_points/choice/select/prepare now owns the missing local choice; minimap feeds the original retained widget graph. No node ownership or MP session object is fabricated. Current scope is level44, one offline local owner, authored fixed blue/red bases and the six live node endpoints reported by arena_node_team(). Config88/8C ownership is stripped/uninitialized, so reciprocal authored base/light slots40/44 supply the already-established blue/red roles. Losing selected-node ownership falls back to the own base before Cross; it is checked again at the controller boundary. Selection/delay/orientation state clears on release/reentry.

- Config22/class106A must match authored node references[89,91,92,93,90,94], base cuboids[1,0], node cuboids[3,51,53,55,9,57], and reciprocal base/light graph. Native cuboid table819D49A8/count819D49AC comes from loader8116BB50..6E; indices and live spans are bounded.
- D-pad directions implement original2D6C78 controller+C4 mapping. Eligible candidates are own base and owned node endpoints. Forward dot must be positive; minimum score is projected distance-squared*100*(1+100*angle). Angle uses original C44340 coefficients with sqrt(1-dot); repeat uses trunc(12.5*native818155B4scale). There is no arbitrary circular ordering. Helper33DDD8 is literally return0, so no additional unavailable-node rule is omitted.
- Cross after the existing1.5s countdown reads selected cuboid position+30 and orientation+70. Exact PS3336E54..337024 final ray uses authored upaxis+20: fromposition+axis*2 toposition-axis*30, mask32, ignoringHero. On valid hit it places at hit+normalizednormal*.075, then calls the existing full native relocation. No ray hit/invalid mapping means no relocation. This intentionally fails closed instead of returning to the old hardcoded/cached target. Original preceding sphere-displacement stage with unknown owner radius is not recreated; native full relocation retains its own contact rebuild.
- Original selection ring50007 gets projected marker+(.002,.001), extent(.075,.093), white alpha±7. Node widgets5000B..50012 use original (.05,.062) extents; proven RGB team0=10,10,80; team1=66,00,00; neutral=DE,99,22, alpha60. Only six authored slots show. No new widget or placeholder art. Controls currently map the proven D-pad directions, not an unproven analog-stick synthesis.

Strict native -Wall -Wextra -Werror syntax passes. Numerical authored-position checks: no owned nodes leaves blue base selected; ownednode0 is selected by Left from blue base; Right returns to base; wrong-hemisphere choice is rejected. These are algorithm sanity checks, not runtime gameplay validation. Parent owns emulator build/deployment and will test captured-node selection, chosen spawn, repeated deaths, and cleanup.

## Runtime evidence and repeated-grounding caveat

Parent candidate660A8E1B cycle1 proves the scoped forced transition works: state121→countdown→heldCross1200ms→native0/restart3→fullrelocation contact0/state0→recovered, standing aboveground with sensible camera and no leakedjump8. Cycles2/3 on that older cached-target candidate transitioned to0 but reported contact2 and fell back into121; therefore respawn reliability was not established by cycle1.

Native solver81107022 already resets hitfields/increments counters; full relocation sets36E=1 before its call. The solver's own ray81107138 uses mask2 and Hero-up basis via81106DBC (+2.2scaled to−.09375), then accepted support811076E4 clears36E. No missing broad contact reset was proven. The new candidate uses authored orientation plus original MP floor query/normal clearance; whether this resolves repeated placement remains a runtime question. Recovery now requires real nativecontact0 before announcing/refilling; returning to121 before support rearms the death countdown rather than leaving RECOVERING stuck. Never writes a fake grounded flag.


## Runtime followup: rejected authored floor and real-death health

Parent candidate36E7: original map and real node0 capture passed; selectednode0/cuboid3 and ownbase/cuboid1 both failed prepare validation before relocation. Added one bounded report per refused Cross (maximum16 over plugin lifetime): reason1graph,2position/orientation,3axis,4raymiss,5hitcomponent,6normal-length; raw from/to, selectedcuboid, successful hitXYZ/normal and norm-squared. Ray vectors now explicitly16-byte aligned. No fallback or contact write. Both authored cuboids have unit+Z axis, posW=.01 and orientationW=0, so offline data satisfies the guards. Native ground solver81107422/4E0 confirms normal at hitglobal81B53E80+40/+44; PS3 finalizer336F84 normalizes any nonzero vector, whereas current conservative guard requires unit-like norm. Runtime reason will determine whether that guard is rejecting a legitimate scaled normal or the ray misses.

User requested health0 when genuinely falling through the death barrier. The accepted local ALIVE-to-DEATH_WAIT transition now publishes signed native81A0F700=0 once, after existing current-owner/phase/transition guards and native state121. It does not invoke a damage fixture, touch living actors by proximity, or fabricate attribution. Existing successful respawn restores native max. PS3 proof must be stated precisely: damage348828 subtracts/clamps owner2568 and mirrors sessionpacket44; timed drowning37603C explicitly subtracts15 before state79/death, and HUD2D4750 reads health/max directly. Death348648 and state79 constructor36F7FC themselves do not universally zero health. This requested local death semantic correction is not claimed as proof that all PS3 barrier paths wrotezero. Runtime verification pending; strict compilation passed after diagnostics, to be repeated after health change.

The two established failure branches (native relocation still121; recovering returns121 before contact) also restore HP0, because pre-relocation maxHP must remain available to the narrowly scoped native force-transition guard. Thus failed retries do not leave a dead Hero displaying full health. Strict native syntax check passed.


## Confirmed floor rejection cause and normalization correction

Parent5145114D realfall health0 passed. Basecuboid1 ray returned1 and correct floorZ43A7AE00, but normal=(00000000,80000000,4CB06000); previous unit-normal guard rejected reason5. PS3 finalizer336F84..337024 explicitly normalizes the returned normal, including an exact zero-vector branch that applies zero clearance. Changed prepare to reject NaN/Infinity by exponent bits, accept any finite normal, divide all components by maxabs first, normalize that scaled vector and multiply by.075. This prevents overflow from squaring finite huge vectors and preserves direction and original clearance. Zero normal addszero, never guessed+Z. Hitposition/cuboid/ownership/ray guards unchanged. Success log includes scale and actual clearance. No contact flags or fallback coordinates added. Parent owns runtime confirmation.

## Captured node and repeat respawn PASS on emulator1AB5E37E

Focused candidate spawn-normal-build1AB5E37E282CD7B3191CE7BF7A7C8573193CD8CE5B3FDFAD62A032F2CB1353C7 installed emulator only. Real node0 capture via fixture53 position-only then inputs281 facing,282Square,283LeftY0: native55, MP animations51/47/49, team0 capture, detached to0; ownership was never forced. User confirmed movement correct but wrench-to-bolt attachment remains visibly wrong and is a separate open issue.

Actualfallfixture54 entered native121, HP0 visible on original map; Left284 selected capturednode0/cuboid3. Cross285 resolved hitnormal4C5AD800 to+.075, target44254FB6,43E6F1C0,43A9719A; fullnative relocation grounded to43A96800 and recoverycompleted in0. Screenshot confirmed Ratchet standing aboveground at authored node spawn with100health. Snapshot55 recorded stable state before repeat.

Second actualfall56 retained node selection. HeldCross286/1200ms repeated same selectednode spawn, cycle2 recovered0 without leakedjump8 or refall; later screenshot/snapshot57 confirmed stability. Third actualfall58,Right287selected ownbase0/cuboid1; Cross288 resolved rawnormal4CB06000, target43A7B79A, solved43A7AE00, cycle3 recovered0. No HP fixture or fakeground flag used. Full runtime saved spawn-normal-runtime.log.

These tests close the previous blocked authored-floor validation and establish two consecutive node respawns plus base respawn in one match. Other five node destinations, combat deaths, enemy recapture selection invalidation and later weapon/turret candidate remain unverified. Ordinary base teleport smoothing is still separate.
