# Crate hit eligibility and direction investigation

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

2026-10-07. Static executable evidence; runtime all-side verification pending.

## Exact lifecycle defect repaired

The plugin previously began polling available crates without executing their stripped initializer. PS3 `73BD1C` initializes pvar+30 to float1.0, `73BD14..20` enables Moby flags1000, and `73BA6C..74` ORs pvar+4E with1. Respawn helper `73A024` repeats the health assignment at `73A110` and flags1000 at `73A114`. The exact hardware level44 readback initializes every crate's pvar+30 and +4E to zero.

Vita generic gadget damage `812F1DB4` rejects a target when native health getter `810D4A08` returns null or a nonpositive current-health word (`812F1E6A..7C`). It also requires target descriptor+46=5, flags1000, state<80 and model98 nonzero (`812F1E3A..68`). This proves missing initial health can prevent an otherwise valid native weapon impact. It does not prove that zero health alone explains the reported angle dependence of wrench hits.

Canonical crate functions now restore those exact values only on available initialization and respawn; initialize native state1; preserve disabled pvar84-zero crates and existing break effects/timing. The helper validates current authored Moby span, class/state/flags, bounded aligned pvar, and loader relocation `*pvar == pvar+30` before any writes. Invalid relocations are logged and skipped. Health is never replenished every frame. The current native hit-event path remains the only break trigger.

Strict full translation-unit compile passed with `-DRC3_LOBBY_TEST -O2 -Wall -Wextra -Werror`; no deployment or runtime assertion of success was made by this agent.

## Direction path established so far

PS3 state1 at `73BD84..` uses GetHitEvent mask0B030001, consumes Moby+A8, excludes exact damage type02000000, and requires signed damage word>0. The current Vita adapter is equivalent. There is no incoming direction, facing, collision normal, or distance check in that acceptance logic.

The installed game-mode callback at818FC510 (SP target81002F7B) only changes wrench knockback in damage consumer811A871C, at811A8C6C. It does not create or accept crate hit events; crate updates never invoke that consumer.

PS3 initializer helper73B860 performs an authored position raycast then derives weapon ID at pvar7C. It does not build a different all-side hit box. Helper33D110 adds the Moby to a256-entry registry; its collision involvement is not established.

Native collision/event generation still needs an observed failed strike correlated with Moby+A8/event target/type/damage and a successful strike at the same crate. Do not enlarge global collision or create proximity-only breaks. Runtime test should compare wrench and N60 from four sides, then repeat after a crate respawns; log whether the crate initializer guards passed. Geometry/event-production changes require further evidence.

## Exact wrench sweep and event producer

Retained wrench update81558268 creates a native damage descriptor with type10000 (or110000 for the special state) through81188C4C at81559BB8/81559B9C. It tests five interpolated segments at81559C86 through81189232. That helper calls81086A38 for each segment. The same update also performs endpoint sphere query8108B404 at81559E34; radii remain the native0.35/default,0.7/state15,0.47/state20 values. These are physical native weapon tests, so no substitute distance hit is appropriate.

Successful raycast81086A38 publishes the target at81B53E98 and collision position at81B53EA0. At81087B4E..66 it requires a target, nonnull damage descriptor, and target flags4000 before calling810861C2(target,descriptor), which allocates the64-entry native hit record and sets target+A8. This producer has no target-facing rejection. The target's existing stronger hit may be retained while masks are combined. Existing runtime crate flags5060 already include4000, so adding that bit is not a supported fix.

The native wrench's subsequent healthrecord+1E bit2 checks at81559CBA/81559E78 govern response after the collision query. They occur after event production and do not explain failure to queue an event. The restored PS3 bit1 differs from this bit2 check; its wider semantics remain unproven.

For a tightly scoped runtime diagnostic, a forwarding hook at810861C2 can observe actual target/event production before the crate service consumes A8. Input descriptor+10 is attacker,+14 mask,+18 gadget,+1C float damage. Keep the original native call and log only arena crate classes. Combined with pre-consumption A8 logging, this distinguishes no sweep collision from a produced event subsequently lost/rejected. No hook was added in this research pass.

## Runtime directional contrast and offline asset verification

