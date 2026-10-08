# Nanotech attached-particle lifetime and implementation contract

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

2026-10-08. Offline ELF/source analysis and actual-source mock tests. No emulator, hardware, installed plugin or assets changed by this task. The arrival geometry authority is `nanotech-arrival-native.md`; this note closes allocation identity and describes required main integration. The pickup include now contains a draft implementation, disabled until its lifetime hooks are enabled by main.

## Result and limits

Retained native3B and3C particles can implement the original attached arrival effects. Their ordinary updates still own motion, rendering and expiry. The plugin must track **allocation ownership**, rather than save particle pointers and free matching types later. The native pool reuses identical addresses and contains no observed generation field.

The implementation invalidates a private slot entry after **every** native allocation and claims only successful arrival-factory returns. Cleanup additionally checks current pool identity, native allocation bit, active-count/high-index bounds, type, mode and owner. An expired particle cannot pass the bit check; a replacement allocation cannot retain the private entry even when all its native fields are identical. A same-address pool reset clears native bits; replacement allocations clear the corresponding private entries. No native layout bytes are repurposed.

Retire attached particles before their exact Hero is destroyed, before destructive unload, and before removing the tracking hooks. These cleanup checks do not dereference the Hero. Do not retire them merely when the Nanotech child expires: the original pair belongs to Hero and may outlive that child. Original collection permits a still-existing dead Hero; no new HP test is introduced.

This establishes a concrete implementation contract for the known native allocation/reset/destruction paths. It is not runtime proof of loaded texture appearance, concurrent hook execution, Quit/reentry or module unload. Hook installation success and serialized native pool access are required; the native allocator itself has unsynchronized shared bitmap/count writes. Main must not enable the effect without all ownership callouts.

## Native allocator/free evidence

| Address | Contract |
|---|---|
|810B7BFC|Native allocator, type inr0; returns slot or0. Incomingr1 is not consumed before being overwritten.|
|810B7CDE|Single-type wrapper setsr1=0 then calls810B7BFC. Both arrival factories call this wrapper.|
|810B7CE8|Native free, one pointer inr0. Not idempotent: decrements active count unconditionally.|
|81BAE140|Pool base.4096slots, each0x40bytes.|
|81BAE144|Next-free index.|
|81BAE148|Highest active index,−1 for empty pool.|
|81BAE14C|Active count.|
|81BAE180|512-byte allocation bitmap. Bit(index&7) in byte(index>>3).|

810B7C20..46 increments count and sets the allocated bit.810B7CB4..CD4 clears all0x40bytes, writes type byte0 and returns the pointer.810B7CE8..D94 clears the allocation bit, decrements count, marks byte1=80, and updates the high/next indices. Therefore a pointer+type+owner comparison alone is insufficient.

Both factory bodies perform exactly one allocation; their only further call is81022CBE, a leaf float-to-integer rounding helper. They do not free or allocate a second particle between allocation and return:

-3B811C759A: allocation811C75C8; mode30/owner34; return811C76A2.
-3C811C775E: allocation811C779E; owner2C/mode3C; return811C78A4.

The full allocator must be observed, not merely810B7CDE: another direct call exists at811BE126. Capturing the returned slot in the full allocator hook invalidates ownership before any caller can initialize/reuse it.

The observer also records the most recent fresh allocation. `arena_nano_particle_claim` is called immediately after an arrival factory: if the expected type/mode/owner contract fails, but the returned pointer is that exact observed fresh allocation and still passes the current pool/bitmap check, it is retired immediately. This is not a cached-pointer cleanup path. No3E texture override occurs after a failed claim. The tests inject a malformed fresh mode to exercise this rejection. Factory return validation depends on serialized native pool access, as does the original allocator itself.

## Reset and owner evidence

Native pool reset appears at8116BD68..BDA0 inside8116A7A8 and at811E95AC..95F0 inside811E8CEC. Both install a pool base, set next-free/count to0, highest to−1, and clear the512-byte bitmap. The second initializer explicitly clears native Hero pointer81A0F470 at811E8D42 **before** resetting the pool. Thus this research does not claim a universal “particles are always reset before Hero” ordering.

Native MobyDestroy81178AAC has ordinary `void(uintptr_t moby)` ABI. It marks authored objectsFD at81178ABE..C0 or dynamic objectsFE at81178AC6..CA before releasing dynamic pvar/attachments. A pre-hook can retire particles belonging to the exact tracked owner before any of these changes. The existing native death/respawn path normally reuses Hero; no particle removal solely because HP reaches0 is needed.

The existing `state39_unload_hook` wraps811EA086 (`LEVEL_UNLOAD_OFFSET`). Its lobby-specific veto must retain its early return. Add particle retirement immediately before forwarding the real unload, after that veto. `common_level_loader_hook` already reaches `arena_pickups_release`, but an earlier unload callout avoids relying on that later cleanup alone. Native811EA21C calls8116C5AE, which merely requests state8 through81101048; it is **not itself a proven memory-free instruction**.

## Required main integration

The helpers below are defined in the pickup include. Main owns prototypes, hook UIDs/references and installation/removal. No main edits were made by this task.

```c
static void arena_nano_particles_allocated(uintptr_t result);
static void arena_nano_particles_before_destroy(uintptr_t moby);
static void arena_nano_particles_release(void);
static void arena_nano_particles_enable(int ready);
```

