# Hypershot held placement and chaining support audit

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

Read-only support for traversal owner; no main/source edits.

Native selector811132F6(slot0) consumes automaticF497 at8111349C..E4, saves previousbuiltgadget inF4E0 and writes pendingF4C4=11. It retains native selection/mode3/drawanimation logic. Return requestF4FC is consumed at81113830..A2: savedF4E0 participates in restoring pending/current selection, then savedstate clears. Native state constructor8114871A..36 sets returnflag when its saved previousF497 wastrue and currentF497 becamefalse. Therefore a scoped selector service must also cover the native return window; directly forcing a firearm on loss oftarget skips original lifecycle.

Native8112068C sequence is constructor8111FE72, placement8111F3C2(Hero),8111E8D2,8111C89C,81113F34. Manualweaponstage currently suppresses several of these; merely calling theconstructor cannot restore heldD0 placement/fire.

D0 callback812628E8 reads childpointerpvar14, lazily creates D1 at81262942 through81267354, and stores it at81262946. On idle/late gadgetstates it copies D0 bone0worldposition andbasis toD1 at81262AC6..B02. D1 therefore is an actual required asset/controller; a decorative replacement cannot satisfy the native rope lifecycle.

## Exact placement contract

8111F3C2 loops7slots ofstride0x50, each primaryheld at81A0E0B0+slot*0x50, with secondarycells+4/+8 for applicable slots. For slot0, copy Hero38/3C; look up definitionindex81816468[built] thenrecord81809500+index*0xF0 and read attachmentselector atrecord+C. Matrix comesCEB0+C30+selector*0x40; positionCEB0+C60+selector*0x40. This is not simply hardcodedjoint29. It calls8111ED3C(held,matrix,0), then the original normalizedbasis/Euler/flags pipeline. ED3C alone does not implement complete placement.

Cache producer81120740(Hero) ends81120964..76 by calling8117A6F6(Hero,9,table8182E684,out81A0DAE0). Validate that this fresh producer runs before consuming cachedmatrices. The definitionselector mustaddress oneof9matrices. Finite stale memory alone is insufficient.

A fullplacement call is bounded only after validating the exact liveHero/D0 andfreshmatrixproducer plus ALL otherpotentialheldpointercells (primary/secondary/tertiary in7slots); absent auxiliaryslots should be genuinelynull. Do not temporarily zero unrelatedslotglobals to force safety. Otherwise extract the exactslot0 routine or retain a scopedverifiedclone; do not invent genericgunorientation.

## Original MP chaining policy

PS3379CBC..D60 calls35B520 when currentgadget11 or MPcontexteligible and publishes request1A76 onlyaftervalidtarget15EE andnativeinhibition checks. Scanner35B520 reevaluates32nativeanchors everycall, filters flags/range/volume, chooses lowestvalidscore, and performs originalline-of-sight beforemarkingvalid. In state0x2C or eligibleMPcontext, angularthresholds become85degrees at35B638..654. Native retainedscanner currently has documented narrowerangles; this remains a paritylimit.

There is no source basis for a proximity-only teleport or scripted next-anchor jump. Authentic airborne chain behavior should arise from the fresh scanner, automaticselection, D0/D1 retainedcontrol, nativeCircle dispatch andHero swingstates. Runtime must prove attach/rope, release, reacquisition ofnextvalidanchor, return-to-previousgun, death andQuit cleanup.

## Superseding AA8D identity and private slot0 clone

AA8D confirms the native slot2 auxiliary050A is genuinely headerless: class-map/object index255, descriptor/render0, callback0, type23/mode2. This is the allocator's supplemental/no-model path, not an alternate valid model binding. Native fullplacement would pass null descriptor to type23's skin helper and dereference descriptor+18 at8111F2DE. The earlier guarded allowance never admitted this object and is now removed.

Root authorized a private exact copy of8111F3C2..8111FE72. Only CMP8111FE5A changes from outer loop limit7 to1; native math, internal branches and placement calls remain. BL and ARM BLX calls receive ISA-correct preserving veneers. The caller validates all2736 original live source bytes and nativebase81000000, then processes only validated D0 in slot0. It never reads, hides or mutates unrelated held-slot pointers and requires no unrelated050A asset graft. Native source/selector/teardown guards remain; full acceptance still requires actual swing/rope/return/cleanup runtime evidence. See hypershot-native-trigger.md for hashes and complete rationale.
