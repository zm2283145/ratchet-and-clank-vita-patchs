# Native Hypershot acquisition, trigger and placement audit

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

Source: local decrypted Vita ELF, PS3 reference ELF, converted authored gameplay and parent-owned emulator runs. This agent performed no emulator input or deployment. This consolidated note supersedes the earlier conservative full-placement admission; all raw disassembly/resource manifests remain separate.

## Current candidate

Traversal include SHA256 `F8D63A6EF8A99169B9DA9D6B7388F5EE9BB0ABC39C139BC64930437F187EDA43`.
Private placement include SHA256 `099134A87737B7FDF79D55468E03B005261EFDFB453972C54E5EB96DB082D36E`.
Native D1 archive SHA256 `3EC64F15BD1E93D88F8686163E943E35E9DCAD1DAA9DCE89C5A99F5154EC31C1`.

The latest source retains the native target scan, automatic gadget request, constructor, slot0 selector, exact original placement math and D0 callback. The placement is a private copy whose only behavioral change is processing slot0 instead of all seven held slots. A headerless native050A auxiliary in slot2 must never enter the original full placement walk. Plugin build and independent review are owned by root/emulator_compat. Full swinging, rope, release, chaining and cleanup still need runtime acceptance.

## Acquisition and original MP policy

Vita Hero81124126 calls targetscan81123BB6 at81124580 only if builtgadgetE0D8==11 or native context r8 is true. The retained SP context requires fixed338 groundZ==0, or fixed308-groundZ>2, or environment bytesE32D/E326/E32E/E327/E328. Circle-history promotion additionally needs fixed33C>.7, forward speed178>5*818155B8, and no floor in a downward ray20 units ahead (81124252..24322). A plain stationary jump is not sufficient. B5FCA0 nonnull inhibits this context.

The native scanner clears validityD90E first. It walks32 cache cellsB5FFC8, requires lock212 zero, target flags1000 set and1 clear, HeroZ-targetZ<=3, distance<=16 (and targetpvar20 limit if nonzero), optionalpvar1C cuboid exclusion, and native facing helper81122F84. Normal cone is about70/80 degrees; swing44 uses90 horizontal; aiming1/1D uses5 on both axes. Lowest-ranked target is publishedD900, followed by mask2 LOS from HeroZ+.5 to orb. Only clear LOS publishes D90E=1; rankD908 is separate. A fresh target pointer withvalid0 is not accepted acquisition.

PS3 multiplayer379CBC..379D60 uses a different context: true unless all of floorZowner2A8!=0, signed materialowner370==-1, and abs floor distanceowner2AC<=10 hold. It calls scanner35B520 and publishes request1A76 only after validtarget15EE and original inhibition checks. PS3 floor producer346888 stores groundZ at346BAC, distance at346BC0 and material fromB19A0 at3469E4. Native equivalents81107432/3C store fixed338,81107484 stores33C,81107294 stores signedE320 from8108DD34. Both material decoders extract low5 bits and map invalid31 to-1.

The arena bridge computes that proven MP policy inside the existing validated native Hero before/after wrapper. It requires RUNNING level44, one active player, current original owner, living ALIVE state, owned14-target scene cache, no modal/vehicle/turret, ordinary category0/1/2/4, noF494/F498/F4A0 or lock212, finite floor fields, and neither built nor pending11. Only native81123BB6 selects/ranks/checks range/cone/cuboid/LOS. Adapter checks its returned valid target belongs to the authored cache and retains flags1000/!1, then publishes F4970->1. It never writes D900/D90E.

The extra native ray's hit payloadB53E80+18..7F is saved/restored for surrounding collision consumers. Ray cache counters+0C/+10 deliberately remain advanced:81086BFE increments the ray serial and810872B6 compares world entry stamps. Rewinding them would corrupt the native cache. Native target/LOS outputs remain fresh. The ordinary native scan may run later in the same frame; this costs another bounded32-target scan but does not change ownership.

F497 is an immediate intent handoff, not a plugin-owned cross-frame override. Native8111349C..E4 consumes it;81141E86 and81113322 clear it. No cross-frame cleanup guesses ownership from an indistinguishable byte1. Root explicitly approved this contract. Early failures occur before request publication.

