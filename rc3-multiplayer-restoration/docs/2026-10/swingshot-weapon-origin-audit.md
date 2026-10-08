# Physical Swingshot weapon-origin report: bounded read-only checkpoint

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

2026-10-08. User says physical1F3C acquires from N60 but not Flux or wrench. Parent verified hardware1F3C traversal source matches emulator8228/B0F7 before the separately reviewed pause change. Pre-resource hardware logs cannot establish this post-resource failure. No new game-source changes, device access, deployment or test input for this audit.

## Existing intended paths

arena_traversal_gadget_valid allows0/11, readywrench9, and both resident supported firearms47/111. Held admission explicitly accepts functionalwrench0047 or arena_native_gun_held(), which recognizes Flux0C04 with its native callback and resident stream. The null-primary-wrench renderer fix hides only ordinary mesh submission; the traversal admission needs a descriptor pointer, not a nonnull primary mesh, so that hotfix alone is not a direct selection exclusion. Do not remove those identity/resource guards.

B0F7 correctly fixed a proven Flux-origin reason2 case: stale savedF4E0=47 after the shared stream became111. Native811134A8..E4 overwrites the saved gadget with currentlybuilt before requesting11. Current adaptation substitutes built for validation only on exact automatic, liveheld, mode2, built!=0/11, pending!=11, F498==0 path. This earlier patch is already in hardware; claiming it is absent would be incorrect.

## Source-proven remaining conditional mismatch (not yet the physical cause)

The comment/condition assumes F498 always clears F497 before native acquisition. Native81113306..38 is more specific: with F498 nonzero it reads built at8111331C; built==9 branches directly to81113338 and skips F497clear81113322..2A. Therefore a validated automatic wrench path with built9/F4981 can still reach the later acquisition overwrite of F4E0. Current B0F7 substitution refuses that path, and can reject an evicted saved firearm that native would never consume before overwriting it.

Narrow potential correction, only after a reproducing snapshot or focused selector-path test: allow the saved-value substitution when F498==0 OR built==9, retaining every other existing condition. Do not globally allow an evicted saved firearm. Other native early-return conditions F49D/F496/F779 and input precedence must still be checked before claiming the overwrite is guaranteed. No correction was applied during this read-only assignment.

## Wrench input scheduling conflict

poll_arena_weapon_diagnostic runs before arena_traversal_before/current nativeHero frame. On a new Circle with wrenchselected, it may queue arena_weapon_restore_firearm unless the previous frame already supplied F497+valid ownedtarget. The current-frame MP scan has not run yet. That firearm request/stream stage then blocks arena_traversal_weapon_stage until complete. This is a concrete competing-owner ordering window and can miss a short airborne acquisition opportunity; it is not yet proved as the user hardware failure. Flux is already a supported selection and normally avoids this fallback, so it does not explain every reported case by itself.

Do not suppress Circle fallback merely because an orb is nearby. Any arbitration correction should consume a current-frame native LOS-valid acquisition decision, preserve explicit wheel/firearm selection and Square, and keep existing transaction ownership. A main-callpoint change needs parent coordination.

## Exact next diagnostic

Capture a fresh post-resource run, preferably newmatch before bounded logs are exhausted, with the same reachable target and three ordinary-control attempts originating47/111/9. Existing logs should classify: beforeguard/resource rejection; validtarget/F497 absent; reason2 rejected selection; reason3 secondary-slot/matrix rejection; mode3teardown/0construction/11selection; or built11 action rejection. Keep hardware/emulator identities distinct.

For silent earlyweaponstage failures, next bounded snapshot should include built/pending/mode, arena_weapon_request/stage, current/selected/saved/forced/nextSlot/deferred values (E0D8/F4C4/E0D4, CE88/F4E0/F4A8/F4AC/F518), F497/F498/F49D/F496/F779/F4FC, heldslot0 three pointers/class/callback, inputA0/A4 (Square), camera/view/state/category, resident47/111 and readywrench. Capture it after the current native scan/before selector, without calling input-history again or writing intent. Existing reason2report already supplies most selection/residency fields but does not show silent transaction/held-object returns.

Native acquisition while aiming/scoped uses the tighter original cone; release timing/cooldown are also retained. Do not broaden cone/range or fake targets to produce a pass. Source findings above are not a fresh hardware runtime diagnosis.

## Implemented bounded correction after full selector trace

2026-10-08 follow-up authorization supersedes the earlier read-only/no-correction status above. Canonical traversal now allows the saved-value preflight substitution when `F498==0 || built==9`, retaining automatic intent, live held object, mode2, nonzero/non11 built and non11 pending conditions. This changes only the value validated locally; it does not write F4E0 or any native selector state. Other resource/ownership/selection checks remain intact.

Full slot0 path: F498+active wrench skips the F497 clear at81113320. The F474==B0 branch may clear forced selection F4A8; the optional forced22 cleanup is already excluded by the existing gadget preflight. F49D at81113388..B6 and F779 at811133BA..EA each return immediately for built9, regardless of F496, without reading saved F4E0. If neither blocks, the Square/F496 branch skips its ordinary firearm-to-wrench replacement at81113438..3C because built is already9. F497 remains valid and811134D6 overwrites saved with9 before return consumption81113858. Our outer Square A0/A4 exclusion still returns before the native selector. Early native returns do not consume the invalid old saved value; they need not fabricate a successful acquisition.

The existing capped/deduplicated reason2 line now also reads F49D/F496/F779 and weapon_request/stage. Addresses are native bytes81A0F49D,81A0F496,81A0F779. Its original48-report limit and key are unchanged. Request/stage normally readzero here because the earlier transaction gate returns; this extension does not diagnose that silent early return by itself.

Validation: `tools/test_rc3_traversal_selection.py` extracts the actual canonical saved preflight, remaining gadget checks and Square exclusion, compiles them as x86 C and exercises evicted47/resident111/wrench9, both F498 values, F49D/F496/F779 combinations, both Square inputs, missing readiness, unsupported residency and all retained prediction/selection constraints. It verifies no native saved writes. Separate exact retained-instruction assertions anchor the native early-return/overwrite/read ordering. The test does not execute the ARM selector or establish in-game behavior. Test PASS, strict native -Wall -Wextra -Werror syntax PASS, scoped whitespace PASS.

Source SHA256: `3F74AD9A9CE62F2DE90596093B37EEDB1AFA81F1A34A8C54979DF8020383A53C`.
Test SHA256: `9FA5D47EAB6E29009C372BB00346DF517FAC9D9ED5227EF1332FCFFEDF89D107`.
No emulator/hardware installation or game input. Prior frozen pause candidate is not modified. This is not a claim that every reported Flux/wrench failure is fixed; Circle fallback scheduling remains the next separate diagnostic.

Root independently reviewed the bounded source diff and selector-path evidence,
then reran the actual-source selection suite: PASS. The combined traversal also
passes the magnetic-pause regression suite. Runtime verification remains open.
