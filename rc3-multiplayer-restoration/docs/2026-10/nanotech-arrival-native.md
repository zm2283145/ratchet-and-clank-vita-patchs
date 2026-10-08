# Nanotech arrival: original geometry and retained native factories

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

Implementation follow-up: `nanotech-particle-lifetime.md` now specifies exact allocation ownership and the draft in the pickup include. The earlier deferred status below describes the initial research checkpoint. Main hook integration, independent review and runtime acceptance remain separate gates. Final implementation uses native81022CBE for the epsilon-adjusted alpha/angle conversion; plain `trunc` below abbreviates that original helper.

2026-10-08. Read-only analysis against the current COPILOT_HANDOFF.md, current pickup include, Copilot pickup-lifecycle-report.md / pickup-implementation-result.md, PS3 RC3_PPU.elf and Vita rc3.self.elf. No game source, assets, installed plugin, or runtime was changed for this report. Emulator8228/hardware1F3C remain the handoff checkpoints; concurrent timing/test work belongs to vita_hud_review.

## Result

The original arrival is implementable with retained native particle factories. It is **not one burst on every arriving orb**. The first eligible orb expiry latches an arrival flag. On the following update the original emits four timed pairs of attached sprites; during the early part of those timers it sometimes emits an additional pair of moving attached particles. Both native factories accept the genuine Hero Moby in multiplayer. No fabricated PS3 owner, new Moby model, generic replacement texture, or global MP toggle is needed.

The two unverified runtime prerequisites are the loaded logical particle textures35/3E and acceptance under actual injured collection. The original emission geometry/ABI/constants are established below. Teardown must preserve native particle ownership and prove the Hero outlives attached particles or retire exact owned handles before destroying it; blindly freeing cached reused particle addresses is unsafe.

## Exact original ordering and eligibility

PS3 state3 is768C70:

1. pvar4C collecting owner must exist. 768CE0..E4 otherwise returns. There is no HP/dead-state test in this function.
2. 768CE8..D34 calls23AA20(owner+A0,48.0,NULL). This is the MP **player-distance** wrapper: 23AA84 resolves each player owner, requires owner2624, then23AAB0..AE0 compares distance² to that owner's+A0. It is not a camera-frustum test. Passing the collecting owner's own position normally succeeds with distance0 for the live local player. Do not introduce a camera-frustum pause in a local adaptation on the basis of this call.
3. If shared Nanotech singleton1518340 equals this child,768D38..48 calls768A58 (Vita8150D498).
4. If pvar42 was already nonzero at update entry, run arrival geometry7683A8 and its optional particle pair.
5. Only then service pvar40 collection lifetime through993594; on expiry clean up. Only if still alive, service the four moving orbs.
6. Per-orb timer expiry769044..84: if pvar42 is zero and the shared singleton1518340 is **nonzero**, set pvar42=1, then delete that orb and clear its pvar30+i*4 cell. The singleton need not equal this child. The effect therefore starts on the next update, and there is only one latch. An unconditional plugin `arrived=1` misses the singleton condition.

Preserve the already-proven immediate full heal after successful collection initialization. The arrival effect does not grant health a second time. Preserve the collection300.5*scale lifetime independently of the last orb.

## Genuine owner mapping

PS3 player constructor33A454..460 installs vtableB1DCC0. Vtable+10 contains descriptorBDFC90 whose code isA85624:

```text
A85624 lwz r3,0x2618(r3)
A85628 blr
```

Thus768738/7687CC and768ED4/768F44 obtain the actual player's Moby. For the local Vita adaptation use the already validated `n->hero`, not an invented PS3 owner structure. Vita factories explicitly retain/follow that Moby when MP is set.

## Four-layer geometry7683A8

Retained Vita state0 already initializes the original fields at8150D828..86C:

* pvar44,46,48,4A: signed16 timers initialized to `trunc(90.5*scale)`.
* pvar50,54,58,5C: float angles initialized from native random integer(255).
* pvar42 cleared at8150D81A.

The stripped arrival update does not consume these fields. They fit inside the native0x80 pvar. Private copies are also possible, but initialize from these native fields rather than inventing a new schedule. Original7683A8 decrements each timer with993594 (Vita810210B0): zero returns1, newly expired returns2, still active returns0. Only return0 emits.