Parity limit: PS3 scanner35B520 receives context1 and permits85 degrees on both axes at35B638..654; retained native cone remains tighter70/80 with native swing/aim special cases. No cone/range broadening was added. Source-proven actual material-1 can legitimately exclude stationary grounded acquisition; do not override it based on proximity alone.

Converted authored Metropolis targets19C4 (indices6..19) all have pvar50hex, cuboid1C=-1 and range20=0, matching original PS3 data. The14-entry native cache bootstrap uses these authored objects; native SP bootstrap8110897A only recognizes0323. No target is spawned or invented.

## Circle fallback and native selection

The diagnostic Circle-to-N60 fallback formerly tore down any non47 gadget before native Hero firing. `arena_traversal_blocks_gun_fallback()` now protects exact validated built11/pendingF4C4==11 or nativeF497 with current authored valid target, flags and inhibition checks. Nearby or cached targets alone do not suppress ordinary Circle. Explicit wheel selection remains independent. Pending gadget isF4C4, not construction modeE0D4.

Native811132F6(0) at8111349C..E4 consumesF497, saves previous builtgadgetF4E0 and requests11 inF4C4. ReturnflagF4FC is consumed at81113830..A2, restores previous selection and clears saved state. Native state constructor8114871A..36 sets returnflag when priorF497 was true and currentF497 becomes false. F4FC is a boolean; F4E0 is the saved gadget. Slot0's explicit override isF4A8 (literal81113824 and consumer811139BE..3A06);F4AC is the next slot. Deferred resource selection isF518. These cells are validated against supported resident gadgets before native selector admission.

Actual Circle dispatch81132E4C requires heldobjectE0B0, constructionmodeE0D4==2 and builtgadgetE0D8==11. It reaches8113389E, checks native configured fire maskE0C0/history, Hero category, targetD90E and fixed206 cooldown.81133A92 enters43, with later native sequence44. The adapter does not directly enter those movement states.

The arena auxiliary hook previously ran only constructor8111FE72. Its firearm adapter explicitly omitted selector811132F6; therefore a validF497 request was never consumed. New `arena_traversal_weapon_stage()` runs immediately after that existing constructor inside the existing auxiliary hook. It participates only with validated native automatic intent or built/pending11, D0/D1 resources, current living owner, no modal/vehicle/turret/explicit weapon stream operation and supported current/pending/return/deferred selections. Explicit Square yields to the established wrench owner; explicit firearm requests take precedence.

The slot0 part of81113F34 is retained: D0 ready counter, selector, optional idle transition, original held callback once (including native first-person exception). Existing firearms retain their established post-Hero counter/callback once. Native mode3 slot0 teardown is immediate at81113FC4..CA even without animation-done; the adapter preserves the counter and81113E8C deletion, then never dereferences the deleted held pointer. Native D0 owns child construction and lifecycle.

## D0 and D1 closure

Native gadget11 is classD0, callback812628E8/Thumb812628E9. At8126291E..46 it reads pvar14 and lazily creates D1 through81267354. That factory creates classD1 with pvar80; callback81267416/Thumb81267417. D0 maintains child position and basis from original bone0 at81262AC6..B02. The previous D0/AD archive genuinely lackedD1.

The isolated D1 graft is documented in `traversal-d1-assets/README.md` and its manifests. It appends stock Vita level1 D1 model/GPU streams/texture and replaces only level44 engine, engine_vert andvram. The archive manifest and all8090 other compressed entries are byte-identical. No gameplay, sound, animation bank, callback or executable payload is replaced. Resource closure alone does not prove rope/swing functionality.

Runtime27ECE3 initially rejected reason1 because the guard incorrectly required3 D0 animations. Authentic D0 header has one animation (descriptor+C=1), nine bones and animation0; D1 has8 animations. Native81113F96 checks>=2 before idle1 and81113E14 checks>=3 before putaway2, so those animations are optional. The guard was corrected to>=1 plus valid actualanimation0; model/callback/bone checks remain. Corrected include6764AAEF4087DEC743E7B18D8A27C0C79E821E7BA9388F1DB723E25F936F67E2 passed strict syntax and independent review.

## Fresh placement and headerless auxiliary