Parent saved `map-wheel-crate-runtime.log`. South: Hero765.11,219.01 versus crate765.17,219.96, native HP1, visible swing, no R/G/C production. North: Hero765.20,220.93, R frame9770 mask10000 damage3F800000 followed by C frame9771 accept1 and BROKEN. Subsequent east strike also breaks; west does not. Restored health initialization therefore does not resolve the directional wrench failure. Producer hooks installed successfully. Sampling budget caveat applies to late observations.

`compare_crate_collision.py` compares original PS3 level44 engine against the exact hardware readback. `crate-collision-comparison.json` establishes equality for all classes1ABA..1AC1 in header metadata, decoded primitives, every vertex float, and all triangle index/type bytes. Class1ABA is a closed box with one primitive, eight vertices and12triangles; source collisionCDDF90 versus converted72BB80. There is no missing south/west face or changed winding in the converted asset. Runtime transformation or weapon sweep remain candidates; global collision changes are not justified.

The emulator-only diagnostic include now forwards native five-step sweep81189232 (seven integer/pointer arguments) and logs current and previous A/B endpoint XYZ plus returned collision/target for nearby crates. It preserves the original return and inputs. Independent budgets:192 R/G/C event observations,96 W sweeps,64 S samples. Strict compilation passed. This is a diagnostic candidate, not a collision fix.

## Functional wrench pose defect and repair candidate

`sweep-runtime.log` line6457 shows functional controller0047 at position00000000,00000000,00000000 immediately before the swing. The separately rendered18AB visual follows the hand. At frame4070 the actual sweep A=(764.594,220.182,335.217) but B=(108.763,30.894,47.191). Native815592D0 computes B by8117A4B6(controller,bone1);815592DC computes A by8117A4B6(Hero,bone0). That helper computes local bone position, scales by Moby2C, rotates through MobyC0..E8, then adds Moby10..18. The controller's missing world transform therefore directly corrupts B.

The apparent one-seventh scale is not proof of a homogeneous-W problem:815594B6 calls81557FC2 on B-A; that native helper scales the vector by an angle-dependent0.7..1 factor before adding A again. With raw B near the origin, the adjusted endpoint remains a small fraction of world position and the sweep stretches toward the origin. This explains why positive-axis approaches can accidentally cross the crate while negative-axis approaches do not. The recorded result1/collided0 means terrain collision, not a crate hit.

Canonical `arena_wrench_pose_hook` now forwards81558268 after restoring the functional controller's hand transform via native8119ADBA(Hero,controller,29,0). Native8119ADBA itself is used for class0047 in the dual-wrench path81558378. Guards require RUNNING, validated MP/one-player/current-level reciprocal Hero owner chain, controller==heldE0B0,class0047,state0,parentB8==Hero,model98==0,valid class descriptors and adequate bone counts. Joint29 is the established MP hand used by the currently working visible wrench. No cosmetic offset/rotation is applied to the functional model. Original flags34 are restored after attachment, preserving its renderer exclusion; model98 is unchanged. Throw/independent states remain native. The hook is released alongside arena damage services before loader/quit/stop.

Three bounded success logs show before/after controller position,flags/model. Strict canonical compilation passed. This remains a candidate pending independent review and runtime endpoint/side tests; do not claim all-side restoration until those pass.

## First repaired runtime result: south side passes

Parent reports candidate44C1D76... successfully attached controller0047 from origin to the hand. Skeleton/table guards passed. Previously failing south approach now produces this native sweep at frame1161:

The observed repaired sweep ran from (765.154,219.784,335.224) to (765.948,219.964,335.433) and reported a collision with the intended crate. The player approached from the south (Y219.01 versus crate Y219.96).

R then records damage mask10000 and float1.0; C frame1162 accepts the same event and crate0 logs BROKEN. This directly validates the endpoint repair and the formerly failing south-side strike. The accepted event is emitted by native collision, not by a fixture or plugin proximity fallback. Neither collision radius, crate geometry, event filtering nor attack input was changed.

North/east/west repeat tests after respawn remain pending at this report update. Do not label all-side hit behavior verified yet.
# Four-side runtime validation update

Parent subsequently tested all four approaches successfully with the repaired
functional wrench hand pose. Evidence: `crate-pose-runtime.log` and
`original-ui-verification.md`. This supersedes the earlier south-only pending
status below; the endpoint repair has now passed north, south, east and west.
