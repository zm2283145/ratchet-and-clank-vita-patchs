# Circle fallback after native Swingshot acquisition

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

2026-10-08. Authorized source change only; no emulator input, deployment, or change to the frozen surface/Nanotech candidate.

## Proven ordering conflict

`general_game_update_hook` previously ran `poll_arena_weapon_diagnostic`, including the firearm stream service and raw Circle edge, before `arena_traversal_before` and the native Hero frame. Circle could therefore queue `arena_weapon_restore_firearm` before that frame's native LOS scan acquired a Swingshot target. The resulting nonzero request made `arena_traversal_weapon_stage` return, pre-empting the same-frame acquisition. The previous-frame `F497`/target cache is insufficient to arbitrate an approaching target.

Original PS3 acquisition (`379CBC..379D60`, also `33B654..33B6AC`) calls the original scanner before publishing automatic intent. The slot selector (`3506B0..3506F4`) then saves the current held gadget and requests11. Retained Vita `8111349C..811134E4` has the same saved-value/automatic request sequence. Native `81113314..81113338` preserves existing automatic intent under F498 when built gadget is9; its other firearm path clears that intent. Therefore the fallback helper's unconditional F498 rejection was too broad for a valid existing wrench acquisition. The traversal owner applies only that built9 exception, without broadening target cone/range/LOS or removing the separate acquisition producer's guards.

Flux is already a supported firearm selection and never enters this raw Circle fallback. This change cannot by itself explain or claim to fix every reported Flux-origin acquisition failure. Existing bounded selector/resource diagnostics remain necessary.

## Scoped implementation

- A zero-initialized `ArenaCircleFallback` lives on the enclosing view0 frame's stack. Poll still owns its previous input history, Square, loadout, diagnostics and stream-service order. A qualifying Circle edge captures only local intent; it does not queue a firearm, invoke a scanner, read input history again, or mutate a native selector field.
- After the exact native Hero call and node owner cleanup, while Hero-frame ownership is still active and before traversal availability is restored, the intent is consumed once. Code/data base, authored span, Hero identity and Hero invocation counter must still match. Live scene/ordinary camera ownership, UI, mounts, HP/death/category, respawn and input quarantine are rechecked.
- Raw held Square/Select prevent capture. Current native held/pressed Square cancels resolution. An existing weapon transaction, supported firearm selection, or pending manual equipment request also wins. The manual request uses a read-only traversal accessor independent of target availability.
- The current native acquisition decision, or already built/requested11, then vetoes fallback through the existing guarded helper. Mere target proximity is insufficient. Otherwise the same `arena_weapon_restore_firearm` request is queued after Hero processing. It reaches the next frame's stream service exactly as the prior pre-Hero queue did, preserving ordinary no-target wrench-to-firearm scheduling. A frame with no native Hero invocation simply discards the stack-local intent.

Main source at first review: `2E083103306D2B5B6E1398277FF2A1E970431BC4A43CC52F8FA840EE9482724A`, based on frozen integrated `D9936EC5B7B85CE0C492D884BFF80E90FAEA06E950B409B3267CD3987682B70B`. Traversal/equipment changes belong to the other agent and need their own final hash.

## Validation and limits

`tools/test_rc3_circle_fallback.py` (`4A89598287009AE33DCF6C0AEAF0B577A4883499E03598A7D0D4C834AF3E53AB`) extracts the actual owner/capture/resolution functions. PASS: same-frame fresh target wins; stale previous target cleared this frame does not block; no-target request is issued once; generation/span/Hero/frame, UI, mounts, death, respawn, manual selection, Square and transaction cancellations; firearm-origin exclusion. Structural assertions verify real call order and absence of extra scanner/input-history calls. Native `-DRC3_LOBBY_TEST -O2 -Wall -Wextra -Werror -fsyntax-only` also PASS.

The focused test substitutes native acquisition and existing request helpers; it does not run ARM physics, native raycasts, firing, or streaming. Native selector execution and actual wrench/Flux/N60 approach behavior remain runtime acceptance work. No game-health fixture or synthetic attack was used.

Independent review by ps3_hud_reference: PASS for main2E083103. Reviewer confirmed frame-local lifetime, guard/cancellation scope, native acquisition precedence, unchanged next-frame firearm service, and retained refill/Square behavior; independently reran the focused suite and strict native syntax check successfully. Main ownership released to parent after this review.