Original8112068C sequence is constructor8111FE72, full placement8111F3C2(Hero),8111E8D2,8111C89C,81113F34. The placement routine loops seven held slots ofstride50. Slot0 copies Hero38/3C, resolves definition index81816468[built] and definition81809500+index*F0, then attachmentselector+C. Matrix isfixedCEB0+C30+selector*40; position isCEB0+C60+selector*40. It calls8111ED3C and then original normalized basis/Euler/flags logic. ED3C alone is incomplete; generic gun joint29/orientation offsets are not a substitute.

Producer81120740 calls8117A6F6(Hero,9,8182E684,81A0DAE0). Crucially, native811246BE calls this producer immediately before811246C2 enters the auxiliary hook, so matrices are fresh on the admitted path. Table entries are32-bit, stride4:810B6B70 readsword and810B6BB2 increments4. ELF table is[0,1,2,3,4,5,6,29,30]. All22 converted86-bone MP candidate rigs pass the offline nine-joint record audit.

Initial conservative fullwalk guard required all other21 potential held pointer cells null. Runtime85E2 proved the sole blocker was slot2primaryE150 class050A, while selector1, all9 joint checks, finite and basis tests passed. Native constructor81120218..2EC selects gadget23 by default (24 is another050A definition), creates050A, explicitly nulls callback at81120288, and sets modeE174=2. This is distinct from slot3 pack/companionE1C4/E1C8. Definitions23/24 select matrix4. Gadget23 fullplacement invokes8111F18C at8111FA3E..76 using immutabletable8182C0A8={7,8,10,-1}, Hero bone matrices8/10,050A rest translations1/2 and bufferB618C0.

A bounded allowance was independently reviewed but failed runtime1A3E on descriptor binding. Complete read-only diagnostics95CEAC64ACA439AA5771F54E8D0FC055667E89D6FCD7C24F9490F90D3DE1B2D0 then captured all model/supplemental pools, object identity, descriptor fields, definition remaps, matrix4 and all skin prerequisite results together.

AA8D confirmed:050A mapIndex255/modelCount131/boundFFFF, tableDesc0/tableCallback0, supplementalCount36/callback0, objectIndex255/objectDesc0/objectCallback0/flags0806/render0, mesh/bones/animations/rest/animation0 all0; latch0; remap23/24 unchanged; matrix4 valid; skinPassB (Hero8/10/table pass, auxiliary rest data absent). Nativeallocator811788E4 has distinct model-class-match versus supplemental/headerless paths; mismatch writes descriptorNULL at811788EC. This object is truly headerless, not an alternate valid binding.

Fullplacement is unsafe with this null descriptor.8111F4BC checks only Moby!=0. Type23/mode2 sets the special skin flag;8111FA46 passes object24 without a null check to8111F18C, which dereferences descriptor18 at8111F2DE. No null-model allowance or unrelated050A asset graft is justified.

## Exact private slot0 clone

Root authorized a private copy of8111F3C2..8111FE72:2736 bytes/805 instructions, original SHA256 `38ACF018D13A8BDAA6F24368374581066DD764CB5C190CAECD7F93E1A7D879B3`. Generator `tools/generate_hypershot_placement_clone.py` asserts exact sourceSHA and contiguous instruction layout. Its only behavioral change is CMP8111FE5A bytes0729 to0129 (outer loop limit7 to1). The inner loop already skips secondary/tertiary cells for slot0 at8111F47E..48E.

All original floating-point math, stack alignment, internal branch bytes, absolute globals and placement calls remain. No PC-relative literal loads/tables occur.28 BL sites relocate through13 native Thumb-target veneers;8 BLX sites use an ARM817A6004 veneer with lowbit0. Each veneer uses `ldr.w pc,[pc,#0]` with aligned destination word, preserving every argument/LR and native return ISA. It must not blindly OR1 onto ARM targets.

Traversal includes the generated private routine and validates all2736 original live source bytes withmemcmp once per arena plus fixedbase81000000. Mismatch logs reason4 and refuses. Source validation resets on arena generation release. The native routine is never patched and no held-slot global is masked. Only slot0 secondary/tertiary cells must be null for its native selector/teardown; unrelated auxiliaries are neither consulted nor touched by the clone. D0/D1 resource/owner/intent/selection/fresh-matrix guards remain.

The earlier fullwalk050A allowance is removed and superseded; it never admitted the headerless object at runtime. Generated include099134A87737B7FDF79D55468E03B005261EFDFB453972C54E5EB96DB082D36E and traversalF8D63A6EF8A99169B9DA9D6B7388F5EE9BB0ABC39C139BC64930437F187EDA43 pass strict syntax. Parent frozen plugin2C9A6C1C5E844FE3189616EA3DA9C0F16C054320898EBAEAD887BCC02B77ECF9 builds successfully. Independent assembled-byte/ABI review is pending at this checkpoint.

