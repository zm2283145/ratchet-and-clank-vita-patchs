# Multiplayer objectives and jump pads — 2026-10-07

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

## Implemented, awaiting runtime validation

`rc3_arena_objectives.inc` implements the eight Metropolis directed jump pads,
using authored destination cuboids and actual native player contact. Main has
one service call following the Siege HUD service and release calls at both
common-loader/module-stop boundaries. Strict ARM compilation with
`-O2 -Wall -Wextra -Werror` passes. This is not a claim of runtime success.

Hardware readback `hardware-assets/level44/gameplay_ntsc` verifies Mobys61..68
are class10C4, each pvar464 bytes, cuboid references4,5,7,6,23,24,22,21,
destination Moby=-1. Registered callback812EE040 is a literal return.

PS3 controller489050 details:

* 4894D0..560 initializes flags34|2000, draw-distance30=FF, halfword32=80,
  byte62=40 and state1. Per-player landing cycle starts `(signed MobyB2 + player)%8`.
* 4897BC requires the owner's actual ground/contact Moby2CC equal this pad.
  No sphere/distance trigger is used.
* 488F8C/retained Vita812EE1EA resolves destination Moby or cuboid30XYZ,
  clamping destinationZ to at least padZ. Vita cuboid array819D49A8, stride80.
* 48985C..870 writes launch height `destinationZ-playerZ+6` to owner258C.
  MP owner constructor3478FC..91C gives initial height37 and gravity13.
* Request13 at489874/88C leads to native player state86. State86 constructor
  36FCEC..36FE10 has the same fields/constants/animation setup as retained
  Vita8114472E..81144866. Vita equivalents are height8182BB10 and gravity8182BB20.
* Landing-cycle table AFBAD0 contains12 radians; radii AFBAC0 are .7,.5,1,.25.
  Cycle advances before each launch; offset is `(cos(angle),sin(angle))*radius`.
  Adapter constants are float precomputations of these table values (native
  code uses its polynomial trig approximation).
* 4899AC..489A94: deceleration=`gravity*dtSquared*distance*.5/height`;
  initial XY speed=`sqrt(2*deceleration*distance)`, toward the offset target.
  PS3 timestep C1DE70 and Vita818155BC both default1/3600.
* 489638..48975C while native state86: zero ordinary horizontal velocity;
  subtract deceleration from the directed speed. If within .5 of target or
  past it (negative target-delta dot velocity), desired speed is zero before
  subtraction. Native code can consequently produce a small reverse component;
  adapter preserves that behavior. Write movement130/134/138/13C on PS3.

Retained SP directed pad812D6B4C independently establishes the Vita field map:
contact is Hero globals81A0CEB0+35C, XYZ+80/+84/+88, ordinary velocity+F0/+F4,
vertical velocity+F8, directed movement+100/+104/+108/+10C. Its launch
precondition812D731C..7336 requires native86, real pad contact, positive native
vertical velocity. Update812D7552..7642 implements the same braking formula.
The adapter follows that order, leaving the native state machine responsible
for vertical launch, collision, animation and landing.

Native original MP pad particles812EE042 are used when native visible byte31
is nonzero. Launch uses retained sound trigger811DEDC4(1,0,pad), matching the
SP sound ABI and PS3 launch27D754(1,0,pad). Continuous pad hum and MP network
notifications are not restored in this bounded change. Pad yaw initialization
is not yet copied; existing authored transform remains. No distance-based
activation, controller simulation or direct player-position write exists.

Runtime checks still required: actual contact pointer population, walking
admission (initial guard accepts only native state0/1), full trajectory/landing,
repeated pad use, death/reentry cleanup. All active state is private and reset
on level unload or validated Hero/span change; no plugin Moby callbacks survive.
The shared launch height/gravity globals are saved before first use and
conditionally restored on release when the code generation and last written
values still match, preserving later native/campaign ownership.

## Node capture: exact evidence, implementation pending

