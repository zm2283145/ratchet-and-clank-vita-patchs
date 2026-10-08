# Flux switch and original scope evidence

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

## Current runtime blocker

A0E3, input584, logs a successful stream commit for gadget111/class0C04/slot27/ammo8, but no subsequent `Arena gun visual` line. Inputs586/587 reach native Hero state1/F4951 while the visible view remains bare first person. Therefore scope admission alone is not the first missing link: a live validated Flux callback must run first. The log does not yet establish why the held constructor failed; do not clear flags speculatively.

`rc3_arena_weapons.inc` now records a read-only constructor snapshot at stream commit and the first serviced frames at/after +1,+30,+120. It includes held pointer/class/callback/state (only dereferenced within the current Moby span), built gadget, slot mode, constructor deadline, forced gadget, pending gadget, selected gadget, resident predicate, Hero state/F495, ready counter and fire mask. Four samples per committed switch; reset on release. Strict full-TU object compile passed. Include SHA256: 6E0A585DE972A252937CD310C9970802BB684D701A69772C69B4C29D94F0B5C5.

Native constructor8111FE72 has these exact slot0 admission conditions:

- E0B0 must be null (8111FE84..90).
- Native frame819644C0 must exceed E0C4 (8111FE94..AA).
- F4A8 must be zero or equal pendingF4C4 (8111FEAE..CC).
- It selects pendingF4C4 first; otherwise selectedCE88 unless the native override requests wrench (8111FED0..FEFA).
- It loads the gadget definition class through8116E48C, writes builtE0D8, then spawns through811789C4. On successful spawn it installs E0B0 and modeE0D4=2 (8111FF4A..FFAC).
- Slot0 firearm mask is20, wrench mask80 (8111FFDC..8120001A).

Existing stream replacement invokes native teardown81113E8C(0,frame+2), which calls old held callback under mode3, destroys owned slot0 children, and clears built/mode/pointer. The same routine's second argument really is the constructor deadline E0C4. No evidence currently supports changing that ABI.

## Original multiplayer scope

PS3 registry class1096 uses descriptorBE31B0 -> update4657F0. Its local-owner branch4659A0..9E4 checks owner+19E4==1D, weapon state>0 and owner+1A77 local; it hides the held Moby and queues descriptorBE31C8 ->467B10. Renderer467B10 validates class1096, live state/pvar and current owner view, obtains bone0, then calls467300. This is a dedicated sniper scope, not merely the ordinary first-person camera.

Original scope drawing uses logical raw-HUD texture46 in four mirrored screen quadrants and16 for side masking (467450..676F8). The MP renderer also has additional native render/postprocess stages after467700; full equivalence of those stages to Vita is not established here. The retained Vita scope8129F2EA implements the matching46 quadrants/16 masks using native resolver810E4BB4 and draw810E4E10. Do not substitute a generic crosshair or an unrelated widget atlas image.

PS3 update465EF0..F38 changes owner state1 to1D using the owner's native state interface. Its zoom-active path accepts states1/1D or native owner flags25F2/25F4. Zoom input comes from owner pad2628: alternate control uses negative float+C; normal controls select the larger absolute value of float+34 and negative float+3C (465FD0..46603C). These are native mapped input axes; physical-button naming needs the pad mapping, not inference from offsets. MP scales magnitudes>=1 by2, changes zoom by input*0.02, and clamps between minimum0.17453292 radians (10 degrees) and the initial pvar+8 limit. Positive input zooms inward. Native sounds2/3 accompany the two directions, with explicit stop on no input. See466040..264. Camera update11D130 receives current zoom and0.02/0.2 parameters at466264..290. Scope exit restores saved camera values and HUD state; mode3 destruction has its own equivalent restoration at4658B0..99C.

## Retained Vita scope lifecycle

Live native Flux0C04 callback8129E132 owns all of the following:

