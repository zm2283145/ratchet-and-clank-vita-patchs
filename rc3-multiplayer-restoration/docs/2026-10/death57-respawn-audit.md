# Ordinary lethal damage: native death57 and respawn

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

2026-10-08. Physical Vita1F3C user observation: the side of the vehicle pad/jump pad genuinely injures the player; Nanotech subsequently heals. At zeroHP the player appears to run while sinking, without death presentation/respawn. No live input, damage fixture, deployment or hardware modification was performed for this audit. The particular environmental damage source and live zeroHP state are unknown.

## Proven source defects

The retained native hit consumer81129104 reaches81108B92, which subtracts/clamps signedHP81A0F700 at81108D08..D24. Hit reaction22 is category7, not final death. The ordinary update811488EC..81148916 observes HP<=0 in idle/run0/2 and requests state57 (0x39). Other specialized death states exist and remain outside this correction.

Vita transition table81141F3E[57] resolves811422BA. Requested state is stored at81141F14 before dispatch; category20 is stored at811422C4 before animation40/blend0 is requested at811422F6..FE with native-scaled12 duration. The exact corresponding PS3 state0x39 branch36E66C enters36E884: category20 at36E894, scaled12 at36E8AC, animation34/blend0 at36E8BC..DC. Existing MP remaps omitted this proven difference. Both channels exist in converted171C: 69 animations,34 group5CC660/record5CC700,40 group615180/record6151E0. Therefore absence of40 is NOT the explanation; its meaning differs. No claim is made that40 was rejected or that its rendered motion has been observed in this failure.

Vita update table81148B2C[57] resolves811494FE; animation completion/timer paths request campaign checkpoint8111252C at8114955C/572. The existing synchronous owned-Hero checkpoint hook already suppresses these calls whenHP<=0, so it needs no new patch or clock write. State121's separate counter cap remains unchanged.

The plugin coordinator accepted only121, including recovery and relocation postconditions. Thus native57 could remain unhandled after its checkpoint request was correctly suppressed. Native permission811324A2 rejects ordinary restart2 from category20 and explicitly accepts restart3. Both death57 andfall121 need the same existing, synchronous one-shot respawn permission.

Original PS3 final death bookkeeping uses **state0x93 (147 decimal)**, not decimal93:3487D4; ctor36E8F4 sets category20 and no animation, retaining the preceding presentation. This change does not claim to restore its network/death-event controller or invoke that absent owner system.

## Narrow correction

Main source only: add native57/category20 recognition with HP<=0 required for damage-death admission; keep121 admission/counter behavior. The existing countdown, Cross requirement, original map, validated authored spawn/floor, relocation and real-contact recovery now accept57 too. No HP0-only forced transition, direct121 reroute, fabricated event, position correction, clock write or new hook was added.

The existing animation hook maps40 to34 only for state57/blend0, RUNNING same cached Hero/live owner, category20 and real zeroHP. It preserves the caller's native duration, and the existing actual-skin descriptor/count/group/record validation runs before the setter. Failure leaves the native setter uncalled. No guessed substitute animation is selected.

The existing one-shot restart3 permission now also accepts native57/category20, only during owned synchronous RELOCATE/state0/restart2 after legitimate health restoration. A retained death state after relocation returns to DEATH_WAIT andHP0; unsupported placement does not claim recovery. Match reset still uses the existing coordinator cleanup; no additional persistent field was added.

## Verification and remaining acceptance

- Native full translation-unit -O2/-Wall/-Wextra/-Werror syntax PASS.
- tools/test_rc3_death_respawn.py PASS: actual helpers, coordinator, animation hook and transition hook run in isolated x86 mock memory. Tests cover121/counter preservation;57HP0/category20 only; living/other-state/wrong-owner/transition rejection; countdown/Cross/modal/cancellation; contact recovery; missing animation count/group/slot/record; foreign/living animation exclusion; narrowly scoped restart3. These are adapter tests, not a game injury or physics test.
- ELF table/opcode ordering and offline171C descriptor/record checks PASS; details in death57-source-proof.json.
- Independent vita_hud_review and ps3_hud_reference source reviews found no concrete blocker. Both verified original constructor ordering and channel difference.

Required runtime evidence remains a genuine repeat of the user's pad injury, native zeroHP state/category capture, correct death presentation, countdown/Cross, supported respawn and weapon reconstruction; then repeat genuine fall121 and Quit/reentry. The source fixes are proven, but they do not establish the exact live state that caused the report or close all damage/death variants. Environmental injury provenance and other death states remain open.

Main SHA256 B1BF84593266B0F4931A5D1FD61AD34A89CF95CCE116F50ECD4CC873151F23AE.

Test SHA256 72676862A619CEAE288EAB1897D8B2C0A3F0DF5E491B95D09118468E7574BDB4.
