# Player turret10C2: verified research, implementation pending

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

## Independent idle/entry audit, current correction

The proposed nearest-player idle tracking is not supported by the original10C2 code. PS340390..4076C (states1/5) performs admission and lowering, without computing a player direction or writing turret yaw. Generic entry37FC48 loops players and checks health, incompatible states, occupancy, team restrictions and the entry cylinder, then shows prompt08C5 and requires fresh Triangle. This is admission, not a nearest-player turn controller. Type2 registration40274..40298 supplies only its reset callback to37F394; the optional per-frame callback at table+10 is null. Generic global manager381A78 calls damage, replication and entry helpers, but does not supply an idle player-facing direction. Turning in state3 at409D8..40A0C approaches the already assigned remote occupant's replicated manager+208 yaw. Mounted2/4 use the occupant's aim context. Do not add synthetic nearest-player tracking to these mountable turrets.

Original presentation states at Moby+20:

|State|Proven behavior|
|---|---|
|0|Initialize50HP, floor solve, capture original pose, start at homeZ-1, enter1|
|1|Unoccupied/admission and lowering toward homeZ-1|
|2|Local occupied rising toward homeZ; aim/fire/seat continue during rise|
|3|Remote occupant pose interpolation, including replicated yaw and joint pitch|
|4|Steady local occupied aim/fire/seat|
|5|Lowering branch without state1 admission work|
|7|No turret-specific work before shared smoke/effect tail|

The scoped correction in `rc3_arena_turrets.inc` now mirrors40700..40764: lower only in idle1/5 and only while abs(z-homeZ+1)>.01, using retained8118C16E with original2*dt²/2*dt rates. Rising2 keeps the original6 rates. After that frame's aim/fire/seat work,4097C..409A4 compares remaining absolute height against the rise speed and enters steady4. Steady4 no longer redundantly invokes the rise solver. Existing guarded Triangle mount and exit remain. No idle yaw behavior was invented and no main source was edited.

Damage/destruction/respawn are separate shared-manager responsibilities, not restored by this presentation change:37F4E0 reads real damage events, updates manager health, handles allegiance/occupants, explosion and Moby+BC lifecycle values9/10/11; global381A78 handles hidden/waiting7/8 and respawn/reset. Moby+BC values must not be confused with the turret's Moby+20 states above. Actual target damage, network manager authority, original entry prompt and floor snap remain incomplete. No damage fixture was used.

Strict full-TU syntax validation passed with -O2 -Wall -Wextra -Werror. Include SHA256 F3504D24D460C42BEE6C2371B8421269A0451750423AB9189DC2B118345D51C3. Runtime lowering/rising/steady4, dismount and reentry remain to be checked by the parent. Saved evidence:turret-idle-ps3.txt, turret-entry-manager-ps3.txt, turret-manager-frame-ps3.txt. Older sections below retain their historical status and are not the latest acceptance record.

2026-10-07. Parent owns runtime testing. No turret source integrated yet; reprioritized respawn regression.

PS3 update40108 is stripped Vita812ED866. Two authored level44 class10C2 turrets. Vehicle registration37D2AC and PS3 manager ownership are absent; do not synthesize a PS3 object layout.

Retained exact primitives:
- PS31508E0 -> Vita810F93A8: aim context initializer(ctx, position, collision-owner, yaw float, pitch float). Original turret context is pvar+200, full extent150. Uses original native frame scales.
- PS3152038 -> Vita810FA7BE: aim controller(ctx,pad,position,zeroVector,position,controlStyle,float1). Native pad pointer global81815590. Context+40 yaw/+60 pitch, +30 camera position, +110 aim point. Audit full ABI and all pointer fields before invocation.
- PS3153290 -> Vita810FBA10: apply camera(ctx,view0). Calls native810CF6E0/810CF72C, which push record type5 if necessary.
- PS3115BBC -> Vita810CF980: camera entry(view,position,orientation,mode3,duration60,0).
- PS3115E80 -> Vita810CFB68: camera exit(view,0), pops stack via810D60A8. Original exit3FFF0 calls this then relocation358DE8.
- PS33FC58 -> Vita812ED9DE: joint articulation. pvar240 -> MobyF8 yaw, pvar260 ->pvar1E0/138/1B8 pitch; native joints2/3 at811977B2. Motion sound handle pvar1F4 validated nativeowner. Final811948F6 forms pvar30 transform from original orientation and currentorientation.
- PS3432CE8 -> Vita812CA942: exact EA7 projectile ctor; alloc classEA7,pvar80. Native signature integerargs(owner,velocity,muzzle,flags0,networkId-1,type1,team), floatdamage3. Stores pvar10 owner,14damage,2Cflags,30networkid,34type. Full safe resource validation still needed.