- Hero state1/1D plus F495 and live weapon state queues renderer8129F4C8 through810E7000, hiding the held gun (8129E4B0..4F0). Renderer gets native held bone1, then calls8129F2EA. MP and campaign held assets have different bone numbering; this retained model path is internally consistent.
- State1 changes to1D inside the callback at8129EAE6..EE.
- It reads equivalent mapped zoom axes at8129EB58..BAA, updates zoom82057DCC by0.01 in the selected direction, clamps between initial pvar8 and native82057DC4, and calls810D554A (8129ED10..7A). This differs from original MP analog-sensitive0.02 behavior; do not describe it as exact MP zoom cadence.
- It applies zoom-sensitive camera globals81801240/50/30 and restores saved values on mode3 cleanup at8129E288..35A; live unscoping has a separate native path at8129EDC6..EE36.
- Fire requires fresh mapped input pad+A4 & E0C0, native ammo/permission checks and ready state. Native projectile emission is8129D770, reached after the short firing state at8129F0B2..BE.

The current manual gun service already invokes a validated0C04 callback after attachment. Consequently the next narrow step is to repair whichever constructor condition the bounded snapshots prove, then test retained scope drawing/zoom/unscoping and switching away while scoped. No independent forced-scope flag or synthetic reticle is justified before that upstream repair. Exact MP zoom cadence and the renderer's additional PS3 postprocess stage remain separate parity work.

## Subsequent27ECE3 runtime and input mapping

Immediate N60→Flux input596 succeeded: native held0C04/callback8129E133, built111/mode2, pending/selected111, ammo8. Input597 L displayed the dedicated scope/crosshair. Thus retained scope assets and callback are usable. Earlier failure occurred after interactions; root is reproducing that ordering. Node capture with Flux selected temporarily showed forced111, but subsequent N60 selection608 succeeded with forced0. A nonzero forced field alone is not proof of a stale latch; no reset was added.

Default Vita zoom-in is **R while holding L**. Native input810317CA loads table817FC814 (read through the ELF data segment, not flat code mapping). Entry13=9;81031820..44 fills pad+34 with pressure enum9. Producer810175AA..CC maps enum9 to raw Vita bit200/R. Zoom-out pad+3C is index15:8103184A..76 fills it from rear-touch lower-right quadrant computed8103134C..370. Alternate control option8181666C!=0 instead uses negative left-stickY/pad+C. The D-pad is not the default zoom input. Rear touch behavior still needs emulator control support and runtime verification.

Probe validity was corrected after the successful runtime showed held objects beyond the authored Moby span. Native allocator811789C4 scans [81B8F2A4,81B8F2A8) in100-byte steps; the probe now validates through pool-endA8. This is a diagnostic-only correction, with no changes to actual weapon admission or held lifecycle.

Corrected probe include SHA2565D291A6A7E834F97811C6AC17DC826D0113BDBB8D0023956696F89B6686E4C8B passed strict full-TU object compilation. Root's additional27ECE3 acceptance: scopedshot600 consumed8→7, release601 restored normal camera; vehicleexit612 followed by Flux613 succeeded with forced0/built111; L615 displayed scope, continuousL+R616 visibly magnified strongly. A0E3's original failure is not reproduced yet. The remaining comparison is a fresh match with no Flux selected before node capture and vehicle boarding/dismount. No lifecycle reset or flag workaround is justified by current evidence.

## Request cancellation diagnostic

FEC544 reproduced a broader post-respawn failure: Square641 tears down gun47 for wrench9, but no replacement/attack follows; wheel642/643 opens and closes without a firearm commit. Added bounded logs at selection and all service cancellation gates, with no gameplay fix. `select-rejected` bits1 unsupported,2 no reserved index,4 unavailable,8 Flux loadout absent; `queued` confirms assignment. `owner-cancel` bits1 vehicle,2 turret,4 HP<=0,8 owner chain invalid,10 wrong current camera,20 wrong fixed6710 state (hex). `scene-wait` logs once per request while preserving its original wait behavior. Resource, unexpected held class and unexpected stream class cancellations are separately named. Each snapshot includes current camera slot50/state, fixed6710 state, expectedE900, chain validity, Hero reciprocity/cached sample, full selection/deadline flags, native frame and last service frame. Cap64 records per match; no per-frame idle spam. This distinguishes a rejected UI request, a service cancellation, and a queued request whose service is no longer called.