The caller first sets child position to `ownerPosition - 0.75*ownerVelocity` at768D58..DC and childFC=0x3F060A92 (0.5235987901687622). This position is the same target computed by the current `arena_nano_target` helper. Obtain the view position from the ordinary camera position, Vita819D4F60: native811B1A84..C8 establishes that mapping against the equivalent PS3 globalD6B580.

Let `d=normalize(cameraPosition-childPosition)`, zero if length0. Initial layer point is `childPosition - 0.3*d`; step is `-0.1*d` (the original normalizes the negative0.3 vector to length0.1). Let `baseZ` be the initial point's Z. Constants extracted directly from PS3 ELF:

| i | angle increment (AFDCB4) | size multiplier (AFDCC4) | Z offset (AFDCD4) |
|---|---:|---:|---:|
|0|-2.0|4.0|-0.25|
|1|-4.25|5.0|-0.10000000149|
|2|1.25|3.0|0.15000000596|
|3|3.5|6.0|0.30000001192|

For each active timer after decrement:

```c
eligible |= remaining > trunc(48.5f * scale);
angle += angleStep[i];
if (angle >= 255.0f) angle -= 255.0f;
else if (angle <= 0.0f) angle += 255.0f;

int shadePeriod = trunc(255.5f * scale);
float blend = abs(0.5f - float(shadePeriod-remaining)/shadePeriod);
uint32_t color = nativeColorBlend(0x407F2020,0x107F2020,blend);
float progress = 1.0f-float(remaining)/trunc(90.5f*scale);
int alpha = trunc(float((int32_t)color >> 24)*(1.0f-progress));
color = (color&0x00FFFFFF) | (alpha<<24);
point.z = baseZ+zOffset[i];
float size = sizeMultiplier[i]*progress;
emitType3B(point,color,uint8_t(trunc(angle)),0x35,0,2,1,hero,size);
emitType3B(point,(alpha<<24)|0x00FFFFFF,uint8_t(trunc(angle)),0x35,0,2,1,hero,size*0.7f);
// After EACH successful nonzero allocation, replace particle byte2 with
// the first byte of logical texture3E's descriptor, as PS3768778/768810 do.
point.xyz += step;
```

`point.z` resets from baseZ for each emitted layer; X/Y advance by step only when that layer is active. Expired layers skip the increments. Native color blend is Vita81022CF4, previously used by nodes. Original7685BC..5FC contains VMX scalar loads/halfword unpack followed by signed `timer > trunc(48.5*scale)`; this is the optional pair eligibility, not an allocation-success test. Geometry continues after eligibility becomes false, until the four90.5-scale timers expire.

## Type3B factory and resource contract

PS3259F10 maps structurally to Vita811C759A, update811C76AE. Thumb call addresses add1.

```c
typedef uintptr_t (*NanoLayerFn)(const float *position,
    uint32_t color, int angleByte, int logicalTexture,
    int blendFlag, int lifetime, int mode, uintptr_t ownerMoby, float size);
// r0 position, r1 color, r2 angle, r3 logicalTexture;
// stack0 blendFlag, +4 lifetime, +8 mode, +C owner; s0 size.
```

Call exactly `(point,color,angle,0x35,0,2,1,hero,size)`. Native factory allocates particle type3B using810B7CDE, stores mode30/owner34 and relative position20..2C, and native MP update811C770A..7746 adds current Hero position. No native pvar or Hero writes are needed. It emits existing sprite draw state48 and size-scaled native fields. Native scheduler registration811BBA58..60 installs811C76AF for type3B.

Logical table is81BAE9DC, equivalent to PS3F4435C. Factory reads table[35]; the original arrival overrides particle byte2 from table[3E] (PS3+F8). Validate **both** table entries and descriptor bytes before calling the factory, even though35 is immediately replaced. Do not substitute an atlas widget ID or image. Loaded descriptors/appearance remain runtime checks; no missing PSARC resource has been demonstrated.

## Occasional attached pair after geometry

768DD4..DEC requires geometry's eligibility result and `nativeRandomInt(5)==0`. It then builds:

