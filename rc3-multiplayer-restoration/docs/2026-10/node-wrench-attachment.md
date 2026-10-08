# Node crank held-wrench restoration — 2026-10-07

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

The runtime-correct MP Hero movement groups 33/2F/30/31 remain unchanged.

## Original source evidence

PS3 Hero state37 constructor371AC0 sets action9, plays Hero33 with blend2 and scaled8 ticks, then validates the held wrench (owner450) and calls1FF2A8 at371B4C with animationB, blend2, duration scaled8+scaled5. Native Vita state37 constructor81148634 uses the campaign Hero3F (already replaced by the proven MP33 in our node controller), then calls81181316 at811486A0 with exactly the same wrenchB/blend2/duration values on functional0047 at81A0E0B0.

PS3 wrench18AB update628560 explicitly excludes Hero state37 from its finished-animation reset to idle1. The retained Vita0047 update81558FC2 has the same exception. Thus crankB is an intentional held pose, not an attack animation to reset while continuing the crank.

The current callback-inert visible18AB is a separate object from functional0047. Main ensure_arena_wrench_visual only mirrors native wrench animations in Hero states19/20/21/34. In state37 it instead forces calibration animation2 every frame. Therefore the native crank constructor affects the invisible functional controller while the visible jaws remain in the wrong pose.

## Scoped implementation

rc3_arena_nodes.inc now owns arena_nodes_wrench_visual(hero,weapon,visual). Root adds its prototype and a conditional return in ensure_arena_wrench_visual after ordinary hand attachment/offset/visibility but before generic idle/attack selection. The helper validates the exact active node/Hero/camera-generation owner, current functional0047, child18AB reciprocal Hero parent, both animation descriptors and groupB. On the first owned frame it starts visibleB using native81181316 with the original scaled8+scaled5 duration, blend2. It repairs functionalB only if its native request is absent; neither animation restarts every frame. The node-owned pointer is cleared at every detach/release, and the normal idle/attack policy resumes afterward. No shared calibration settings are changed.

The helper keeps the existing hand joint transform and makes the original crank pose visible. No separate PS3 bolt-space snap or wrist inverse-kinematics routine has been proven in the inspected crank6F4760..6F6500; no artificial bolt offset or direct constraint is introduced. Restoring B is a concrete missing source-proven behavior, but final jaw-to-bolt alignment still needs the parent's runtime visual check. Existing global hand calibration may require separate investigation if animationB alone is insufficient.

## Validation

Strict native compilation syntax check (-O2 -Wall -Wextra -Werror -fsyntax-only, RC3_LOBBY_TEST) passes with root's integration. No emulator inputs, deployment, or main weapon-function edits by this agent. Runtime test should show one bounded `wrench crank animationB` log per attachment, retain the corrected circular movement, and return to ordinary wrench display on cancel/capture/death.

## Superseding root binding and moving-phase restoration

40F55 runtime confirmed visibleB, but its jaws pointed away from the crank. Further tracing proves that hand29 is wrong for these authored MP wrench animations.

PS3 weapon definition tableC57120 has128-byte entries. Wrench weapon10 entryC57620 is class18AB at+4, **joint byte+A=0**. Producer34FE3C loads that byte at34FEEC into joint listC58678; original list is[0,2,3,-1], with fourth joint resolved29.3500E4 calls bulk joint matrix helper1FAAA4 for these four entries into owner640. Held-main weapon index0 uses the first frame:352514..352630 copies owner670 position andowner640 matrix into wrench10/C0. This is the original Hero **joint0** root transform, not a guessed rotation. Existing attach helper8119ADBA matches PS3 helper21EFE8 and obtains the same joint world matrix. The node helper now reattaches the visible18AB to validated Hero joint0 after generic calibration, eliminating the hand29 and[-.04,.09,0] displacement for crank ownership only. It does not change the normal weapon calibration.