## Native clock stall after fall/respawn (85E2)

Runtime weapon request655 was accepted with all owner/resource gates valid, but clock819644C0 and service clock remained1689 while plugin Hero frames continued. Request657 later showed held0/built0/mode0 and deadline1691: stage0 teardown completed, then both adapter stage1 and the native constructor waited forever. The macro is correct: native constructor8111FE94..FEAA reads819644C0 and requires it greater than E0C4. Native ordinary slot0 teardown81113FCA..FD8 uses the same clock+2.

Native level-loop clock owner is81170062..7012A. It reads byte81A0F4A2 and word81B53A08; if either is nonzero,8117007C branches to render tail81170140, bypassing every native frame increment. Otherwise game state0 uses8116E96A, state2 increments at811700F6..FC, and other states at8117010C..12. Thus manual Hero updates can continue while the underlying deadline clock stops.

Campaign death/checkpoint routine8111252C has void(void) ABI and only global inputs. It increments campaign death statistics, schedules the campaign fade, sets F4A2=1 at811126AE, and increments current world+498 by2. Native movement updater calls it at81115DC0 when fixedHeroZ is below exactly1.0 (81115190/AA stores1.0 in fp+28, reloaded into s17 at81115348/81115B50). That path bypasses the adapter's existing state121 timer cap, which only prevents the call at8114CE4E. Native same-world relocation81130D8E does not clear F4A2; no direct native clear was identified (full Hero/world reload clears the enclosing state).

Candidate correction hooks8111252C at the campaign request boundary, forwarding all ordinary calls. Suppression requires the synchronous adapter-owned Hero frame, RUNNING arena44, no frontend transition, one local player, validMPcontext, exact owner chain and cachedHero, plus HP<=0, native deathstate121, or the exact finite fixedHeroZ<1.0 checkpoint predicate (which can precede deathstate/HP publication). The existing native death movement, HP0 publication, countdown and collision-tested respawn remain intact. The hook does not write either clock gate or any clock. This prevents the campaign-only request before its statistics/reload side effects. It is not a recovery for an already-latched session; runtime validation must begin a fresh match.

Bounded request diagnostics now append clockGate(F4A2/B53A08) and gameState. The checkpoint guard logs at most8 suppressions per plugin lifetime, including Hero/state/HP/frame/gates. Runtime prevention and post-respawn held reconstruction subsequently passed in AA8D, as recorded below.


PS3 MP contrast:348648 is owner-based death admission, avoiding repeated death when owner+19E4 is already93. It builds the MP death event at348744..7B4, clears owner610/1A76, and invokes the owner state interface with93 at3487CC..804. It does not set Vita's global campaign world-reload latch. The adapter guard preserves the current retained121/countdown substitute; full event/network death parity is not claimed.

Strict full-TU object compile with -O2 -Wall -Wextra -Werror passed for main4F9CAF393464E3DB1F318A0F081F65B73098009EDF1F841CF0FEBB1D0BA3EECC and weapon diagnostic253A1D8EDFB66D85E4816FEDE1C8BD7C96336193877D08674CE196F470E373AD. Independent review by emulator_compat PASS: void globals-only ABI, relocatable prologue, latch writer, native clock gate, and sole fp+28=1.0 store/reloads independently verified; strict compile reproduced. Calls outside the synchronous Hero frame (including future vehicle/callback death paths) intentionally forward and are not covered by this repair.


## AA8D runtime: fall/respawn clock and Flux reconstruction PASS

Root tested a real fall with inputs684/685, entering native state121 with HP0, then waited before Cross686. The guarded checkpoint requests were logged at native frames15589 through15596, each with clockGate=0/0. The ordinary death countdown and native relocation completed; Hero returned to state0 with HP100.

