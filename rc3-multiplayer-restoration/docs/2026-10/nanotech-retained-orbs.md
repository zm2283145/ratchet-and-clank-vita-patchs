# Nanotech health-crate restoration

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

Implementation: `ratchet-and-clank-vita-pattchs/rc3_arena_pickups.inc`. Initial strict full-translation-unit compilation passed; no runtime result or deployment yet. Parent owns emulator validation.

The old adapter only broke the box and started its respawn countdown. It never spawned the health pickup or awarded health. Health crate class is **1AF2**; its Nanotech child is **1AF3**. The converted level44 model table contains class1AF3 with pointer0 intentionally: the original effect is procedural, not a missing mesh to replace.

| Behavior | PS3 evidence | Vita implementation |
|---|---|---|
| Spawn original Nanotech child | 7680D8; crate helper739DA8 | retained8150D34C(parent,0) |
| Spawn while box is intact / respawn | 73BD2C and73A124 call739DA8 | available-state child creation |
| Original four orbiting sprites and drawing | 769800 states0/1/2 | retained8150D6BC, native class callback |
| Health eligibility | 73B184, specifically73B244..268 | local alive hero, current health below maximum |
| Collection radius | 73C180..1C4; float73BA10=4 | squared distance from crate below4 |
| Full heal | 73A72C..734 | authoritative Vita integer current81A0F700=max81816510 |
| Pickup sound | 73A49C..AC invokes27D828(1,0,crate,1ABA) | retained811DEE34(1,0,crate,1ABA) |
| Native orb disposal | 768BAC | retained8150E1F4 |

The crate lifecycle is available -> broken/dropped -> consumed -> timed respawn. An intact health crate contains Nanotech; after a genuine native hit it hides its shell and retains its child until a living, injured local player approaches. Full health does not consume the item. The authored timer begins only after collection. Authored-disabled crates remain disabled. Multiplayer network prediction/acknowledgment is replaced by one deterministic offline local transaction; no network owner is fabricated.

The retained child callback runs through the native Moby update list. The plugin does not double-update it. State3's collection code is stripped on Vita, so the include ports the original four-sprite trajectory separately while leaving the original sprite art and particle allocator in use. Reference files `ps3-nanotech-consume.txt`, `ps3-nanotech-update.txt`, and `vita-nanotech.txt` preserve disassembly used for this mapping.

Collection initialization follows PS3 769288..76956C: predicted target = position-.75*velocity; auxiliary vector=-5*velocity; gravity-relative half-unit offset; double cross product; rotation -pi/2; normalized length5; four control vectors rotated by i*0.44854962825775146; randomized lifetime20..80. The Vita local fixed-state velocity is81A0CFA0/4/8, not Moby+80. The scalar cubic polynomial is the instruction-equivalent of PS3 1FFBDC. Each frame follows768FF0..7691FC, advancing each orb toward the moving predicted target and creating the native type3E trail particles with original colors and attributes. Curve metadata is kept in plugin storage instead of assuming unused sprite fields can be overwritten safely.

**Remaining effect limitation:** PS3 768D58..768F7C emits an additional owner-attached burst through the multiplayer owner's renderer after an orb arrives. That owner renderer does not exist in the reconstructed Vita owner layout. It is not invoked with a fabricated owner, and this slice must not be described as a complete restoration of every collection particle. The implementation ends after the four original orbit sprites finish their collection curves. It does not invent a replacement character animation or effect.

Native Nanotech retains its first child as a shared orbit owner at820ACCD0, leaving it in state4 after normal cleanup. The adapter tracks this retained owner separately after consumption. During arena teardown it clears the global only when it still equals that owned child, then calls native cleanup so the object cannot outlive its crate. Other Nanotech children are cleaned normally. Crate+78 is cleared only when it equals the owned child. All pickup records reset before the common loader or the arena exit releases world resources.