## Runtime evidence and acceptance limits

- 0EFA fixture82 near healthcrate25: orb1 cone/range passed (~14.982 units), but target stayed staleorb5 andF4970. Native SP context wasfalse. Candidate position649.695,362.464,362 toorb650.619,348.001,368.182 is inside16 narrowly; facing matters.
- 9C8 movingjump566/Circle567: authoredorb1 valid1/F4971, built/pending47 unchanged. Successful acquisition exposed the suppressed selector.
- 27ECE3 withD1 archive: helper did execute; buffered reason1 showed the incorrect three-animation guard.
- FEC544/85E2: resource check passed; reason3 isolated slot2050A, with fresh valid matrix/joints.
- 1A3E/AA8D: complete identity proved050A headerless, preventing safe fullwalk.
- AA8D also passed parent-owned clock/respawn and Flux/N60/wrench construction checks; these are separate from traversal acceptance. Parent Quit694..697 passed.

Bounded target diagnostics use at most32 three-line samples per arena generation near an authored orb within22 units. They report before/after target/intent/context, real cone helper/rank and authored pvar values; diagnostic cone helper is read-only and adds no ray. MP early guard bits identify availability/vehicle/turret/category/F494/F498/F4A0/lock/built/pending/nonfinite/original floor exclusion. Weapon lifecycle reports cap48 changed tuples; reason1resources,2unsupported selection,3placement and4exact-clone source mismatch. No diagnostic fabricates targets, damage, ownership or position.

Still required: actual D0 construction and D1 child, native Circle attach, rope/art,43/44 swing, release and landing, fresh next-anchor acquisition/chaining, native previous firearm return, explicit Square/wheel transitions, death and Quit/reentry cleanup. No statement here treats acquisition alone as completed traversal.

Independent emulator_compat PASS includes the final linked ELF:805 instructions/2736 bytes and14 veneers match a separately assembled audit object;72 internal branches preserve targets;28 BL and8 BLX preserve native target/ISA; CMP7-to1 is the only noncall byte change. Final Thumb symbol81021151; ELF SHA256222FE73456B8198A0B27029CBAA959D07F489B27062409A0279156BF8A872D72. Reviewer found no remaining static blocker in source guards, null-cell admission or fresh matrix ordering. Independent JSON audit artifacts are saved alongside this note. Runtime remains pending.


## Handoff checkpoint: native attach reached, release/chain and rendering incomplete

Installed plugin remains `2C9A6C1C5E844FE3189616EA3DA9C0F16C054320898EBAEAD887BCC02B77ECF9` with the reviewed slot0 clone and D1 archive. User confirmed partial swinging physics but no visible held Swingshot model and inability to detach/reconnect reliably. First runtime: built47 -> pending11/mode3 -> built0 -> built11/mode2, Hero7 ->43 ->44 ->121, without crash. Subsequent airborne attempts sometimes equip11 with valid target but never enter43. Evidence: `hypershot-slot0-runtime.log`.

Exact native state43 constructor81143788 copies selected anchor A50 to attached anchor A54, initializes rope values and animation47. Update811398DC applies tether constraint/physics. State44 constructor811439F8 and update8113DC2A are released airborne motion, animation0B. Transition decision8114B762 keeps43 while pad+A0 & E0C0 firemask is held; releasing after native-scaled10 ticks enters44. Release before40 ticks sets A48. PS3 independently matches at37581C..37586C. Reattachment uses original fire dispatcher811339B4..33A96: allowed movement category, history/held input and readiness, valid A5E, cooldown206==0, then43. PS3 counterpart3729EC..372A30 matches. Native44 scanner widens horizontal cone to90 degrees. No justified button remapping or invented state transition was applied.

**Source-only diagnostic candidate, not built or deployed:** traversal include SHA256 `940D3A055FBBB0DE0F601805650E0A4F161459AA98ADFBCC72C0DF1B17C9C739`. Strict native syntax compilation with -Wall -Wextra -Werror passed. Private placement clone unchanged. The existing32 post-Hero samples now include built/pending11-only fire gates F49D/F494/E0CA, A0/A4/firemask, ready counter, timer, cooldown, selected/attached anchor, rope fields, and guarded D0/D1 descriptor/callback/pvar/state/animation/visibility/position/basis. No native input-history consumer is called by diagnostics.

