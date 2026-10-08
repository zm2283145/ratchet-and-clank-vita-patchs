# Ordinary tower draw boundaries — read-only trace

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

## Proven reusable admission boundary

Vita8117E73A ABI is `int(startMoby, outputRecords, count)` in r0/r1/r2.
It walks 0x100-byte Mobys, stopping at the end or the FF sentinel, culls,
and emits 0x2C-byte records. Each accepted record's +28 is the exact Moby.
Result r0 is record count. Existing canonical `moby_draw_builder_hook`
already forwards this exact function and observes the Hero's admission.
The native authored-array caller8117E9D6 passes countFFFFFFFF, so a diagnostic
must bound inspection by validated returned count/output span, not input count.

Record writes at8117E8C0..E912 prove:

| offset | source |
| --- | --- |
| 00 | class byte08 (bone count) |
| 04 | allocated pose/matrix storage |
| 08 | class18 |
| 0C | Moby44 float |
| 10/14 | Moby58/5C |
| 18 | current animation reaches next frame flag |
| 1C/20 | Moby50/54 |
| 24 | class14 |
| 28 | Moby pointer |

A bounded extension of this existing observer can count exact node89..94
records per call/view/frame and sample model/color/flags. No new draw callback
is needed. Admission count alone is not GPU draw count.

## Retained downstream path

8117E92E/950/982 build records, call810B65C6(records,count), then
8117D3E4(records,count). The worker810EA690 calls the same builder and
810B65C6 separately. 810B65C6 calls810B5C12 once per record and then810325CA;
it is a record processing boundary, not established GPU submission.

8117D3E4 reads each record+28 atD9A2 and its class24 atDC18. It selects
command streams using renderer+598, distance fade and Moby34 flags800/400.
Thus count/view/pass context matters. It then calls8117AF06 for the primary
mesh atDE8C and optionally submeshes atDE28 selected by Moby7C.
Primary versus selected submesh submissions are intentional alternatives;
they must not be classified as accidental duplicates solely by owner Moby.

8117AF06 receives mesh r0, record r1, Moby r2, a flag r3, seven stack words,
and live VFP vectors/scalars q0,d4,d5,s4,s5. This is **not** a safe four-argument
C wrapper target. AF06 stores all those values at entry. It reads class24,
material records, and Moby78 team color atB038; the latter provides an exact
link between the adapter's pulsing value and native mesh shading.

No AF06 hook is implemented. A future observer must preserve the full
register/stack/VFP ABI or observe its enclosing proven two-argument boundary.
The latter can capture bounded command-buffer snapshots but cannot isolate
one mesh's emitted bytes without decoding commands/owner correlation.
Command opcodes and actual GXM depth/alpha state have not yet been mapped;
do not label raw command IDs as depth functions without that next trace.

Recommended staged diagnosis: extend existing admission observer first;
compare exact primary/submesh runtime pointers and Moby7C against original
authored data; only then instrument the material command/GXM boundary if
spatial interleaving persists. All observation must preserve original calls,
use bounded buffers and defer log writes outside render worker execution.