Config106A node references are89,91,92,93,90,94. Node1A47 pvar3C identifies
cranks83..88 of class1A27. Crank initial pvar00=.5 means neutral; endpoint0/1
means an owning team, not a proximity timer. Native Vita crank814BD478..488
helpers and registered update814BD488 are stubs. Node update814BF576 is also
stubbed.

PS3 crank6F4760 owns capture; node6F98A0 owns registration/presentation.
Crank state0 calls3400E4, grounds the crank through a real vertical collision
query6F49B0..4A40, saves baseZ to pvar3C, previousbias04, clears angular
accumulation0C, initializes player index50 and5C=-1, and enters state1.
State1 admission6F4B5C..4C84 checks local owner availability, incompatible
states/vehicle/attachment, angle to crank, XY distance, vertical delta,
native wrench/action flags and input. Capture cannot truthfully be replaced
by standing near a node. State3/4 owns attached player rotation and bias;
state5 handles reset. Next work is to map the retained campaign crank player
state and attachment functions, then reconstruct this owner contract.

Retained campaign counterpart found: class0B57 registration8109CDA2..CDBC
points to8129A771. This is a full controller, not a stub. Its pvar extends
through at least90, while the six MP authored crank pvars are only60 bytes.
The latter have resistance3.5 at30, camera cuboids2,8,50,52,54,56 at20,
camera adjustment1 at28, reset flag0 at34 and reset delay20 at38.

Campaign mappings: progress40, timer54, angle58, angular speed5C, camera
cuboid60, falling offset64, camera adjustment68/6C, resistance70, baseZ7C,
previous input vector80..8C. MP counterparts: progress00,timer14,angle18,
angular speed1C,camera20,fall24,camera28/2C,resistance30,baseZ3C,input40..4C.
Most are a constant40 offset. This does **not** make callback reuse safe:
campaign callback checks persistent save flags at8129A908..A99C, calls
81187768 on init/completion, and has dynamic-class19E1 dispatch from pvar30.
Do not supply the short MP pvar to that callback or allow campaign persistence
writes for an MP crank.

Native wrench admission8129AC5A..ACA6 requires shared action81A0E0D8==9,
Hero globals+1200 nonzero, and native input-history811BA9FC(80,12.5*tickscale,0,0).
Camera/state attachment8129AD7A calls81141DA6(37,1), then camera810CF980,
810CF72C(cuboid70),810CF6E0(cuboid30),810CF898(authored adjustments), and
Moby state3. Native state37 survives. The campaign and MP animation IDs differ
(campaign3A/3B/3C/3F; MP2F/30/31/33), so animation-resource compatibility also
requires checking before claiming native MP crank presentation.

PS3 progress itself is angular:6F57B8..580C adds wrapped player angle delta
to pvar18, divides by `resistance*2*pi`, and clamps0..1. State3 increases
to1; state4 is the opposite direction. Merely timing a held button or
proximity would not reproduce this state machine. MP event attachment/team
selection and retained Hero state37 completion/detachment remain the next
implementation prerequisites. Attachment handler6F4240 now proves direction:
6F44D4..44F4 follows owner264C -> word4 -> word40, choosing state4 for zero
and state3 otherwise (unless the authored reset flag requests state3). State4
uses positive owner input110/114 at6F5B08, whereas state3 negates these at
6F5164. This difference must survive the single-player-native adaptation.
Both share Hero state37 and camera attachment. Direct use of campaign state3
without adapting direction is therefore insufficient for both teams.

## Related traversal reference

MP Swingshot Orb19C4 has retained callback8125DD01; Metropolis has14 instances.
PS3 bootstrap target-list population is documented in
`mp_level_analysis/ghidra_mp_mapping_report.md` around1932/2052. Parent owns
Swingshot/Magneboots work; this include does not change those systems.

## Node controller implementation (compile verified; runtime pending)