Early before-Hero exits now emit at most24 changed reason/index records over the plugin lifetime; release does not reset that cap. Reasons:1 session/record/transition/owner gate;2 invalid authored span;3 changed span/Hero;4 owned cache mismatch or invalid target (index and exact expected/actual pointers, class/state/flags logged);5 target collection callback/pvar/count rejection;6 count not14;7 nonempty native cache blocks binding;8 modal/respawn/dead/stream gate;9 D0 resource unavailable. Successful43 in old logs stops probes and weapon reports, and cache rebinding appears after death: investigate these guards first. No guard was weakened.

Next test: build this diagnostic candidate, use one actual airborne attach, then release Circle and press again toward the next anchor. Correlate early guard reason with action/visual snapshots before attempting a behavior fix. Keep source-based release semantics and original scanner/LOS. Remaining rendering investigation: D0 callback812628E8 tail queues custom draw81260FBF via810E6FD4 if flags34 bit1 is clear; D1 deliberately sets hidden flags41 in its callback, so do not force D1 ordinary mesh visibility. Omitted8111E8D2 only colors slots4+, and8111C89C returns immediately for gadget11; neither explains its missing visual. Renderer bounds/PVS/custom draw submission are the next read-only checks if live object descriptors and callbacks are correct.

## 2026-10-08: native swing-camera ownership repair

This section supersedes the deployment/status paragraphs above. Installed
plugin SHA256 is `04BF8355FE68EF146085A501C8101E29A0DC7442C6A8582127BF4F396FFAF14F`,
from `swing-camera-owner-20261008-source` and its sibling build directory.
Canonical/frozen traversal SHA256 is
`387B8E882F0FE7AD6791603212A37667DF018B4B2648B92D6DEE3E9EBB2AFFB0`.
Main4F9CAF39, placement099134A8 and archive3EC64F15 remain unchanged.
Strict O2/Wall/Wextra/Werror build and unchanged-input manifest checks pass.
Physical Vita remains v124.

### Confirmed failure and narrow repair

8206 diagnostic runtime, fixture108/jump745/Circle746: native7->43 at1956,
then early reason1 with current819D69D0 instead of expected819D6710, same Hero,
same authored span,14 targets, HP10 and both traversal assets present.
Release747 entered44 at2073; repress748 did not chain. After genuine respawn749,
fixture109/jump750/Circle751 reproduced the same ownership rejection.

2300 follow-up with shared live-log reads recorded:

The observed current camera record was819D69D0 with type7/6 and state819DE900. Its Hero matched both the parked original state819DEB80 and slot Hero, and the owner-chain predicate remained valid.

The camera switch is native, not player loss. The fixed-current-camera guard
was clearing the bridge's complete cache and preventing per-frame availability,
slot0 placement and D0 callback service throughout43/44.

The correction admits ordinary6710 unchanged, or exact69D0/type7/6 only in
43/44 with the retained14-target generation and same live/parked Hero.
Current state must beE900 and ordinary parked stateEB80; general live owner
validation still runs, and all span/cache/target/resource/placement checks are
unchanged. Camera identity is checked before following the general owner chain.
No camera/target/physics/input/cooldown/visibility fields are synthesized.

### Runtime acceptance and limits

- 04BF first repaired run, fixture114/jump794/Circle795:43 at448. Action probes
  continue on camera69D0; ready counter advances, cooldown39->0, selected target
  changes while attached anchor staysBC0, and D0 progresses9->12. The held model
  and green tether are visible in `swing-camera-owner-20261008-attached.png`.
  Release796 enters44 at557, with D0 subsequently14->1. Repress797 is too late:
  target validity is already0. This is not a successful chaining test.
- Fresh controlled chain, fixture116/jump809/Circle810:43 at3200, attachedBC0.
  Native scanner publishesAC0 (orb0). Release811 enters44 at3259; Circle812
  enters43 at3267 with selected=attached=AC0 and native cooldown40.
  `swing-camera-owner-chain-20261008-runtime.log` and screenshot retain evidence.
