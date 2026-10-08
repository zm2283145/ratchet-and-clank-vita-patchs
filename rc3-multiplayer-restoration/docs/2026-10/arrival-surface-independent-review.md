# Independent review: Nanotech arrival and MP surface/death policy

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

2026-10-08, emulator_compat. Read-only game-source review; no game input, deployment, or health fixture. Result: **no remaining concrete blocker** in the reviewed scope. Native runtime appearance and lifecycle acceptance remain separate.

Reviewed main SHA256 `D9936EC5B7B85CE0C492D884BFF80E90FAEA06E950B409B3267CD3987682B70B`; pickup include `6358D521D2F03B5F4BA937565317C1897B8ABFFD4DE2AEB2B77D0F6D8060CEC1`.

## Nanotech arrival

Independently disassembled PS3 `7683A8..768850`, collection `768D30..769090`, Vita factories `811C759A..811C7978`, and allocator `810B7BFC..810B7D72`. Raw evidence is in `nano-review-ps3-geometry.txt`, `nano-review-ps3-collection.txt`, `nano-review-factories.txt`, and `nano-review-allocator.txt`.

- Native 3B factory `811C759A` takes position/color/angle/texture in r0-r3, blend/lifetime/mode/owner on the stack, and size in s0. Native 3C `811C775E` takes position/velocity/color/lifetime in r0-r3, random byte/mode/rotation/owner on the stack, and size in s0. The implementation matches those ABIs. Both retain genuine owner-follow behavior in MP.
- The four timer layers, camera-relative geometry, color blending, native rounding, texture35/3E choice, occasional 3C pair, and next-update arrival latch match the original trace. Arrival does not heal a second time. Collection duration and attached-particle duration remain independent.
- Found and corrected one ordering issue during review: original `768F80..768FEC` expires the overall collection before servicing any orbs. Final source runs arrival first, decrements overall lifetime, then destroys and returns immediately on expiry. The final-frame test keeps an active orb and verifies it receives no extra timer/trail service.
- Native particle free is not idempotent. Ownership is therefore indexed by the exact pool slot, invalidated after **every** native allocation, and checked against active bitmap/type/mode/owner before retirement. Same-address same-type same-owner reuse does not retain an old claim. Pool/code changes forget stale claims; same-base reset clears active bits and later allocations invalidate reused slots.
- Rejected factory results are freed only when they are the immediately observed fresh allocation and still active. Both inspected factories allocate once and afterward call only leaf rounding, supporting this narrow birth identity. Texture override follows successful claim.
- Main integration observes allocator results before returning to callers, retires exact owner particles before Moby destruction, and retires all before the real unload (including before stale transition-bank cleanup). The existing lobby unload veto remains before retirement. Emission requires allocator, destructor, and unload hooks. Module stop disables/retire effects before removing hooks. There is no generic guarantee that arbitrary unobserved engine reset paths preserve owners; this design depends on the inspected destruction/unload boundaries.

Reran actual-source `test_rc3_nano_arrival.py` and `test_rc3_pickups.py`: PASS. Arrival test SHA256 `8DF185F5A6C0ED9CAF2673E961606745B0D6EF192395A79FA24B6ADA3E3FF7A8`; pickup test `8FB6DBAF60269D1D44803338696CD31AB8531AE83427652F4C579493C344173A`. These execute extracted code with native helper substitutes; they do not establish on-device rendering, audio, or native instruction execution.

## Surface policy and unsupported death126

Read the implementation, `surface56-damage-audit.md`, and the native surface path. `arena_surface_policy_owner` confines both changes to the synchronous, validated, single local MP Hero in running level44, outside vehicle/turret ownership and transitions.

The original PS3 MP surface dispatcher has no campaign material1 damage reaction. The retained Vita `81111ED6` does. On the leased -1 path the native routine resets its usual flags and reaches `81111F68`'s early return, with only the memory-clear helper before that branch. No nested gameplay callback occurs on this path. Restoring material1 immediately afterward preserves the collision classification. Other materials, other owners, SP and non-Hero calls forward unchanged; pause does not suspend validated live-world surface policy.

Normalization accepts only an incoming native state126/restart1 request with exact HP0 and live MP ownership. It requires animation count greater than34 but no channel88, plus valid channel34 group/record. It then selects proven native57 before the unsupported126 constructor. This does not manufacture a death from an arbitrary HP0 observation. Existing native57/category20 animation34 handling, checkpoint suppression, elapsed-time coordinator and fall121 behavior remain in place.

Reran actual-source `test_rc3_surface_policy.py` and expanded `test_rc3_death_respawn.py`: PASS. Tests cover scoped admission/restoration, other materials and hook chaining, rejected resources/owners/nondeath requests, and preserved57/121 coordinator behavior. Native constructor/relocation and actual damage-to-death presentation remain static-proof plus pending runtime acceptance.

Physical user evidence already establishes injury and Nanotech healing at the pad edge. The surface trace now identifies that material1 injury as retained campaign policy rather than proof of authentic MP hostile weapon damage. Do not use a manual damage event or fabricated health value to claim the latter.