1. Hook810B7BFC, preserving the original return and arguments. A conservative wrapper typedef is `uintptr_t (*)(unsigned int type,unsigned int unused)`, forwarding both input registers unchanged. After original returns, call `arena_nano_particles_allocated(result)` for **all** types and callers, including non-arrival allocations and0 returns. Never gate observation by current arena/HP/phase.
2. Hook81178AAC with `void (*)(uintptr_t)`. Call `arena_nano_particles_before_destroy(moby)` before original. The helper matches only owned particle owner pointers; unrelated Mobys are forwarded unchanged.
3. In existing811EA086 unload hook, call `arena_nano_particles_release()` before forwarding the real unload. Do not insert it before the level39 veto.
4. Enable only if allocator UID, MobyDestroy UID, and existing unload UID all succeeded: `arena_nano_particles_enable(ready)`. A partial installation leaves arrival disabled; normal orbit/healing remains available.
5. Before removing any required hook at module stop, call `arena_nano_particles_enable(0)`. This retires exact live handles before disabling. `arena_pickups_release()` also retires them and clears the ledger; it does not disable successfully installed hooks, so later matches remain supported.

Prologue bytes from the current ELF:

| Entry | First16bytes | Relocation |
|---|---|---|
|810B7BFC|`2DE9F04381B04EF244140090C8F2BA14`|push.w(4),subsp(2),movw(4): first10bytes contain noPC-relative operand/branch. Preserve whole instructions.|
|81178AAC|`70B54FF2A421C8F2B8110968041C8C42`|push(2),movw(4),movt(4): first10bytes contain noPC-relative operand/branch.|
|811EA086|`70B582B043F68020C8F2B5105FF0FF31`|Existing hook; no replacement required.|

The allocator's split movw/movt constant is ordinary register state and must remain intact through a trampoline. An emulator fallback must validate exact expected bytes as existing adapters do. Failed hook installation must not be bypassed by setting readiness anyway.

## Arrival implementation changes

`arena_nano_arrival_frame` ports PS37683A8 and optional768DD4..F68 using exact retained hard-float factory signatures. It validates logical35 and3E descriptor pointers plus the actual native type3B/3C callback registrations. Type3B allocations get the original3E descriptor-byte override; type3C retains35. No substitute art is introduced.

The original native0x80pvar owns four signed timers44..4A and angles50..5C, initialized by8150D828..86C. The helper consumes those fields, adjusts childXYZ to `owner−.75velocity`, and sets original childFC. The pair uses the existing818155B8 seconds delta used by other verified native adapters, rather than818155B4 timing scale; it keeps literal60-tick lifetime.

The collect function now runs singleton maintenance, already-latched arrival, then the overall timer/orbs. The first orb expiry sets the latch only while the shared singleton exists, and never emits in that same update. Immediate full healing is unchanged. Collection remains300.5scaled ticks. Arrival emission is inert before root enables the lifetime contract.

Independent review identified one touched ordering detail: original768F80..FEC bypasses all per-orb service when the overall timer expires. The helper now destroys/returns immediately after that decrement, while still running arrival first. A focused final-frame test leaves an active orb and verifies no final trail/timer/latch update occurs.

Axis sign was rechecked directly:768410/41C/424 subtract childXYZ from cameraXYZ. Constants768380=−0.3 and768384=+0.1 mean both initial offset and subsequent step point away from the camera. Alpha uses original signed`srawi24` at76868C. Conversion995D48 adds/subtracts a small epsilon before truncation, so implementation calls its exact retained equivalent81022CBE for both alpha and angle; the earlier report's plain`trunc` pseudocode is an approximation, not the final implementation.

## Verification and pending acceptance

`tools/test_rc3_nano_arrival.py` compiles and executes extracted actual C helpers with native ABI stubs in an isolated x86 process. PASS covers:

-disabled hooks/missing resources reject emission;
-original four layer positions, angles, size progression, white overlay and3E override;
-optional paired colors, velocity and literal60 lifetime;
-early48.5boundary, expiring timers and zero camera vector;
-allocation exhaustion without corrupt writes;
-exact owner destruction, unrelated owner and repeated cleanup;
-expired allocation, identical pointer/type/owner reuse, same-base reset with and without reallocation, changed pool and changed native owner;
-singleton-dependent latch, next-update emission, maintenance order and separate collection expiry.

Strict native full-TU `-O2 -Wall -Wextra -Werror -fsyntax-only` passed. Independent review requested before integration/deployment. Parent subsequently authorized adapting existing `test_rc3_pickups.py`: it now has an inert arrival-helper stub, seeds the singleton for its positive latch case, expects maintenance on the final collection update (`frames`, previously`frames−1`), and asserts the final timer check precedes the orb loop. The existing suite also passes. The new focused test executes actual arrival code; its coverage is not replaced by the old suite's stub.

Review snapshot hashes:

-pickup include:6358D521D2F03B5F4BA937565317C1897B8ABFFD4DE2AEB2B77D0F6D8060CEC1
-new test:8DF185F5A6C0ED9CAF2673E961606745B0D6EF192395A79FA24B6ADA3E3FF7A8
-existing pickup test:8FB6DBAF60269D1D44803338696CD31AB8531AE83427652F4C579493C344173A

Runtime still needed: genuinely injured collection with all original arrival layers, movement following, optional follow pair, actual loaded35/3E appearance, death/respawn during the effect, Quit/reentry while effects are live, and exact retirement before hook removal. No healing or visual runtime success is claimed for this new draft.