`rc3_arena_nodes.inc` now implements the six authored Metropolis cranks. It
validates the complete config -> node -> crank graph and camera/resistance/reset
schema before activation. MP runtime owner, accumulated angle, speed, smoothing,
falling offset, timers and previous input stay in private records. The only
published pvar value is the proven capture float at crank+00. It never calls
campaign callback8129A770 or persistence81187768.

Admission follows PS3 6F4B5C..4CDC and retained Vita8129AC5A..ACA6: nearby and
facing crank, correct floor height, idle cooldown90.5 ticks, real native wrench
action9, nonnull functional wrench and input-history80. Hero state is **0x37**
(55 decimal), not decimal37. Camera uses authored cuboid20 and adjustments28/2C.
Blue enters crank4; red3. Capture is signed wrapped orbital angle / (3.5*2*pi).
There is no proximity or held-button capture timer. Native movement clear,
angle smoothing, floor query and matching Vita Hero animation IDs are used.
Endpoint held60.5 ticks releases the interaction. Square cancels after the
original60.5 tick grace. Capture changes allegiance only at0/1; last ownership
survives partial recapture, matching PS3 6F9790..9864 event producer.

Original node world palette C58A14 bytes `20 20 C0 C0 20 20` is used in ABGR;
neutral is80FFFFFF. Original Siege node cards7000B..70010 count endpoint owners
and preserve native sorted-local/enemy layout and exact tints40FF0000,
400000FF,331465B7 from2D3ED0..3FE0. Presentation pulse/interpolation, objective
sounds, attached turret/vehicle allegiance dispatch and network events are not
yet restored. Do not describe those remaining dependencies as complete.

Camera ownership is a real integration constraint: native810CF980 calls
810D5F18(0,5) and810D6176 to activate camera mode5, so slot+50 no longer points
to the ordinary player controller. A separate predicate validates the cached
original record+70/state+140 Hero chain, exact installed camera record, current
Hero, scene span, level/context, code generation and native state0x37. Main
owner-chain and Hero-frame readiness accept that predicate without writing any
camera pointer. Traversal-before keeps its ordinary-record gate and naturally
suspends Swingshot/Magneboots availability setup while cranking.

Independent review confirmed SmoothFn (two pointers/four floats), AngleFn
(pointer/two floats/int), floor query (pointer/two ints/float) and the native
A0-byte movement clear ABIs. It identified camera/flag cleanup ownership;
prior8000 bit is saved and restored only while still in the exact owned crank
state/camera. Floor/world finite checks added. Native external-state transition
cleanup now uses a synchronous native-Hero-frame bracket: ownership is proven
at entry, then an external state transition releases only the unchanged camera
record with independently revalidated code/span/context/Hero. The new Hero
state and flags remain untouched. Independent review accepted this bracket.
Strict compilation passes; isolated full plugin link/packaging also passes.
Before attachment, original Hero animation groups3A/3B/3C/3F and functional
wrench animationB must be bound; otherwise a bounded diagnostic explains the
missing resource and no native crank constructor is called.

## Original respawn selection, exact authored choices

PS3 selector335EC8 handles Siege/CTF at3366D0. Owner+264C local-session object
has selected-base index+88C and selected-node index+890, each -1 for none.
Selected base must have config+88[base] == player team, then chooses config+00
cuboid. Selected node must have config+A8[node] == player team, then chooses
config+20 cuboid. If invalid/none,336748 searches allied base candidates.
Chosen cuboid is D6B400 + index*80, position30/34/38, orientation70..7C.
It subsequently applies player-radius/cuboid-axis offset and real collision
correction; do not substitute a guessed node-center height.