Original constants: camera local offset(0,0,4.5), seated Hero local(-.666,0,1.4), entering seat(-.6,0,1.5). Original bullet speed75*native time scale, damage3, cooldown integer8.5*native frame scale, alternating barrel joint0/1. FOV normal63.6deg/zoom30deg. Native joint query PS31FA700 mapping pending.

Original entry/exit is generic manager37FC48. Living player, living/unoccupied vehicle, no incompatible player states or objective/collision exclusions, authored team eligibility. Turret flags17100008 select cylinder playerZ in[turretZ-2.5,turretZ+3], XY squared distance<8. Prompt08C5 then fresh internalTriangle bit10 at controller+A4. Occupied exit uses same edge after30.5scaled frames; also on death. This is not a radius-only automatic mounting behavior.

Integration approved in principle by parent: early service before ordinary owner-chain readiness/recovery, ownership predicate suppressing repair/manualHero while native camera owns type5, release before transitions. Exact callouts still require coordination. Native type5 intentionally invalidates arena_owner_chain_valid; do not try to repair ordinaryrecord while mounted.

Remaining: entry capture snapshot/lifetime validation, native aim context pointer fields especially ctxE4 targeting table, exact projectile resource validation, joint query ABI, original dynamic rise/lower motion/contact, camera stack teardown proof, faithful control and mount validation. Do not report turrets working from this note.

## Additional verified mappings (node regression temporarily prioritized)

Actual level44 turret objects185/186, class10C2, pvar864 bytes (360hex).
Authored positions(707.684937,291.259064,330.229889) and
(802.989990,387.030975,330.229889). Pvar initially nonzero only health relocation
00=70,08=30,7C=1,80=.5,98=7FF,A0=1,A4=01000000; no initialized aiming or
joint-controller metadata is assumed.

PS31FA700 joint-world-matrix query maps exactly to Vita8117A414(moby,joint,
outMatrix64): both call one-joint transform, scale translation by Moby2C,
multiply MobyC0 basis, add Moby10 position. This provides original alternating
barrel0/1 muzzle matrices after validated joint resources.

Aim contextE4 is a CALLBACK, not a targeting table: Vita810FA2B6 checks pointer,
810FA2C2 BLX(ctx), else falls back to retained generic targeting. PS3 BE02A0 is
a function descriptor whose entry is343830. Full MP target allegiance behavior
still needs a mapped callback/port; do not treat a PS3 descriptor as Vita data.
Original context setup at40530..5F0 sets pitchlimitsB4=1.04719755,
B8=-.87266463, maxdistance120=120, cameraOffsetC0=(-6,0,0,0), E0=1 or9,
E2=player aim flags, E4=343830 callback, view12C/player138. Native initializer
810F93A8 alone does not initialize these additional pointer/flag fields.

Original turret virtual owner state92 request is later checked as low-level
owner19E4==31 (400800/4024). Vita low-level31 constructor81148584 exists; agent
confirms state31 dispatcher goes to common tail, not a Hovership-specific
joint path. E890 classifier does not recognize10C2, so publishing a fabricated
Hovership attachment is not authorized by this evidence. Mounted pose uses
original turret basis*seat offset in3F668, separate from generic vehicle.

## Initial player-turret adapter (review pending, not deployed)

`rc3_arena_turrets.inc` now implements the local static10C2 slice: exact
objects185/186 and864-byte schema, original50HP/lowered idle initialization,
manual fresh Triangle admission within original cylinder, Hero31, original
mode5 camera with native saved-state+280 ownership, original aim context,
joints2/3 articulation, original seat transform(-.666,0,1.4), rising/lowering
profile, alternating muzzle0/1, retained EA7 projectile constructor with
speed75*dt/damage3/cooldown8.5frames, original bit4 zoom63.6/30degrees and
30.5frame delayed Triangle exit. It never publishes a fake PS3 manager or
Hovership attachment pointer. FOV11D130 maps exactly to810D554A, with integer
args(view,duration,mode) and four VFP floats.

EA7 native collision path is present:812CA638 ray,812CA6E6 constructs damage
from pvar14, MP sets type10001 at812CA720 and dispatches native radius1 damage
through8108B404 at812CA75C. No811B1A46 gate occurs in this path. Networkid-1
is the constructor's original offline argument; no fabricated player handle
is written. Runtime actual firing and accepted damage remain unverified.

This implementation deliberately leaves aim callbackE4 null, using retained
geometric aiming/collision query. Full MP team-aware aim-assist343830 is not
ported. Other limits: authoritative multiplayer vehicle registration,
network/projectile attribution, automatic turret damage/destruction/respawn,
original interaction prompt and MP turret-specific reticle are not restored
by this slice. Automatic defenses are separate classes/node groups, not these
two player turrets. Do not describe the whole turret subsystem as complete.

