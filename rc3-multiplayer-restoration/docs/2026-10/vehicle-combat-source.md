# Vehicle damage and destruction: read-only source checkpoint

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

2026-10-07. Implementation remains unchanged; capture/ground/admission runtime takes priority.

## Real hit reception and health authority

PS3 manager37F4E0 gets GetHitEvent(ship,-1,0) at37F528..52C; retained Vita equivalent is81189B0A. Nonzero event attacker+20 is tested against driver2D8 and passenger2DC through362890; a rejected friendly/self source clears shipA8 and returns at37F59C..5A8. Empty vehicles bypass occupant allegiance checks. This is more specific than comparing a parked ship's capture team.

PS3209438 maps structurally to Vita81189E74(moby,event), returning float in s0. Both use receiver metadata from11C244/810D4A08, recent attacker+18, timer+1C and event+20/+28/+2C. Repeated-source cooldown is60.5 scaled frames for eventkind9, otherwise10.5; stale attacker bookkeeping clears after120.5. The retained MP branch stores attacker classificationFF. Special hit masks100000/200000/400000/10000000 may update target status component pvar+10. A future adapter must validate this native receiver metadata, not merely call with an arbitrary Moby or replay raw damage.

At37F5D4..624, only local authority processes real damage: empty ship requires sessionhost flag300; occupied ship requires local driver or passenger byte1A77. At37F628..658 event+29>=3 multiplies damage2.2 unless attacker class15A5. NewHP=currentMPhealth-damage. EventF carries integer truncation of newHP (37F6C8..DC), not a raw float subtraction. Hovership reset29F68..94 sets real manager current/max30C/310 to60; campaign pvar30/34=150 is unrelated and must not be exposed as restored MP health.

EventF receiver38269C..778 locates exact manager by networkID, converts payload integer tofloat, rejects non-decreasingHP, calls the type-specific hit callback through registered table1464998+type*28, then stores manager30C. The hitcallback target is not yet mapped. Accepted events must be consumed once; native ordinary campaign damage routine812E1F1E is not an equivalent substitute.

## Death authority and effect sequence

Health<=0 requests event6 once through manager328 guard (37F754..7D0). Host receiver382834..92C turns6 into broadcast7 with synchronized deadline=currentframe+globaldelay. Event7 receiver382930..9AC requires BC0 then setsBC9 and manager2E8deadline. Alternate eventE setsBC11 with180.5-scaled-frame countdown at382780..82C. A local port must reproduce the authoritative transition, not wait on a nonexistent network queue.

37F7E8 clears A8 every serviced damage frame. BC9 waits until its absolute deadline; BC11 waits timer<=0. At37F82C it hides collision98 and flags34|41. Driver/passenger destruction handling updates attribution and invokes original player transition/state39 or proxy/ownerdeath flags depending vehicle flags. This must be reconciled with current local Hero attachment ownership; a normal dismount is not equivalent to driver destruction.

37F990 onward prepares destruction effects using normalized manager velocity*5 and worldposition. BC9 invokes native explosion435C8 and debris228F08 with original colors/counts; BC11 uses2289E8 alternate debris. Vita equivalents/complete call ABIs remain unmapped in this checkpoint. At37FBDC..BEC it setsBC10 and clears age96. Manager38232C..36C waits180.5scaled frames, entersBC7, restores configured respawn countdown2F4 and clearsage. Hovership configured interval is3600.5scaled frames, then the already restored exact spawn-clearance/reset path can apply.

## Implementation dependencies still open

- Validate and invoke retained receiver metadata/damage getter safely; establish event source attribution for current native weapons, including self-owned projectiles and team routing.
- Map original Hovership type-specific hit callback and native destruction/debris ABIs.
- Restore local driver death behavior and detach ownership without accidental ordinary respawn or camera reuse.
- Keep private authoritativeHP60 and timers separate from incompatible PS3 manager fields; never fabricate a manager pointer.
- Verify with actual native collision hits and real destruction/respawn, not damage fixtures.