Hardware Metropolis config has base cuboids[1,0], node cuboids[3,51,53,55,9,57]
in node order[89,91,92,93,90,94]. These are actual spawn references, not groups
of unknown meaning. Runtime retained cuboid table is819D49A8, same80 stride.
Authored base blue1=(775.440918,444.452759,335.299927), yaw=-1.57675266;
red0=(735.320862,233.263153,335.299927), yaw=1.57092535.
Node positions in config order:
3=(661.245483,461.888672,338.886993),
51=(849.495728,216.461472,338.886993),
53=(688.089844,263.236298,342.006958),
55=(822.646790,415.477661,342.006958),
9=(716.676758,381.806519,367.321564),
57=(794.191467,296.760101,367.321564).
Map selection writes are2D7630..7658; initial reset2D6E1C..6EB8,
basefallback2D792C. Respawn agent owns mapping these controls/UI to private
selection and exact retained relocation81130D8E.

## Pad runtime evidence from parent

Native pad0 contact and full launch/landing passed in candidateD329:
`MP jump pad0 contact native86 height18.092 target827.657,390.593`.
Hero state7 ->0 ->134 (0x86), launchframe23909, landed state0 at24068
(159 frames later), health40 unchanged; screenshot shows raised destination
platform by turret/node. Ordinary walking state2 is now also admitted. Real
contact equality remains mandatory. This verifies one pad's trajectory, not
all eight destinations or repeated/death interruption behavior.

## Capture presentation and attached-object dispatch (implemented, runtime pending)

`rc3_arena_nodes.inc` now follows PS3 6F8E90 presentation: target/current
colors remain separate, endpoint targets alternate full/quarter RGB only when
the prior target is reached, partial captures use original random flicker,
and native color interpolation81022CF4 advances by .07*818155AC. Integer
stall snaps to target, as6F91C8. Original palettes are80C02020/802020C0 and
neutral80FFFFFF. The resulting Moby+78 color propagates only through the
validated authored attached graph. Moby+78 is the actual color word, confirmed
by retained81296788 and814F09F0; some older diagnostics mislabeled it.

Endpoint owner changes invoke the original capture event once, with no
per-frame retries. Class1981 retained8146CBBC sets pvar halfwordsC=4/E=team.
Crates1ABB/1ABC/1ABE/1AC0 invoke retained814EC7E2 through the narrow main
`arena_crate_node_capture` helper. It requires an existing private adapter
record, matching native/private state1/2/6, valid health relocation, bound
model/descriptor, and an empty child pointer78. Unknown children are never
destroyed. Private state/timer/saved flags/model synchronize only after the
native callback actually produces state1, health1, and the expected model.
Authored availability84 remains unchanged. Refusals log only on a capture
transition, within the shared bounded node log budget.

Initial neutral Siege nodes deliberately do NOT dispatch the disabled-nodes
initializer04027572. PS3 6F98EC branches directly to ordinary initialization
when rules24F enables nodes; attached initializer only occurs on the removal
branch6F99CC..9A3C. Actual capture dispatch04027571 is6F9660..96CC.

Original capture sound is PS3 6F93A0 -> Vita811DEE34: sound2 for local-team
capture, otherwise1, flags110, node source, class1C2F. A reciprocal class map,
descriptor, sound count/table must be available or the sound is skipped with
a bounded diagnostic. No substitute audio is invented.

Still pending: group/turret allegiance7050A8(node pvar34,newteam), optional
defense callback7223B8(node pvar38), network replication, and runtime actual
capture proof. The class1981 callback restores its original notification
fields; its stripped update is not claimed restored. Parent/vehicle agent
has these exact remaining dependencies.

Emulator-only `node 0..5` fixture queues the existing relocation to1.5 units
south and2 units above the validated crank. It does not alter heading,
input, progress, ownership, native eligibility, or animation. Command uses
config node order89,91,92,93,90,94. Old isolated snapshots without the node
availability macro omit the command branch and still compile.

Validation: canonical strict -Wall -Wextra -Werror compile passes. Isolated
nodes-capture-source snapshot compiles and links with the test fixture.
Vita ELF conversion currently exits with heap-corruption statusC0000374;
this package is NOT deployable until the converter limitation is resolved.

## First real node capture and corrections