API for parent integration: arena_turret_owner_valid(state,hero),
arena_turret_active(), arena_turret_near_interaction(hero),
arena_turrets_service(), arena_turrets_release(). Owner predicate is independent
and nonrecursive, accepts only exact captured camera, saved original player
record+70/state+140, current scene/code/Hero and native31. Include after
vehicles (requires arena_vehicle_active). Main integration is parent-owned.
Parent has approved the proposed hooks in principle; no canonical main turret
hooks have been added by this agent. Strict derived full-TU compile passed
before final small model guard; final recheck/review next.

## Final pre-integration validation

Strict derived full translation unit compiled with -O2 -Wall -Wextra -Werror,
including final model guards and guarded partial-mount rollback. Independent
review confirmed the EA7 constructor ABI. Mount now preflights the exact free
camera record and joint-controller ownership before changing Hero state. If
post-push ownership validation fails, rollback checks the exact camera and
saved +280 state independently rather than calling the same failed predicate.
Lifecycle release is explicitly required before native scene teardown; stale
code/span/Hero/record identity prevents calls after destruction.

Additional fidelity limit: PS3 initialization40248 calls floor solver223BF0
before capturing the resting position. The current bounded adapter uses the
authored resting Z and the original -1 lowering; this ground snap has not yet
been mapped. The ordinary solver branch casts from authoredZ+.5 toZ.01 with
mask2, ignoring the turret, and copies a successful native hit position; a
separate world-mode branch exists. Do not substitute an unproved helper or
claim full initialization fidelity. Runtime mounting, pose, aiming, firing,
exit and reentry still require validation. Parent owns main integration.


## First runtime40F55 and resource correction

Original camera mounted successfully through native Hero31. Parent observed
missing reticle and uncertain aim movement; turret is not complete. EA7 firing
was blocked by an incorrect collision-resource guard. Independent asset audit
proved level44 EA7 model row49 offset006D6790 has mesh+0=70 but collision+10=0.
Corrected primary class/count/bound/descriptor validation to require relocated
mesh+0 and exact native wrapper812CA4A9 (registry810A0090), with no collision
requirement and no unrelated supplemental fallback. A638 is a downstream
update function, not the registration callback. Runtime firing still pending.

Triangle exit popped the camera, but snapshot64 remained Hero31; no successful
dismount claimed. Added one log per exit before/after relocation, independent
of the capped ordinary turret log budget, to identify animation/camera guards
and native state/category rejection. Native exit permission is under review.
Reticle resources and aim-control parity are the next required slice.

Original primary turret sight restored through native display queue: PS340B84..D78 calls124CF8, exact retainedVita810DB2A4. Native render810E5F52 already consumes810DB426. Queue(view0,turret,color,NULL,logical21,mode-1,multiplicity4; scale1,angle0,angleStep90,x.5,y.5,width40,height40) uses original color600FFF0F belowabs(focus)<.9, else600F0FFF. Guard validates owned mounted turret, viewfield1FC0, displaycount<14 and rawHUD texture map/entry. Primary art is authentically centered; no arbitrary overlay is drawn. Original projected secondarylogical26 needs validated targetpvar28C center811AE5A8 and lockfocus, so team-awaretargetfeed remains incomplete. Runtime reticle/aim/shoot/exit acceptance remains pending.

C64E runtime: turret364mount displayed original green sight;365 fullRightX255+Circle rotated world strongly;366 Circle+RightY0 rotated downward and showed blue muzzle energy. Primaryreticle and horizontal/vertical nativeaim are now observed. Earlier RightX155 was below the original flags9 controller fallback threshold:810FAEAC..BC compares stick magnitude squared against.25 and uses D-pad when below.

367 exit diagnostic proved current49/camera819D67C0/expected819D6710/animation1. Static810CFB68 calls810D60A8, which only marks record+7E1/+7D0; release is asynchronous and does not immediately change currentpointer. The false immediate-pointer equality skipped native relocation and cleared ownership. Corrected exit first validates animation+original firstfree6710, then accepts the same exact owned camera chain after release (or already completed ordinary destination) and invokes native relocation. No forced state or camera pointer assignment. Separate8-shot diagnostics report actual constructor return, bounded Moby/class validation, muzzle, velocity, target,yaw,pitch. Actual exit/shot result validation still pending.

47DD runtime: projectile visibly left barrel in screenshot390; native constructor returned valid-looking dynamic pool pointers879A52C0/879A66C0, alternatingbarrels0/1. Exit391 passed49->0 restart2/category0 at707.176,290.829,331.557. The first shotdiagnostic erroneously required dynamicprojectile within authoredstatic Mobyspan and printedclassFFFF; corrected bounded observation validates returned alignedpointer and exact liveEA7 descriptor beforeclass read. No firing behavior changed. Actualtargetdamage still not independently tested.
