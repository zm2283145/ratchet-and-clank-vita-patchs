# Original multiplayer double jump versus campaign pack movement

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

## Correction to the previous no-pack analysis

The earlier `8114DFEE: 34 D0 -> 34 E0` override was wrong. It skipped the original multiplayer second-jump path, not a pack-only hover path. The old source comment/log claiming that it retained double jump is superseded by this evidence.

Parent reproduced installed135FC with Cross100ms, release380ms, Cross350ms: state0 -> state7/animation7 -> state8/animation13hex -> state0. There was no state14. This is compatible with the erroneous override leaving only the campaign fallback available. It does not demonstrate working multiplayer double jump.

## Exact source correspondence

- PS3 `377988..377AEC` matches Vita `8114DF6A..8114E054`: reject the aerial lock flags, query buffered Cross presses within a bounded window, require the second-jump eligibility byte (`owner+153F` PS3 / fixed+4FF Vita), check native timing/clearance, then enter **state14**. Vita `811BA9FC` reads the input-history ring at controller+E0; this is not simply an unconditional held-Cross test. The original DFEE conditional branch must remain.
- PS3 state14 constructor `37048C..370534` initializes the jump parameters; `370A2C..370A88` chooses **animation16hex, blend3, scaled7 ticks**. Vita retains the matching animation constructor at `8114623C..81146284`. Neither call requires inventing a replacement animation or manually writing jump velocity.
- PS3 shared state constructor explicitly leaves **state8** without a constructor at `36E57C..36E58C`. The corresponding input block ends at `377AF4`, with no counterpart to Vita `8114E05A..8114E0EC`.
- Vita state8 constructor `811441DC..81144262` sets category5 and animation13hex. The extra aerial path `8114E05A..8114E0EC` gates on FDAC[2], input+ A0 held mask, and campaign checks before requesting state8. A matching campaign held-Cross entry exists while falling at `8114CD8C..8114CDD8`. These are the entries suppressed for local multiplayer.
- A third native state8 request at `8114CE6A` belongs to campaign state176 (the dispatch table at `81148B2C` proves this), outside ordinary local arena jumping. It is deliberately unchanged. The adapter is not claimed to remove every possible campaign pack state.

The supporting exact disassembly is saved in `double-jump-disasm.txt`.

## Narrow implementation

Only `rc3_arena_no_pack.inc` changed. The erroneous DFEE injection was removed. New arena-lifetime injections replace whole four-byte MOVW instructions with a short branch plus NOP:

| Entry | Original | Replacement | Destination |
| --- | --- | --- | --- |
| 8114E05A | 4F F6 AC 50 | 49 E0 00 BF | 8114E0F0 |
| 8114CD8C | 4F F6 AC 50 | 26 E0 00 BF | 8114CDDC |

Both original sites and the original DFEE bytes must validate before installation. Partial injection failure releases either installed patch and reports failure once. Both patches are restored by the existing arena release path, including loss/change of the owned Hero. Save/inventory, companion selectors, animation data, native jump timing, jump physics and input buffering are untouched. Existing bounded state diagnostics now also report the requested animation byte.

## Validation and remaining runtime evidence

Strict native `-O2 -Wall -Wextra -Werror -fsyntax-only` compilation passed. Capstone independently decoded both replacement branches to the intended instruction boundaries; both original bytes match the saved Vita ELF. Include SHA256: `901040E9A24750DAC917640D04284560BEF63FA13A091F80FE53AE37F449F893`.

Parent owns builds/deployment. Runtime verification is still pending: a single held first press should not auto-double-jump; release/second press should produce state14 with animation16hex and the visible jump; holding after that should not fall into campaign state8. Check ordinary falling, landing, then Quit/re-entry to establish patch lifetime. No runtime success is claimed by the compile check.

## Installed611E runtime and the late press

Parent runtime now verifies the principal correction: input460 Cross100ms, release380ms, input461 held1600ms produced state0 ->7 at frame1463 ->14/animation16hex at1487 ->0 at1553. Single held input462 for2200ms produced0 ->7 at2535 ->0 at2592, with no state8 or automatic second jump. The same process then returned successfully to Create Game15; full re-entry testing is separate.

The later input463 Cross100ms, release650ms, input464 Cross150ms produced0 ->7 at3615 ->0 at3707 with no second jump. Do not describe650ms as an established original deadline: the exact original eligibility has **no maximum total jump-age cutoff**. It requires elapsed time greater than scaled14. The recent-press search window is `min(max(elapsed-4,2),scaled30)`; this limits how old the buffered press may be, not how late into the jump a new press may occur.

There are additional original descent restrictions. With fixed+46E set, the second jump requires fixed+33C >0.7 and `abs(up-axis velocity) < 5.8 * [818155B8]`. Vita `8114DFFE..8114E04E` implements these; PS3 `377A58..377ABC` is equivalent. `8110C7E4` reads velocity.Z in ordinary orientation, or its transformed up component for alternate gravity. Physics sets+46E when that velocity becomes less than approximately0.001 after its initial delay (`8113EA84..8113EAE6`). Consequently sufficiently fast descent or low clearance can reject a late press even though state7 has not landed yet. The log does not record these predicate values, so the precise rejection in input464 remains unproven. Other guards (+46C/+46F, F499, jump permission+4FF and the input-history result) also remain native and unmodified.

No further source change was made. If the late case needs diagnosis, capture a bounded read-only sample on the new Cross edge containing state, elapsed, +46C/+46E/+46F/+4FF, F499, fixed+33C, up-axis velocity, and native time/velocity scale. This distinguishes intended native restrictions from input timing without relaxing original mechanics.