Parent runtime DDDCBC91: node0 fixture47 + fresh Square admitted native Hero55
atframe3541. Actual directional input advanced angular progress; endpoint
ownership0 event enabled the original attached green/purple crates and the
original Siege ownership card. Capture logged aroundframe5390. This verifies
capture/dispatch, but Hero presentation was sideways and detach failed; it
is NOT a complete node pass.

Detach root cause is exact retained camera behavior810D633A..6366: push copies
base camera state819DE900 into saved slot+280 and rewires the previous player
record+70 to that copy. The node predicate cached the pre-push pointer, so it
always rejected the reciprocal after entry. Generic owner-chain happened to
remain valid using the active camera's state, allowing capture but bypassing
node cleanup. The fix validates expected base->base+280 and caches the actual
saved state after the push. Cleanup also recognizes the exact saved original
record without popping an already-restored camera; no arbitrary mode5 is
accepted. Bounded entry/detach diagnostics show camera identities and Euler
values for the next runtime check.

Presentation root cause candidate was already documented in the original
research: campaign animations3A/3B/3C/3F do not have MP skin semantics.
Original PS3 MP6F5338..5504 uses idle2F, slow30, fast31, entry33. The controller
now validates and uses those MP groups. Native Hero37 constructor still runs
for correct category/flags but its initial campaign3F selection is replaced
synchronously with33 before the next animation frame. WrenchB is retained.
Yaw ABI matches native8129BE18..7E; no arbitrary rotation correction added.
Independent agent corroborated animation mismatch. Strict compile passes;
next runtime pose/detach test remains required.

Earlier isolated ELF conversion failed, but parent's combined DDDCBC91 build
and packaging passed with these prior node capture changes. No converter or
binary workaround was added.

Parent verified corrected node0 in candidate36E7F4C3: fixture49 then fresh
Square input256 gives upright entry33 ->idle2F. Directional input257 drives
original turn30/31, captureendpoint0, linked crate enabling and Siege card.
Detach diagnostic proves current/installed819D67C0, original819D6710, saved
state819DEB80. Native55 ->0 atframe4924; normal camera returns, remaining stick
moves normally state2 ->0. Saved node-pose-vehicles-runtime.log. This is a
full node0 capture/exit pass; other five nodes, recapture and interrupted
capture are still unverified. Captured-node respawn is parent's next test.
# Node light surface audit (offline, 2026-10-07)

User identified the main tower lights and colored/team surfaces as showing texture fighting. This has not been independently diagnosed as depth fighting, and no physical Vita comparison is authorized or performed. No emulator settings, runtime input or deployed assets were changed for this audit.

Compared original `ps3_multiplayer_source/rc3/ps3data/level44/engine.ps3` against the current traversal-grafted level44 `engine.ps3`/`engine_vert.ps3`. Endianness-normalized XYZ and UV bit patterns, index sequences, material texture IDs/ranges, and primitive bytes match exactly for node tower1A47 (925 vertices,1944 indices,12 batches), crank1A27 (528 vertices,1362 indices,3 batches), and base light0CBE (1833 vertices,5208 indices,8 batches). Detailed results are in `node-light-geometry-audit.json`. This rules out newly duplicated or displaced vertices/indices in those primary converted meshes; it does not validate runtime draw submission, packed normals, texture pixels, shader behavior or depth state.

The adapter creates no additional node light mesh or overlay. It changes existing Moby+78 color. Original PS36F8FB8..6F9058 alternates captured/neutral light brightness between full and quarter intensity, and6F9060..6F9194 randomizes partially captured light color. The retained color blend and snap-if-rounding-stalls at6F9198..6F91D8 are mirrored by the current helper. Color pulsing is therefore source-proven, but must not be used to dismiss spatial patches or camera-dependent interleaving as expected animation.

Next useful acceptance evidence is a fixed-view sequence that separates uniform light pulsing from spatially interleaved patches, followed by per-material texture/alpha/depth and draw-count inspection of the affected batch. No geometric offset, disabled depth test, removed light material or emulator-specific workaround is justified by the current evidence.
