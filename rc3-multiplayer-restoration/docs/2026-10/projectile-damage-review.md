# Native projectile damage review — 2026-10-07

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

This is an independent static review of the vehicle weapons draft and the retained turret projectile, using `app/PCSA00133/rc3.self.elf` and `ps3_reference/RC3_PPU.elf`. No synthetic injury test, deployment, or gameplay source edit was performed. Turret spawning/aim/dismount has separate runtime evidence; recipient injury remains unverified.

## Hovership 15A5 draft

Reviewed `rc3_arena_vehicle_weapons.inc` and its call from the owned ship service. Reviewed include SHA256: `F49C421C25A63938CCED9133E8EF15C95C0BAD70BA28BBAB4CCDCDF470B47534`. Canonical full-translation-unit `-O2 -Wall -Wextra -Werror -fsyntax-only` passed on this review.

### Fire admission and consumption

Vita812DE81E is the retained firing/reticle/regeneration routine. It increments pvar3E4 while ammo3D4 is positive, clamps age to10, then admits a held button28 shot only when cooldown37E is zero, ammo is positive, and the incremented age is greater than2 (812DE8EC..936). Therefore the draft's pre-call age>=2 condition is equivalent. It uses the same pad pointer81815590 as the service. Reticle resource23 is checked before this routine.

PS32D5A8..C8 decrements ammo on admitted MP fire unless the UnlimitedAmmo setting is on. Vita omits that decrement. Restoring one unit only after the retained call, and only when ammo is still the captured value, leaves native regeneration intact. Native fire resets the regeneration timer before its decrement/test, so an admitted shot does not also regenerate at ordinary validated frame scale. The original consumption occurs even when projectile allocation fails; the draft follows that rule.

Limitation: PS32D558..590 also checks the vehicle manager's occupant and occupant+32E. That absent network-manager admission is represented only by the adapter's exact owned local ship/Hero/state31 validation. This is a bounded local implementation, not a restored general multiplayer manager.

### Detonation ABI and restored branch

Correction from complete caller tracing:8131D0C0 receives `(sourceMoby, impactVector, optionalPosition, radius, damage)` in r0/r1/r2/s0/s1. Normal impact8131E2C6 loads r0 from projectile pvar30 (the **ship owner**), and no instruction changes r0 before8131E33A calls the detonation routine. Caller8131E334 supplies the impact vector; r1 is not the owner. Position defaults to sourceMoby+10 when omitted. The earlier version of this review incorrectly identified the normal-impact source as the projectile.

At8131D118 the original calls811B1A46. That helper returns-1 immediately in MP at811B1A5C..6E, so8131D122 skips the entire81190606 call. This loses both explosion visuals and native splash-event generation. The draft repairs only tracked, validated15A5 instances produced synchronously by the owned firing call. Ordinary callers still forward to the original.

The replacement calls the original local-view primitive81022DF8 with the original sphere and128.0 limit. 811B1A84..C8 proves its distance output is **squared** XYZ distance to819D4F60; the draft computes exactly that. Particle budgets at8131D124..19C are:

|Squared distance|r3|stack0|stack4|
|---|---:|---:|---:|
|<=32|10|3|9|
|>32 and <=64|5|3|1|
|>64|0|1|1|

The remaining integer arguments to81190606 are `0,1,1,-1,0,0x01010001`, with floats `radius,damage,4,2,9,1,15`. The draft's 12-integer/7-float typedef matches the native VFP call. The SP-only extra effect after8131D1A0 is deliberately not replayed.

81190606 creates an event whose source+10 is the incoming **sourceMoby**, mask+14 is01010001, damage+1C is the supplied damage, bytes+18/+19 are2/1, and class+1A is that source's class. At8119079C it invokes8108B404(position,0x10,sourceMoby,event,radius) before checking visual particle budgets. For normal Hovership impact this source is the ship, as proven above. A far-away visual budget of zero therefore does not itself remove radius damage. Preserve the caller's source rather than replacing it with the projectile.

