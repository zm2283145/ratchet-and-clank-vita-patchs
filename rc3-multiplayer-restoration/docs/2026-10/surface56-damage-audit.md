# Walking-edge damage: native surface56 and lethal126

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

Read-only2026-10-08. No source changes, emulator control, input or deployment. Parent's fresh5F8B observation was independently located in current emulator plugin log lines49174/49182/49184: current2→requested56 frame4159,56→0 frame4271, then0→134 frame4272. Thus the damage reaction precedes the later jump/pad state. Evidence listing: surface56-native-evidence.json.

## Exact source of the one-point loss

Native ground support8110727E calls8108DD34, which decodes collision-global81B53E80+1C: negative means-1; otherwise low5bits,31 remapped-1.81107294 stores signed material81A0E320. This is collision surface metadata, not a pad script's health fixture.

Native surface service81111ED6 reads that material, clears/rebuilds flags. With F49E clear, it derives contact boolean from fixedHero81A0CEB0+360!=0, with specialstate128 exception distance+33C<0.4. Material1 sets E327 at8111214C..5A. E327 plus contact enters the reaction path811121AE. F494==1 routes127; existingstate56 with fixed+46E==0 does not retrigger. Ordinary F4940 and HPnonzero requeststate56 at8111221A..1E.

State56 enters shared native constructor at81144266, then state-specific8114496E..: it initializes jump/reaction velocity and timers and calls81108B92(1) at811449E6. This accounts for10→9, independent of later jump input. Native animation62decimal/3Ehex is selected at81145EEE..5F04 with scaled4 duration. Do not infer projectile damage, scripted pad damage, or user jump damage from this event.

## The lethal state is conditional, and126 actually occurred

After the one-point subtraction,81144A10..52 checks HP and its other repeated-surface condition. If it needs death, it reads HeroMoby+24 (model descriptor), then descriptor+1A8. Nonzero selects126; zero selects57. The surface precheck when HPalreadyzero makes the same choice81112224..48. Descriptor animation-pointer table begins+48, so+1A8 corresponds animation88/58hex. This native lookup has no accompanying animation-count guard; on a smaller MPskin, any nonzero out-of-range word can incorrectly advertise that campaign death channel. Current descriptor's actual count/word remains to be captured before assigning that specific corruption mechanism.

State126 ctor81146F38..94 sets category20, HP0, large timer10000, and requests animation88 with scaled8 duration. It is a real native death branch. emulator plugin log already proves earlier runtime selected it: line48500 state2→56 frame1748762, line48501 state56→126 sameframe, line48502 anim88, line48504 HP0/respawnphase0. This is direct evidence the previous controller's recognition of only121—and now57—misses that accepted death. It is not evidence that all unknown native states should be classified as dead.

## Original PS3 multiplayer differs at the surface-policy layer

Exact analogous PS3 service34C9C0..CCAC reads owner+370 material and clears/rebuilds its flags. It handles magnetic2/A,0/E,D,B,8/C; it has no material1 damage/state56 branch. The shared PS3 constructor does accept state56 via36E664..668→36F9A0, but its inspected common entry has no Vita-style state56 one-point surface damage block or matching animation62 request. Merely sharing a state number does not establish multiplayer parity.

This makes walking into the Vita material1 surface an exposed campaign-policy behavior, not a verified authentic PS3MP hazard. Surface decoder parity is separately proven: originalB19A0 and native8108DD34 both extractlow5bits. The original source collision may containmaterial1 even though MP ignores that campaign reaction. Do not globally change collisiondata, disableall damage, reinterpret pad placement, or remap everymaterial1 globally.

## Bounded next actions for parent

1. Preserve the actual56→126/HP0 evidence and distinguish it from fall121 and grounded57. A narrowly validated126/category20/HP0 coordinator path could repair this already-accepted native death, but its animation must be source-authentic or safely bounded; treating88 as a supported MPskin channel is not justified. Parent/implementation owner should review before code changes.
2. For authentic surface behavior, adapt only the validated current MPowner's material1 campaign reaction after independent review of34C9C0 versus81111ED6. Do not introduce permanent globalmaterial writes or suppress genuineweapon/death events. The existing transitionhook can identify requested56 plus exactliveowner/material/contact, but an exact callsite/routine scope is preferable if feasible; other surface semantics must remain intact.
3. If a diagnostic is needed, capture signedE320, packedhit+1C, fixed+360/+35C/+36E, F494/F49E, prior/currentHP, Hero descriptor+0C animationcount and validated+1A8 word ataccepted56/126 transition. No extra input-history call or damage write is needed. Keep existing boundedlog policy.
4. Genuine weapon/enemy damage remains required for authentic grounded-lethal MP acceptance. This campaign surface loss can demonstrate actual native HP changes and Nanotech healing, but cannot establish originalMP damage parity.

## Concrete proposal for independent review (not implemented)

Fresh current D1-candidate171C descriptor is4F4770, animationcount69. Its out-of-table+1A8 word is00150928, nonzero. Valid animation34 relativepointer is000D7EF0. This directly explains how the unguarded native88 availability check can select126 for this skin; it is not missing authentic MPdeath art.

