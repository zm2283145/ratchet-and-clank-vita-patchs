# Siege AI restoration, 2026-10-07

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

Read-only discovery paused for live respawn diagnosis. No AI source changes, enemy/projectile spawning, health writes or emulator input. Evidence: decrypted PS3/Vita instruction pickles, original PS3 level44 and converted hardware-assets gameplay.

## Authored scope

Drone109D: ten instances25..34, pvar3E0. Ranger Feet109F: twelve45..56, pvar3E0; child torso109E at feetpvar270. Existing plugin812EAFFA initializes appearance/child only; frame callbacks remain stripped. Controller173D is also stripped.

Twenty automatic turrets1A63 are95..114 (pvar260). Parent24C:95/98 blue light42;99/100 red light41;96/97/101 node89;102/103 node90;104/105/106 node91;107/108/109 node92;110/111/112 node93;113/114 node94. Four Gatlings1AD6 are142..145(pvar2D0), parent238:142/145 red41,143/144 blue42. Four anti-vehicle1BBD are171..174(pvar260), parent24C:171/172 blue42,173/174 red41. Player turrets10C2 are185/186, a distinct scope owned by turret agent.

Vita registration base819A8DD4+class*12 independently decoded:109D->812E9D8D;109E->812EA415;109F->812EA419;173D->8139C359;1A63/1BBD->814C75F3;1AD6->814F2FDB. These update entries are bx-lr. Do not call adjacent functions as substitutes.

## Real retained projectile closure

| PS3 producer | Class | Vita constructor | Vita callback |
|---|---|---|---|
| Gatling7C0B0 |1B35|8151B4E4|8151BFD6|
| Turret missile777AA0 |1B1E|near81516D7A, boundary pending|8151646A|
| Node shot7B41B0 |1B79|near8154856x, boundary pending|81547BBA|

Unlike their controllers, these are real native functions. Registry stores810AD516,810AD342,810AD9E2 respectively. Gatling constructor register ABI: r0=position4,r1=velocity4,r2=owner Moby(stored projectileB8),r3=first visualword; stack0/4/8 three remaining words;s0=trace threshold(pvar20),s1=damage(pvar34). Native allocation811789C4 failure respected; native scheduler/lifetime owns projectile. Update8151BFD6 builds damage descriptor81188C4C(mask10001,source projectile,damage34), ray81086A38(mask10,ignoreowner), hitglobal81B53E80, then impact effects/destruction. This proves native collision production, not yet final MP Hero HP delivery.

Exact PS3 Gatling fire746DB8 samples joint3. At746E44 r7=Gatling,r8=4,r9=pvar260,r10=-1; final stack word visualvalue. Damage746EC4 is authored25C plus teamprogression1F8*constant; producer call746ED8. Port original aim/spin/cadence; do not replace with proximity damage.

## Dependencies and first slice

PS3 Node707348 parent24C CBE->basepvar1C->config88;1A47->nodepvar2C->configA8. Publishes ownerrecord28,cached22C and teamBE bits10/08. Gatling745EA8 uses parent238/cached27C. Vita config88/A8 ownership is stripped: use validated plugin base/node semantic state, not fake PS3 owner records. Gatling7456E8 aims at target230 with target category, height and velocity. Helpers744550/744750/744940 perform acquisition/LOS, coordinator744Cxx consumes owner lists; exact full targeting port still pending. Damage745578 accepts10000, adjusts209438, resolves33DBB8, checks friendly-fire/eligibility before210D10.

Node firing706C60 type230=0 calls7B41B0;type1 calls777AA0. Authored type0 damage234=3,delay238=30,speed23C=75,radius240=2;type1 damage20,delay15,speed50,radius4. Missile target/vehicle dependencies make it a later slice.

Conversion defect: all four Gatling278 values are still swapped. Original0.01=3C23D70A, converted reads0AD7233C. 274 correctly3A83126F(~.001). Audit every consumed field and use validated scoped decode before activation.

Safest proposed real enemy health test: one existing red Gatling142 or145 against actual blue local Hero. First log exact original hostile acquisition/LOS/range, aim joints, spin/fire states with no shots. Respect Base Defenses and destroyed flags. Validate1B35 resource binding and native damage recipient before enabling original8151B4E4 shots. Keep missing target/attribution state plugin-private; never fakePS3 manager. Track shot/owner generation and teardown. Acceptance must show visible original shots, dodging/occlusion preventing hits, real collision lowering native81A0F700 once with invulnerability respected, no friendly selection, pickups recovery, Quit/re-entry cleanup. No success claimed. Rangers/Drone and vehicle missiles follow after this fixed-defense slice.

Node agent confirms capture groups0={96,97,101},1={104,105,106},2={107,108,109},4={110,111,112},13={102,103},14={113,114}; player turrets absent. Node defense refs116/117 need preciseclass/7223B8 mapping before activation. Detailed disassembly snapshots: siege-ai-ps3-disasm.txt and siege-ai-vita-projectiles.txt.