Flux687 was then queued at native frame16127. Its constructor deadline was16129. The age30 probe at frame16158 and age120 probe at16248 confirmed held class0C04 and callback8129E133. This directly contrasts with85E2, where the same native frame remained1689 and the constructor deadline1691 could never expire. Native clock advancement and post-respawn held reconstruction are therefore verified for this real-fall sequence, without writing a clock or clearing a latched clock gate.

Evidence: root runtime report, to be preserved as `respawn-clock-runtime.log`. Scoped firing, the subsequent N60 switch and wrench checks in this AA8D run were still in progress when this note was recorded; they are not included in this pass. Earlier27ECE3 separately verified scope, zoom-in, ammo8→7 and normal unscoping. This pass does not establish all death causes, already-frozen-session recovery, vehicle/callback checkpoint callers, multiplayer death networking, or all remaining weapon behaviors.


### Final AA8D post-respawn checks

Saved evidence is `respawn-clock-runtime.log`. Input688 showed the dedicated Flux scope;689 L+Circle consumed ammo8→7;690 restored the normal camera. N60 selection691 reconstructed class18BE (age30 probe frame19116). Fire input692 was issued, but its ammo decrement was not captured before changing weapons, so this is not an accepted N60 shot-count check. Square693 reconstructed wrench0047/callback81558269 (probe frame19206) and produced native attack19 followed by idle. These results verify the post-respawn held-controller sequence across Flux, N60 and wrench.

Screenshot690 also shows the campaign Flux tutorial popup still active. Add scoped suppression of this campaign tutorial to the MP parity backlog; the working scope is not proof of full original MP presentation or zoom cadence. The popup trigger is being researched read-only before proposing a narrow fix.


## Campaign Flux tutorial trigger: read-only proposal

Retail Vita callback8129E132 performs tutorial admission before its weapon-state dispatch. At8129E190..1BA it reads a campaign hint counter at81B43A70+144=81B43BB4. When zero, the active definition variant byte (definition table81809500, strideF0, selected through81816468[111], byte+1) is zero, and view mode81A0E560 is zero, it calls81104B9A(locale0B78, token1B). At8129E1DC..204 the alternate path checks hint counter81B44AE4, the same variant-zero condition, and view mode>0, then calls81104B9A(locale186F, token15F).

Both locale IDs decode from the actual Vita global English table to the observed Flux sniper-mode/zoom tutorial; the text is identical, including control glyphs14 and18. These IDs are tutorial text IDs, not the coincidentally equal projectile class186F. The two native enqueue callsites are8129E1BA and8129E204.

Function81104B9A has two integer arguments and a void queueing contract. It checks the nine-item count81B6084D, searches queued locales in81B60862 to avoid duplicates, checks currently displayed locale8182BA38, and appends locale/token to parallel halfword rings81B60862/81B60850 using head81B6084E. The consumer81104C44 calls81102ED0(locale,token) at81104C78, then consumes the accepted record. The enqueue function itself does not mark a campaign hint as seen. No campaign tutorial counter writes are necessary to prevent the popup.

Narrow proposed restoration: hook the queue entry, forward all calls except the exact pairs(0B78,1B) and(186F,15F) while the validated RUNNING local arena44 context owns Hero and the exact live selected/built Flux111 controller (class0C04, callback8129E133, owned resident stream) is active. Prefer a synchronous bracket around the already-validated manual held callback if implementing a caller-ownership guard; review constructor/teardown enqueue coverage before relying solely on that bracket. Returning without enqueue lets the rest of the native Flux callback, scope, input and effects continue normally. Preserve existing unrelated queue contents; do not flush the whole ring, set persistent seen counters, globally disable hints, or change the view mode as a workaround.

The original MP Flux callback4657F0 begins directly with owner/weapon animation-state handling (465818 onward); it lacks the retained Vita campaign tutorial preamble. This is a presentation parity issue distinct from working sniper scope and verified ammo consumption. No hook or source change has been made for this proposal. Fresh-match prevention would not remove a tutorial already queued or displayed; handling an existing popup requires separate exact active-message ownership evidence.
