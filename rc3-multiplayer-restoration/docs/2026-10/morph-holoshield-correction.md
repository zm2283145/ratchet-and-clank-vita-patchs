# Morph-O-Ray / Holo Shield identity and dependency correction

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

2026-10-07. Safe offline checkpoint; no game source, archive, asset graft, runtime memory or emulator input changed. The user later resumed; subsequent work remains offline. Swingshot diagnostics are ready for parent-owned runtime testing.

## Definitive identity and ammo evidence

PS3 ELF uses VA minus10000 file offset. Definition baseC57120, stride80:

- Row9/C575A0 starts `14d5 14d4 10a7 ffff`; capacity halfword+1E=0; effect magnitude+30=7.5.
- Both original PS3 level39 and retail Vita English locale14D4 say `Morph-O-Ray`;14D5 is its pickup message. Existing setup modal independently uses glyphEA77/locale14D4 in its eighth weapon toggle.
- Row12/C57720 starts `0d25 00c3 10a5 ffff`; capacity+1E=8. Locale00C3 says `Holo Shield Glove`.
- Retained Vita gadget103 is Holo Shield1868, capacity8. The formerly reported PS3-zero/native-eight discrepancy compared DIFFERENT weapons. Do not map native103 onto MP slot9 or label it Morph-O-Ray.

## Exact controller edges

Morph held10A7 callback482058 initializes pvar38=1.0 and publishes progress through2D0900. Active input uses owner1AF0/8BFEF0 and8C0274; target filtering47FEE8 and fallback480088 select pvar10 target. Target metadata11C244 supplies progress baseline; active progress subtracts row30 times the original timestep/scalar and feeds ratio pvar18/pvar14 into pvar38. Completion at482Dxx has separate player-owner handling and non-player handling. Do not replace this with a fixed instant health write or synthetic damage event.

Non-player completion at482DA4..DD8 randomly selects one of two original factories:

-482DC4 calls3EC28: creates class10AE, pvar200 at3EC40..60; swaps the visible model to10AD at3EC7C..84 while retaining its own pvar/callback.
-482DD8 calls3A130: creates class10AA, pvarA0 at3A148..68; swaps visible model1080 at3A184..8C while retaining its own pvar/callback.

The exact transformed creature names are not assigned here without source-backed labels. These are controller/model pairs, not shield support or simple rendering effects.

PS3 registration10AA OPDBD4338 resolves390D0.10AE OPDBD43C0 resolves3DB70. Vita registration binds10AA to81041539 and10AE to81041DC5; their even entrypoints81041538/81041DC4 are both `bx lr`. Held10A7 binds812EC8AB, also `bx lr`. Native helper810425A4 still creates10AE and swaps10AD, but its existence does not restore the stripped update. Do not execute stub+2.

Separate Holo held10A5 callback47F1C0 calls4841B8 at47F848. Factory4841EC..218 creates10A9/pvar80, registered callback484C28. This is a proved edge;10A5 must be removed from Lava10A4's supposed blob closure. Lava closure needs a fresh audit rather than reusing the old neighborhood assumption.

## Current resources and prerequisite boundary

Current baseline `traversal-assets/output/level44/engine.ps3` contains real model headers:

| Class | Current header |
|---|---|
|1080|004E6F10|
|10A4|004F0480|
|10A7|004F2DD0|
|10AA|004F4560|
|10A5|006BE2C0|
|10A9|006F4980|
|10AD|006F4C70|
|10AE|00707A80|

Thus no missing native186D graft is a prerequisite for authentic Morph. Existing transformed art is not yet proven complete for all animation/sound/effect branches. Earlier model offsets refer to older conversion snapshots and must not be copied blindly.

A faithful Morph implementation requires: exact held animation/hand binding and continuous beam assets; input/release and target cone/LOS filtering; owner/team/target eligibility; progress and original HUD source; exact target conversion/removal ownership; both transformed-controller ports and their model/animation/audio dependencies; player transformation and restoration path; and cleanup on switch, target loss, death and level unload. No code proposal should declare it ready by constructing a callback-inert10A7 alone. Common weapons adapter remains untouched, pending coordination and this dependency proof.

Optional Holo resource facts remain valid but are deferred: native streamslot33 held1868; deploy813F0050 creates186D/pvar900, callback813F0EBB. Retail Vita level1 has186D at83A3D0..83B9A0, real self-relative mesh70, two regular materials, native vertex/index streams. No candidate was written because parent prioritized authentic Morph after this correction.

## Target eligibility, progress and cleanup prerequisites

Exact target filter47FEE8 rejects null, Moby statesFD/FE, missing model or model byte46!=5. It resolves a player owner through342F24, invokes owner vtable1C with the source team argument, and rejects owner category19EC==14hex plus a guarded mounted state31 case. Non-player objects with Moby34 bit0 set are excluded. Classes10AA and1080 are explicitly excluded. Target metadata11C244 must exist and metadataE must differ from3. These are original ownership/type checks; a broad sphere query accepting every nearby destructible would be incorrect.

At new target482AA4..B30, metadata halfword4 (signed) becomes pvar14 and metadata float0 becomes remaining pvar18. Target retention timer is independent pvar44. The remaining value decrements by definition+30 * globalC1DE6C * float1.2 at48204C, then clamps to0 and publishes pvar18/pvar14. Upgrade selection uses original row9's signed upgrade index23 and owner1AF2 bit9. A failed/released target is not an ammo grant or reset event.

Player completion482CD4..D88 writes metadata17=9, records source owner at target-owner2550 and upgrade flag2554, and chooses metadataE2 or4 when the original type was1. This relies on the real player transformation owner service. Non-player factories are not a valid substitute for this branch.

Sound/event27D754 is used at completion(3,0,held) and for the active loop(1,4,held); do not treat every call to this generic event helper as ammo consumption. No known finite-ammo consume363C04 call is present in held482058..482FA0. Full owner-level ammo semantics still need validation, but replacing zero capacity with native Holo's8 is definitively wrong. Release482E24 clears pvar10, pvar1E and timer44, marks58=1, validates sound-handle ownership then stops27D0A0, returns held animation1, invokes owner3504B0 and restores HUD progress1.0.

Beam/render routine480F48 is substantial and separate: uses original rayA7120, joint/matrix service2114A0, target metadata, ribbon/effect work2BC860/258820/25E4D0 and effect registration1350F0. Resource presence alone does not provide the missing beam update. Raw source evidence is preserved in `morph-holoshield-disasm.txt` (3596 disassembly lines).

Recommended implementation sequence: first map exact animation/joint/sound and beam/effect primitive ABIs, then port held target selection/progress/release without fabricated weapon ownership. Before enabling transformation against any target, supply its original metadata/owner contract and port both required transformed controllers or prove the exact applicable branch. Validate all resources up front and keep the weapon disabled until its full advertised behavior works. Current local arena lacks a proven restored opponent-transformation owner, so a visible Morph model by itself would not satisfy the requested restoration. No common weapons adapter changes were made.
