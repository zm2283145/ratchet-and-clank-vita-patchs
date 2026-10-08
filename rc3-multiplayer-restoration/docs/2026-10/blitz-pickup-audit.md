# Blitz world pickup: resource closure and safe integration boundary

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

Read-only2026-10-08. Parent owns runtime5F8B; emulator_compat owns authentic Blitz controller research. No source edits, build, deployment, device access or game input. Fresh authored-data/resource evidence: `blitz-pickup-resources.json`. Current source already supports Flux/Nanotech; historical reports saying only health is implemented are obsolete.

## Fresh exact resources and authored placements

Current D1-candidate engine SHA0327CC1A4A841F1C8FBEB6842CE76EFA7223751E944A68F61B0320F53442E7B6 contains real1087 at model index52/header006D99F0: 3 animations with relative offsets480/B40/BD0; animation1 is the original cosmetic pickup channel. Six sound descriptors start at header+D0. Mesh has2 texture records,312 ordinary vertices,0 metal vertices. The model is already resident level art; an asset graft is not the presently identified blocker. Static bytes do not establish visible drawing or audible playback.

Crate1ABD maps original MP weapon2, pickup/held class1087, base capacity40. Current resident Flux pickup1096 is a different model/index59/header6DD190 and its native held equivalent is gadget111/class0C04. Do not use1096,111 or campaign39/1863 Shock Blaster as Blitz. The older closure report's entry51/header6D6890 describes an earlier engine snapshot, not this one.

Four original Blitz crates are130,131,132,133 (not132..135); pvar indices131..134, size90hex. All have original authored+70=30 seconds and+84=1. Coordinates:

|Moby|XYZ|
|---|---|
|130|724.293640,273.818420,329.855652|
|131|785.959900,405.603668,329.855652|
|132|740.647522,226.625534,154.129517|
|133|770.556946,451.171234,154.129517|

132/133 belong to the known buried legacy-plane subset; no source-proven reposition path exists. Prefer reachable130/131 for later ordinary runtime testing, without changing authored positions. No N60 crate occurs in the proven class mapping. Node-enabled Flux crates differ: authoredFFFFFFFF/availability0 requires actual objective enable/reset, not these Blitz defaults.

## Original pickup contract already has usable presentation primitives

PS3739DA8 creates the correct class with pvar0 and immediately clears callback. This is deliberately cosmetic, independent of the held controller. Copies crate draw-distance, positions along normalized crate up by0.75, descriptor draw/collision flags, orientation and original animation1; finalizes native transform. Retained814EC63C weapon branch instead passes class-1 at814EC6EC: never call it unchanged for a Blitz drop. Explicit proven native primitives are Spawn811789C4(class,0), animation81181316(child,1,0,0), finalization810B4C28(child), deletion81178AAC(child). Callable Thumb entries require bit0.

Current Flux arena_drop_spawn/animate implements this bounded cosmetic recipe for1096 with generation/resource ownership. Original dropped spin uses4.712388992*timestep, normalized crate up, and model-origin correction1/1024; source-backed native rotation primitives are already used. No separate generic Hero got-weapon animation is proven here. Collection is squared-distance<4 to crate, alive local owner, genuine drop; original weapons have no full-ammo exclusion. Ownership/full40 award must preserve held selection. Consume destroys only owned cosmetic child and starts authored respawn timing; breaking alone does neither. Original30 seconds becomes milliseconds during native initialization, while plugin stores tick duration from its existing validated conversion. Do not confuse the network91-frame rollback with respawn.

## Exact pickup audio, distinct from Blitz firing audio

Existing arena_pickup_sound already provides source-proven box/pad contracts:

|Purpose|Native even entry|ABI/call|
|---|---|---|
|Box collection|811DEE34|int(index,flags,moby,sourceClass): (1,0,crate,1ABA)|
|Immediate original modifier|811DF156|int(handle,const float4*): {0,0,0.5,0}|
|Box respawn|811DF010|int(logicalIndex,flags,moby,field114): (0x15,0,crate,0)|
|Pad class activation|811DEDC4|int(index,flags,moby): (0,0,pad)|

Collection uses shared1ABA sound1, not arbitrary Blitz1087 sound1. Check source descriptor count/table, general sound bias81816874/count81B53A20/table81B53A24, signed handle and owner. Negative handle means unavailable; don't revoke/repeat a committed grant or substitute UI sounds. The modifier is exact source data, not a guessed absolute position/pitch. The six1087 descriptors matter to the held weapon controller; their firing index/stop/loop ownership is emulator_compat's separate audit. Older closure notes wrongly described27D754 as an ammo event: it is a class-sound wrapper.

## Minimal safe integration after functional controller closure

Current arena_weapon_pickup_frame admits only1ABC. arena_drop_valid/spawn and its resource class are explicitly1096; do not change only that leading class filter. arena_weapon_definition/bit/grant support only47/111 and assume capacities500/8, two saved-ammo slots and the native stream. Passing PS3ID2 or rawclass1087 into these functions is not a valid expansion.

First require a genuine local Blitz implementation: native-compatible ownership/input, state/init/teardown, muzzle/joints, hitscan/spread/cadence, real damage dispatch, ammo40, held animation/sound/effect closure and safe switch/death/respawn/Quit. No functioning native gadget2 constructor route has been proven. PS3 held44FA20/fire44F288/effect450D78 remain the authentic source; registered Vita1087 callback is null. Keep world model grant disabled until that local weapon's readiness predicate is concrete.

Then add a distinct supported definition for PS3MP2/world1087 backed by that controller. Generalize the cosmetic drop's class/validation and grant operation together, preserving each drop's exact identity/generation, pvar78 ownership and retry policy. Reuse the common proven break/consume/restore and sound helpers; do not touch held-stream resources for a persistent world item. Extend the owned inventory and original radial position only when selection actually constructs and operates Blitz. Test missing model/controller, allocation failure, stale generations, full-ammo repeat collection, no autoequip, preserved partial ammo on switches, consumed-only30-second timer and cleanup.

Current unsupported main fallback correctly allows a genuine1ABD hit/break but retains dropped state without fake child, grant or timer. That truthfulness should remain until controller closure. Current Nanotech timing/retirement and arrival-resource work are separate from this audit; no new proof of real healing is asserted here. Current Flux world collection without autoequip has parent runtime evidence, which does not validate Blitz.