- Real fall, respawn813 and fixture117: a late fresh press817 attaches from6
  at6823, with visible model/tether. No next-anchor chain was proved in that run.
- Respawn818: the test script prematurely released its already successful first
  attachment at10551; native44->2 landed and returned47. Later held input missed
  attachment. Do not misreport this as a successful repeat chain.
- Respawn823 (cycle3), fixture129, jump824/Circle825:43 at12784. Snapshot133
  observes nextAC0 valid1 while43; release826 enters44 at12849; Circle827
  reenters43 at12857. Snapshot134 still shows43/AC0 valid1; screenshot
  `swing-camera-owner-chain-20261008-repeat3.png` shows the second visible tether.
  No position fixture is issued between either pair of anchors.
- After the fourth native respawn828, wheel829/830 reconstructs Flux111;
  scope831, scoped shot832 and return833 work. Native gun probef600 and the
  return screenshot show ammo7 after initial8. Original checkpoint suppression
  logs clockGate0/0 at4332..4335; the main checkpoint hook was not changed.

The native cone/cooldown/fire-history rules still apply. Successful chains used
a120-150ms release/repress, not the600ms interval that lost the next target.
First acquisition can miss while the gadget is still being selected. All14
targets, longer routes, landing parity and every old-target-after-fall timing
case remain unverified; do not broaden native gates to make them pass.

Live-log polling must use `FileShare.ReadWrite` (or `Get-Content`), not repeated
`File.ReadAllText`, which was observed to contend with the emulator's writer.
Earlier host aborts were `ucrtbase.dll`/C0000409/subcode5, including one loading
run and a post-respawn run. Their exact cause is not proven. The final run used
shared reads and temporary host log level6, preserved configuration, and
completed four respawns plus Flux without aborting. Native plugin logs stayed
enabled; these host failures are not evidence of native traversal behavior.

## 2026-10-08: user-reported no-selection failure and confirmation

The user reported that04BF no longer selected Swingshot or swung during normal
play. The earlier fixture-based camera/chain passes were insufficient coverage.
`swing-user-regression-20261008-before.log` records authored orb9
`8799A3C0` valid1/F4971 while built/pendingFlux111 remain unchanged. Reason2
reports saved47/return1: switching the shared firearm stream to Flux evicted
N60, so the blanket saved-gadget residency guard rejected the selector.

Actual ELF811134A8..E4 checks built!=11/pending!=11 and saves nonzero built
toF4E0 at811134D6 before requesting11. Native return consumption is later,
at81113858. For the owned slot0 automatic-acquisition path, validating the
previous F4E0 is therefore incorrect. F498 can clear F497 first at81113322;
that case must still validate the existing saved value.

The new source validates built instead of oldF4E0 only with automatic valid
authored target, held!=0, mode2, built!=0/11, pending!=11 and F498==0.
All existing live/resource/held-object/placement/input checks remain.
It never clears or overwrites F4E0/F4FC itself; the original selector does so.
Other paths still require the actual saved gadget to be resident. Bounded
reason2 diagnostics additionally expose forced/next-slot/deferred/selected
values and N60/Flux residency for subsequent failures.

Installed candidate SHA256:
`B0F74A9077FD185AB86CB7818935A4C133E15309D0A4F5ADCE0D4C2003FAD3CC`.
Frozen directory prefix: `swing-saved-weapon-20261008`.
Canonical/frozen traversal:
`A445E6F10AFD757CCD1233A83E18A0100B2C20878A868C766FA1531670D67A32`.
Strict build/manifest checks and installed hash comparison pass. Main source,
placement clone, resources and physical Vita are unchanged.

**User confirmation after deployment:** "ok it works again correctly."
The new run uses only ordinary controls plus read-only snapshots136..138,
not position/HP/ammo fixtures. Agent walking/camera inputs834..851 were
interleaved with user testing before manual activity was recognized; the
agent then stopped sending input. Native manual-run evidence includes:
N60->11,14->43 at11447,44 at11503,43 at11533,44 at11599,ground0
at11670 and previous47 restoration; further43/44/43 sequences at12073/
12135/12161 and12919/13007/13014. This is not an isolated scripted test.
The specific Flux-origin guard fix is supported by the pre-fix user log and
verified native ordering; user confirmation must not be presented as a full
weapon-transition matrix or all-anchor parity. Current process19944 is left
under user control; no active scripted input remains.