Corrected ownership review (include SHA256 DA5708F82F654FAA4433E8774E3BC55CB81372E1D880D1BF8371A56A162C16B5): tracked objects require class15A5, live state, matching pvar and pvar30 ship, current arena generation/Hero/span, and exact authored ship/pvar identity. A new synchronous wrapper around native update8131D94C selects the validated projectile record and saves/restores any enclosing selection. The detonation repair accepts only an incoming source equal to that record's ship and revalidates the record; unrelated calls forward unchanged. The native update uses the single r0 projectile argument. Tracking survives dismount for legitimate in-flight shots. Before scene destruction, the vehicle release removes all three hooks and clears tracked records. Partial installation failure also removes all installed hooks. Canonical strict full-TU syntax passed after this correction.

Static direct detonation callers are8131E33A (normal impact) and8131D63C (constructor failure). The latter supplies its newly allocated projectile in r0, radius0/damage0, then destroys it and returns null. It occurs before successful constructor tracking and remains forwarded unchanged; that failure-only visual is outside the current repair. Resource readiness and actual explosion/recipient behavior still need runtime evidence.

## Turret 0EA7 retained path

PS3 update4325D8 maps to Vita812CA4A8. PS3432CE8 maps to constructor812CA942. The projectile's native MP lifetime constant is **0x44 = 68**, not44 decimal; threshold includes the original +0.5 and frame scale. PS343268C..6A4 and Vita812CA4xx both destroy an expired MP shot without the SP expiry explosion. That is original MP behavior, not a stripped damage branch.

|Stage|PS3|Vita|Finding|
|---|---|---|---|
|Build ray event|432784 ->2078E4|812CA5EE ->81188C4C|Damage pvar14, flags pvar2C, source projectile retained|
|Ray collision|4327FC ->A7120|812CA638 ->81086A38|Real segment collision retained|
|Moby-hit event|43290C..988|812CA6E6..73C|MP type10001, projectile source, pvar30 network ID retained|
|Moby-hit splash|4329E0 ->ADFF0|812CA75C ->8108B404|MP radius1.0 retained; SP radius0.3|
|World-hit splash|432B2C ->ADFF0|812CA834 ->8108B404|MP radius2.0 retained; SP radius0.6|
|Impact visual|432BA0..C38|812CA878..8F6|Native MP effect and destruction retained|

Neither the EA7 update nor its direct radius-event writer calls811B1A46. Applying the Hovership visibility repair to EA7 would be unsupported.

### Concrete missing dependency: multiplayer collision proxy selection

PS32B86AC enables collision for up to eight player rows, each with four proxy Mobys. It skips the player whose network ID equals its argument, then restores each selected proxy's Moby+98 from descriptor+10. PS34327E0 invokes it with-1 for the ray. PS34329A0..BC obtains the local player's+263C ID for the splash exclusion.

The Vita counterparts81209D6E and81209D90 are both reduced to a four-pointer loop at81FC331C. They ignore the argument and enable those proxies' collision. Cleanup812066A8 disables only the same four pointers. These functions were previously described as network-ID setters in notes; **they are collision-proxy activation helpers**, and that description is corrected here. The EA7 ray uses the reduced6E helper, and splash uses90(-1).

Consequently, visible native projectiles and existing event generation do not prove second-player hits, shooter exclusion, or team attribution. The future AI/second-player implementation must prove the recipient's real collision registration, source resolution, and receiver acceptance. A global count override or invented network owner ID is not justified.

### Radius query and event storage

8108B404 searches the native spatial collision data. No MP-flag early return or fixed multiplayer occupant loop occurs in the reviewed body8108B404..C0C0. It requires real collision geometry and matching query bounds, then at8108C096..A4 writes hits only to targets whose Moby+34 includes4000.

810861C2 stores the event in the64-entry pool81B58140 and publishes its index at target+A8. It validates a prior record's recipient identity before merging a weaker hit's mask. A fresh record retains source, mask, bytes, class, damage, and network ID. It does not subtract health itself. The actual target update must read/accept the event. Existing Hero consumers and stripped base authority have separate research in `base_health_feed.md`; neither should be bypassed with direct health writes.

Saved disassembly evidence: `ea7-ps3-update-review.txt` and `radius-damage-review.txt`. Acceptance remains a real native shot against an actual restored enemy or second player, including misses/occlusion, allegiance, normal injury/invulnerability, and teardown. No fake health test was run.
