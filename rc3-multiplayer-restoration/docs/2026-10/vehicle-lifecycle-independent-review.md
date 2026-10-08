# Independent vehicle lifecycle review — 2026-10-07

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

Reviewed `rc3_arena_vehicles.inc` SHA256
`3224483D3CDB979B161A731AEC3A1976C2EC66C5ABD37238134AD813FAA455CF`.
Read-only review; no deployment or runtime test. No static blocker found.

* Original PS3 ground helper37F3D8 uses authored XY, Z+10 to Z-10,
  flags4, ignored ship and final argument0. On miss it returns the lower
  endpoint; caller3117C adds1. Draft matches, including the miss behavior.
* Original spawn382124..164 queries home with radius4.375, mask1, no ignored
  object/event. Only count0 or count1/class1981 permits spawn. Vita
  8108B404 ABI consumes position r0, mask r1, pointer r2/r3, radius s0.
* PS3 382168..222 restores all four XYZ/Euler words before invoking the
  registered reset. 382248..29C then clears hitA8, restores collision98,
  clears flags41 and setsBC0. Draft preserves this order.
* Retained reset812DF06C respects the MP flag: campaign proxy/resource
  branches are skipped. It zeros velocity290..2BC, resets native ammo and
  timers, writes current Z to368 and current position to420..42C. Thus
  subsequent passive collision uses the newly restored home position.
* Exact authored node/pad/ship linkage and current authoritative node team
  gate capture acknowledgement. State8 remains hidden until a valid capture;
  state7 remains hidden while clearance is occupied. No proximity unlock.
* Original driver entry clears fixed-team400; the draft clears its private
  equivalent on successful boarding. Captured parked tint and neutral
  dismount therefore have distinct ownership.
* Passive812E0398 is ship-only and internally leaves r1=pvar before calling
  collision812DF684. The private synchronous passive scope safely supplies
  count0 only for exact validated unoccupied authored ships. Ordinary calls
  retain their arguments. All incoming count reads were audited: full count
  only atE02F6/E0302; low byte only in the SP restoration tailE031A.

Remaining acceptance: fresh scene shows no ships before capture; actual node
capture spawns its linked ship only after clearance; home Z is on the pad;
unoccupied ship settles; boarding, flight, shots and exit remain functional;
repeat scene entry has fresh private state. Damage/destruction/respawn and
AI/remote occupant behavior remain separate unfinished systems. No invented
damage fixture is used to validate them.