**Surface service scope:** add one wrapper on evenentry81111ED6 if parent approves the integration. Admit only inside arena_hero_frame_active, validated current ordinary/retainedowner and actualsameHero, RUNNING level44 MP1 singleplayer, transition0, matchinggeneration and not mounted; require original signedE320==1. Temporarily lease that one classification to-1 only while calling the original service; restore saved1 immediately after return. With-1 the original still performs its normal16-byte flags reset/preservedbyte and magnetic368clear, then reaches its existing81111F68 invalid-material earlyreturn. Thus E327 stays0 as in the originalPS3 material1 case, and no one-point damage or campaignreaction is triggered. There are no callbacks after the invalid-material comparison. For every othermaterial—including magnetic2/11/12—the wrapper forwards unmodified and preserves the existing boots availability lease. Outside allvalidatedMPconditions, forward unchanged.

This is a synchronous policy input lease, not collisiondata conversion or persistent material rewrite. Review its exact call order with the existing manualHero/traversal lease and ensure a stale session cannot restore into a new one. Do not skip the entireHero update. A transition-only56 rejection is less complete: E327 also influences81124214 and8113A1B6/8113A27E; suppressing onlydamage leaves campaignmovement semantics behind.

**Unsupported campaigndeath normalization:** before the original function in existing hero_state_transition_hook, independently validate the same synchronousMPowner, requested126/restart1, realHP0, currentHero descriptor and validMP34 resources; require count<=88 so the requested campaign88 channel is concretely unsupported. Request57 with the original restart semantics. PS3 actualordinarydeath57 uses34, and existing accepted57 remap/respawn path already supplies this source-proven behavior. Do not map arbitrary other deaths, fabricateHP0, force121, writecategorydirectly, or reinterpret originalPS3 bookkeeping147 as an animation. Requested126 on a skin genuinelycontaining88 should remain unchanged until separatelyreviewed. Normalization handles a new acceptedrequest; it does not silently repair a currentlystuck126 without a separatelyauthorized lifecycle action.

Actual tests should verify the material1 lease restores evenwhen originalreturns early; material2/11/12 sees unchangedclassificationandbootsavailability; SP/wrongowner/transition/mounted casesforward; noHPcallis suppressedglobally; actualdescriptorcounts68/69/88 reject88 and89+ do notnormalize; missingMP34 resourcefailsclosed; genuinegrounddeath57 andfall121 remainunchanged. Runtime repeatededgewalking should no longer loseHP from this campaign-only source. Genuinecombatdeath stillneedsseparateoriginaldamageacceptance.

## Authorized implementation checkpoint

Parent approved the scoped implementation. Main edits were released for parallel Nanotech integration at SHA256 `59BA201053FA6767BDD10B9FE6C5686854888FCB8A44E3121BDB1D38C2B7A8EC`. No packaging, installation or game input occurred. Native strict syntax and scoped whitespace checks passed.

Added offset111ED6/ref/install/release with immutable12-byte prologue admission `2DE9F0414EF220344EF22F36`: push.w{r4-r8,lr}; movw r4,E320; movw r6,E32F. Following bytes `C8F2A014B4F90050` are movt r4,81A0; ldrsh r5,[r4]. The first12 bytes have no PC-relative instruction; emulator hook relocation admission remains the parent's separate integration responsibility.

The new helper requires an active synchronous Hero call, RUNNING44/current44, transition0, one player, valid MP context C8==1, live owner chain, bounded Hero matching both cached sample and fixed F470, and no mounted vehicle/turret. It does not infer ownership from a modal. A real paused live Hero keeps passive MP surface policy; a frontend modal without an active Hero cannot admit. Only material1 is leased to-1 across the original surface call and restored immediately. No HP, collision-data or direct flag write was added. The original routine owns its normal flag reset and early return.

The transition hook normalizes only requested126/restart1 with actual HP exactly0, the same owner predicate, descriptor count53..88 inclusive and valid34 group/slot/record. It never reads the invalid88 table entry. It forwards57 to the original constructor, whose category20 and MP34 handling already exists. Category20 is deliberately not required before the constructor: the original56 caller still has its reaction category. No direct category or HP write is introduced. Foreign/SP/living/negative-HP/missing-resource/count89+/other-state cases forward unchanged.

New `tools/test_rc3_surface_policy.py` SHA `031D43EC88DFD9ED97AC75AB2FD72C7C694E0B428162A12202CB398242288DF8` extracts the actual owner helper and wrapper. It passes classification-1..31, exact restoration, boots-byte preservation, wrong scene/context/owner/mount/transition, frontend modal, live pause and chained-hook cases. Native physics is stubbed, not executed.

Expanded `tools/test_rc3_death_respawn.py` SHA `81967C1A7CAEA80147496F53F734A1FBEE6F994BCBBEFC8D7C3856ECFF2FCCF2` extracts the actual normalizer and transition hook. It passes126 normalization before construction, HP0-only admission, preservation of the caller's category, counts53/69/88 versus89, missing group/record, wrong ownership/scene/mount, restart semantics and unchanged57/121. Existing countdown, animation/resource and relocation tests still pass. These tests do not establish in-game physics or animation.

Independent review was requested from emulator_compat and was pending at main release. The main file may change after this hash for parallel Nanotech work; this checkpoint is not a frozen combined build.