Main source changes are limited to forward declarations, health1AF2 dispatch inside the existing crate loop, release immediately before crate-record reset, and the new include. Existing weapon crates retain their previous behavior. None of the known crate classes maps to the already supported N60; weapon pickup visual/grant restoration remains separate work requiring each correct PS3-to-Vita gadget mapping and resource readiness.

Runtime checks: see native Nanotech inside each health crate; break at full health and confirm orbs remain; approach while injured and confirm one full heal, attraction/trails, and pickup sound; confirm no award while dead or modal UI owns input; confirm timer starts at consumption and restores box+Nanotech; repeat after quit/re-entry and watch for stale shared owner or duplicate children.

## Runtime emission blocker and scoped repair

The first emulator run confirmed that all three children reached state2 with the correct native callback8150D6BD and world position, but all four sprite pointers remained zero at frames30/60/120. The precise blocker is811B1A46: instructions811B1A58..6A test main context+C8 and return-1 unconditionally in MP. State2's branch8150DE74 therefore skips both draw registration and orb creation. This is a stripped multi-view wrapper, not a missing Nanotech model (the child is procedural).

`arena_nano_emit_frame` reproduces only the skipped8150DE78..DEA6 branch for plugin-owned, validated state2 children: the retained single-view frustum primitive81022DF8 uses the original48-unit sphere;810E6F24 registers the original8150DF04 draw callback;8150D3B4 and8150D63E calculate and emit/update all four original sprites. The current render-view pointer817FBC74 is checked before use. Native state2 continues to advance the orbit angles itself; this does not invoke its update a second time, patch any global visibility helper, or spoof MP mode. The adapter remains inactive for all unowned children.

The repaired include passes the strict full translation-unit compile. Its visual, healing, and teardown behavior still requires the next emulator run. Bounded diagnostic snapshots record child state, flags, native callback, shared owner, sprite positions/colors/attributes, health, distance, overlay ownership, and orbit center/angles.

The next runtime (548BA36A) confirmed four persistent sprites allocate and their positions update, but screenshots still did not establish a visible orb. Do not call visual restoration complete. Generic particle draw810B816C is gated by renderflags819E29C4 bit200 at810E5EC0, then six planes8213285C reject negative sphere tests, then texture810E6D3A resolves sprite byte2 through81BAED68 plus native texture table81B5943C. Bounded snapshots now record those gates, pool counts, texture lookup81BAEAD4, full sprite header, and each exact plane test. No draw flags or material pointers were changed. Native MP render setup811E6ADC normally supplies flags331, which includes200; diagnostics must confirm the runtime path rather than assume this gate is absent.

## Draw-time audit after actual crate24 break

`death-health-runtime.log` establishes all six orbit-sprite frustum tests positive, active header `4817003E` (camera-facing mode0, native texture byte23), nonzero color and original size30000. At810B8346 the native size multiplier is float bits369FC873, yielding approximately0.143 world units; that small orbit diameter is authentic and has not been enlarged. Flags102FF include particle bit200; the zero sampled during the break update is not evidence of a missing render pass. Native camera basis is prepared by810B7DDC from current view+A0 and consumed from819C5CD0/5CE0/5D10. The active sprite callback continues decrementing secondary fields, so allocation/update alone is no longer the unresolved question.

The new `arena_nano_draw` wrapper observes only each owned child's already-registered native callback. It captures draw-time flags, invocation count, camera basis, resolved orbit/core texture resource words, and native command-buffer advancement, then retains the exact8150DF04 callback. Logs remain bounded in the existing owner update diagnostics; no logging is added to the render callback and no global render hook, flag, material or geometry is changed. This distinguishes an unconsumed registration from valid callback execution with missing resources or invalid basis. Full-TU strict compilation passes; runtime values are pending.

Texture correction: the core calls810EE7C4 with logical43hex, which resolves through810E4BB4 and the word index table at81B5FC74. It does **not** use the orbit lookup810E6D3A's simple particle bias. Therefore a presumed core texture634 (567+43hex) is not established. The runtime resolver must determine its actual index. The boot-only lookup is also insufficient because its original table is shorter than this level-specific logical index; it must not be substituted into a running level.