```c
viewAxis = cameraPosition-childPosition;
v = ownerVelocity * nativeRandomFloat(deltaTime, 2.0f*deltaTime);
v = nativeRotate(v, viewAxis, nativeRandomAngle());
emitType3C(childPosition,v,0x50804040,60,randomInt(255),1,64,hero,0.4f);
emitType3C(childPosition,v,0x407F7F7F,60,randomInt(255),1,64,hero,0.2f);
```

Each color gets its own random byte; both use the same velocity and point. Original calls11C450 (uniform unsigned float range), not11C4D0 (random signed magnitude). Mappings proven by matching native operations:

| PS3 | Vita | ABI/meaning |
|---|---|---|
|11C3A0|810D4B34|int(int upperExclusive)|
|11C450|810D4B62|float(float low,float high), s0/s1|
|11C560|810D4BEA|float(void), random angle[-pi,pi)|
|995620|81022658|void(out,in,axis,float angle)|
|995DAC|81022CF4|uint32_t(color0,color1,float t)|

Scale is originalC1DE68→Vita818155B4; deltaTime originalC1DE6C→Vita818155B8 should be confirmed alongside the existing native timing-global map before wiring the pair (the current code uses scale elsewhere; do not substitute scale for deltaTime).

Factory PS325A1E0→Vita811C775E, update811C78B0:

```c
typedef uintptr_t (*NanoFollowFn)(const float *position,const float *velocity,
    uint32_t color,int lifetime,int randomByte,int mode,int rotation,
    uintptr_t ownerMoby,float size);
// r0/r1/r2/r3 first four; stack0 randomByte,+4 mode,+8 rotation,+C owner;
// s0 size. Call lifetime60,mode1,rotation64.
```

Factory stores owner2C, mode3C, native relative offset30..38 and velocity20..28. It resolves logical35 at811C7894; no3E override for this pair. Update811C790A..7966 follows the actual Hero in MP. Registration811BBA64..6C installs811C78B1 for type3C. Lifetime60 is literal native ticks, **not multiplied by scale in this caller**. Type3B lifetime2 is likewise literal.

## Integration and validation boundaries

Insert one arrival service before the current collection timer decrement/orb loop, gated by the arrival latch that existed at frame entry. Keep original singleton maintenance first. On orb expiry, latch only if the real singleton exists; no immediate per-orb burst. Native initial timers44..4A/angles50..5C can remain in their genuine pvar fields. Keep player position/velocity finite guards, class1AF3/child-parent/pvar identity, same scene/Moby generation and same Hero.

The particle pool is finite: allocator810B7BFC..CD4 uses4096 slots of0x40 bytes, base81BAE140 and active bitset81BAE180. Allocation failure returns0. Free810B7CE8 updates allocator counts/bitmap and marks byte1=80; do not call it on an expired/reused handle. Native update callbacks already expire both types. Their owner fields remain raw pointers without validity checks. Do not tie their lifetime to the Nanotech child: their owner is Hero, and the pair can survive collection-child expiry. The standard loader initializes the particle pool at8116BD68 onward; safe scene-reset ordering or exact handle retirement must be verified for plugin-driven Hero destruction/module teardown before integrating attached effects. A tracking solution needs allocator generation identity, not merely a pointer/class comparison.

Tests should exercise the actual arrival helper with fixed random/particle stubs: no arrival at collect start; first eligible expiry latches but emits only next update; no singleton means no latch; timer decrement before shape calculation; four original angle/height/size values; near-zero view vector; two2-tick layers per active timer;3E override only on nonnull allocations; early48.5 eligibility boundary; no extra pair when randomInt5 is nonzero; independent random255 calls; literal60 pair lifetime; owner is Hero; allocation exhaustion is harmless; no second health grant; scene teardown cannot retain dangling Hero pointers.

The user now reports genuine injured Nanotech collection/healing on physical Vita1F3C after damage near a vehicle/launchpad. That establishes the existing health-grant path on that older plugin; it does not establish the new timing patch, sounds, or missing arrival art. Remaining runtime acceptance is four native orbs converging, subsequent layered arrival art plus occasional follow particles, movement following, death/respawn and Quit/reentry while effects are live. Current full-health orb persistence and Flux pickup acceptance do not prove these new effects.
