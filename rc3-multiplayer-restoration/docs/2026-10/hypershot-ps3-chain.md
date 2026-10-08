# Original PS3 multiplayer Swingshot release and chaining

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

Read-only analysis of local `ps3_reference/RC3_PPU.elf`, compared with the retained Vita lifecycle reported by vita_hud_review. No game code, emulator state or controller input changed in this task.

## Exact original controls

Original MP state43 (0x2B) holds the rope while the configured fire input is held. PS3 state dispatch37581C reads pad(owner+2628)+A0 and masks it with owner+460. If any matching bit is held,375828 returns without releasing. Default non-wrench construction sets that fire mask to20 at352E20..24 (Circle in this game); optional control setup can add bit8 at353094..09C.

When the fire input is released, state timer owner+2F0 must be greater than native-scaled10 (37582C..3C). The owner state interface then enters44 (0x2C) at37584C..6C. The release path additionally sets owner+15C4 to7 times native movement scale and owner+15C0 to27 times native movement scale (375870..9C; float constants372EA8/372EAC). No Cross release check exists in this state43 branch. Thus the observed Vita43→44 when Circle ends is expected behavior, not itself a failure.

Vita agent independently mapped the counterpart to8114B762: held pad+A0 & E0C0 keeps43; releasing after scaled10 enters44. Retained Vita has an additional early-release flagA48 before40ticks. That flag is a platform-path difference, not a justified reason to override input.

## Original attachment and chaining admission

PS3 generic held-action dispatcher372018 reaches the Swingshot branch3728C8. It accepts compatible movement categories (0,1,C,4,2,1E,5), or states1D/80 or owner flag25F2. In that branch:

1. Input-history helper247624 searches recent configured-fire input in the native pad history. The requested history window is scaled5.5 or8.5 ticks, selected by owner+2DE (constants37200C/372010).
2. If the history helper misses, current held pad+A0 & firemask can still qualify once held-ready owner+470 exceeds scaled15.5 (3729A8..E8; constant372008). A newly pressed Circle is the ordinary chaining action, but the source also supports this held-input path; do not describe a fresh edge as the only legal trigger.
3. Target-valid byte owner+15EE must be nonzero, cooldown halfword owner+33E must be zero, and current state must not already be43 (3729EC..2A00).
4. The original state interface enters43 at372A0C..30. Its constructor36F294 copies candidate pointer15E0 into attached pointer15E4 (36F2AC/B4), initializes swing fields, and sets cooldown33E to native-scaled40 at36F31C..328. Common owner update decrements that cooldown through993594 at349E10..18.

State44 is released flight with category2, so it remains eligible for ordinary reattachment. The original does not require landing between anchors, and the scanner contains no explicit previous-anchor exclusion. Do not force another target, zero cooldown, or synthesize a transition to emulate chaining.

## Original target acquisition

Scanner35B520 resets valid15EE, ranks up to32 cached authored anchors, publishes candidate15E0, then confirms LOS before setting valid1. It skips hidden bit1 anchors, rejects a target more than3 units below Hero, honors nonzero authored pvar20 range, and also enforces the original16-unit maximum. Its default cone is45 degrees; released-flight state44 or the MP acquisition-context argument uses85 degrees on both axes (35B638..654). Aim state1/1D or owner25F2 narrows to5 degrees. Candidate ranking includes native target visibility and optional cuboid admission. The actual constants are the floats at35B4FC..35B518.

The retained Vita scanner differs in range/cone policy (agent reports normal70/80 and44 horizontal90); this report does not authorize changing those constants. Main owner paths33B654..660 and379CBC..379D60 invoke the original scanner before the state/input update when gadget11 is built or acquisition context permits it. The existing adapter's policy helper intentionally returns while gadget11 is built/pending because the original retained Hero path should then run its scanner. Verify that native producer is actually running before modifying this guard.

## Runtime status and next decisive observations

User confirms an actual swing but cannot reliably detach and attach the next target. Parent/agent evidence: one sequence entered7→43 while Circle was held for2.5seconds, then44 when Circle ended, later121. Subsequent attempts built11 in state6 without entering43. Rope release is therefore observed at least once; next-anchor acquisition/attachment is not yet verified.

Capture bounded values at Circle release and the subsequent press while in44/6: actual held buttons pad+A0, fresh/history input, E0C0 firemask, slot modeE0D4, builtE0D8, held object/class/callback, readyE0D0, candidate fixed+A50 and valid+A5E, cooldown fixed+206, current attached target and current state timer. Record the native scanner's actual result rather than invoking extra collision rays. Separate three outcomes: release never admitted; release44 occurred but next candidate invalid; candidate valid but input/cooldown/held-controller admission failed. Vita agent owns the exact43/44 lifecycle and scanner diagnostic mapping.

No repair is proposed until those gates identify the failure. Preserve the proved native release, target ranking/LOS, cooldown, rope physics and controller teardown. The tutorial and post-respawn weapon-clock findings are separate, documented in `flux-scope-switch.md`.