PS3 wrench callback6285DC calls627418 every frame. In state37, Hero animation30 selects wrench13, Hero31 selects wrench12, all othersB. For12/13,6274A0..DC sets both animation indices, copies Hero40/41 frame indices and44 interpolation, substitutes next frame for current while Hero blends different animations, then rebuilds frame pointers with1F7F04. Native815575C2 retains onlyB and strips this MP synchronization. The node helper now ports the12/13 branch to visible18AB using exact counterpart811787DA. Descriptor count, selected group, frame count/table/pointers and finite interpolation are checked before writes. Leaving movement returns toB using original7.5*tickscale duration andblend0; entryB retains original8+5/blend2.

Functional0047 remains native and invisible; its campaign-only update naturally keepsB and is not given unsupported moving MP groups. Visible18AB uses its retained original MP12/13 groups. Correct Hero movement33/2F/30/31 is preserved. Native strict-Werror syntax check passes. Parent owns the next visual test; this supersedes the earlier statement that ordinary hand29 binding should remain for the crank.

## FFDB runtime: remaining alignment and bounded diagnostics

Root reports that joint0 plus authentic moving synchronization still leaves visible jaws away from bolt while idle. Do not treat previous change as verified final alignment.

Heading re-audit: PS3 state3 at6F5568..5570 computes atan2(crankY-HeroY,crankX-HeroX), then6F566C..5694 adds +pi/2 and approaches ownerB8. State4 at6F5F08/14 additionally adds pi before the same +pi/2 at6F6010..6038. Constant6F46D4+64 is +1.57079637; radius+58 is-1.05 and+80 is+1.05. Helper995B68 is wrapped addition, not subtraction. A7D2C0 accepts X,Y and returns atan2(Y,X), verified quadrant tableC44380. The plugin matches these formulas; a guessed180-degree Hero correction is not justified.

Added read-only pose diagnostics after final visible pose: at attached ticks0/30/120/300, maximum24 samples total for plugin lifetime, two lines each. Logs Hero/bolt positions, inward angle, requested/actual Hero yaw, crank yaw, Hero root0/hand29 and visible wrench bone1 positions and representative matrix axes. Native joint helper8117A414 is called only after validated joint chains, under exact live node ownership. Wrench bone1 is a diagnostic geometric marker; its precise visible jaw center is not independently established. No gameplay pose, heading, calibration, animation or lifetime changes in this diagnostic pass. Strict native syntax compilation passes.

## Source-proven cause after C64E measurements: direction-specific mirroring

At tick300 blue/state4, Hero=(648.018,461.103,339.098), bolt=(647.918,462.150,338.798), inward=1.6657, requested/actual yaw=.0949. The original tangent yaw is correct. But weapon bone1=(648.179,460.293,339.784) lies south, away from the northward bolt. Root/hand transform sampling confirms the pose itself is reversed, rather than the intended yaw being ignored.

**Exact omitted branch distinction:** original PS3 crank state3 starts at6F4F64 and explicitly sets Hero flags34 bit8000 at6F4FB0..4FCC. State4 starts at6F5950 and reaches its movement setup6F599C without setting this flag. Both use the same Hero33/2F/30/31 animations, so the direction-specific mirror is essential. Our attach erroneously set8000 unconditionally, applying the state3 mirrored animation while using state4 geometry/yaw. Native animation consumers8110FB20..48 negate animation X and81110180..192 change animation angle to pi-minus-angle when8000 is present.

The new scoped fix sets8000 only for direction3 and clears it while owning direction4. Existing exact-owner detach restores the saved prior bit. No rotation, position, calibration, animation-number or asset edits. Pose logs now include flags to verify the actual direction/bit pairing. The original weapon/skin headers, animation counts and groupsB/12/13 and2F/30/31 were also compared between original PS3 and converted assets; inspected scalar fields match after endian conversion, with no evidence supporting a guessed model flip.

Strict native-Werror syntax compilation passes. Parent will verify blue/state4 idle and capture. Red/state3 uses the original mirrored behavior but has not been runtime-verified in this pass; another blue-team node does not test the state3 path. A later genuine red-team session is needed before claiming both directions verified.
