# Health and Siege meters: exact source and implementation boundary

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

2026-10-07. Local decrypted PS3/Vita binary analysis; exact hardware v124 level44 gameplay readback. This report supersedes the earlier recommendation to initialize guessed plugin HP100 and subtract every GetHitEvent independently.

## Default player health and retained Vita source

PS3 constructor `0x33A3F0` initializes **15.0**, not100. At `0x33A6B8` register r8 receives `0x41700000`; `0x33A6D0` stores owner+0x2568 current and `0x33A6D8` stores owner+0x2648 maximum. `0x33AB28/34` mirrors current into Hero pvar+0x30. Spawn `0x3786D0` can replace both from packet/config `[arg+4]+0x44` at `0x378894..B4`. Thus15 is constructor default, not an assertion about every mode's spawn packet.

Vita retained local current is signed integer `[0x81A0F700]`, maximum signed integer `[0x81816510]`. Native damage `0x81108B92` subtracts and clamps current0 at `0x81108D08..24`; campaign armor/difficulty adjustments occur earlier. Refill `0x8106081C..2E` copies maximum to current. Critical-health helper `0x81108A2E` computes their ratio but **returns a Boolean ratio<=0.2**, not a float ratio. Read guarded positive max and nonnegative current directly for native percentage. Hero GetHitEvent consumers `0x81129104`, `0x811429C0`, `0x81146D40` load event damage+0x2C, convert float to int via `0x81022CBE`, and call `0x81108B92`. UI must not replay this damage.

PS3 health UI itself shows `int(current*100/max)` via `0x2D4750`. Full UI address/widget evidence remains in `native_mp_hud.md`.

## Getter correction and native damage

Vita `0x810D4A08(moby)` returns **the word stored at moby->pvar+0**, after checking moby, pvar and flags+0x34 bit0x20. Instructions `0x810D4A0A` and `0x810D4A1A` prove the extra indirection. It does not return pvar itself. Existing `RC3_VITA_PLAYER_START_WEAPONS_DAMAGE_CLOSURE.md` wording claiming pvar directly is incorrect. Expected Base health record is pvar+0x30; current float is record+0.

Native gadget damage `0x812F1DB4` requires descriptor `[target+0x24]+0x46==5`, target flags0x1000, state<0x80, model+0x98 nonzero, a valid getter result, and currentpositive (`0x812F1E3A..7C`). It maintains its own queue at0x8206BC40 and **subtracts current itself** at `0x812F203A..48`. N60 projectile `0x813C84C4` calls this with gadget47. An independent GetHitEvent subtraction risks counting the same impact twice.

`0x81189B0A(moby,mask,keep)` obtains pool entry `[0x81B58140] + moby[0xA8]*0x40`; 0xFF means absent. It validates event+0x38==moby and mask at+0x24. A matching return does not clear moby+0xA8. Nonmatch with keep0 clears it. Event+0x20 is attacker Moby, +0x28 gadget byte, +0x2C damagefloat, +0x38 recipient. Never retain this pooled pointer across frames.

PS3 Base authority `0x80E680` accepts hitmask0x10000, adjusts damage using `0x209438`, resolves owner via `0x33DBB8`, ignores friendly owner team, accumulates event1 damage and eight attribution bytes indexed owner+0x2638, clamps current to0 and produces destruction event0 or damage event1 (delay250). Main update `0x80EE80` separately handles hit sound/flash and clears hitindex at `0x80F1D4`. Vita counterpart `0x8158E320` is bx-lr. Native gadget health changes do not restore PS3 friendly-fire, network attribution, base destruction, defenses or victory.

## Exact converted asset and team graph

Input `research/vita3k-20261007/hardware-assets/level44/gameplay_ntsc`:

| Authored Moby | Class | Pvar file offset | Relevant fields |
|---|---|---|---|
|22|0x106A MP Config|resolved by converter parser|+0x40=42 blue light, +0x44=41 red light|
|41|0x0CBE Base Light|0x1DDC40|+0x1C=0, +0xB4=178 computer|
|42|0x0CBE Base Light|0x1DDDE0|+0x1C=0, +0xB4=177 computer|
|177|0x1C57 Base Computer|0x1E8C20|+0=0x30 offset, +0x30=float100, +0x34=u32 0x00640000, +0x8C=42|
|178|0x1C57 Base Computer|0x1E8CF0|same health layout; +0x8C=41|

Both BaseLight team fields start0. PS3 `0x40F5F8..0x40F6C0` searches config+0x40 reference array for the current light, then stores the matching slot at lightpvar+0x1C. The Vita initializer is stripped. Resolve the config's blue/red reference slots and require reciprocal computer/light links; do not trust uninitialized+0x1C.

PS3 Base authored maximum is **signed16 at pvar+0x34**, proved by scalar `lhz/extsh` at `0x80E9B4..C0`. The exact converted bundle instead places100 in the high half of its little-endian word (`00 00 64 00`), a mixed-halfword conversion mismatch. The health current float at+0x30 already starts100. The HUD only accepts documented0x00640000 or the correct low-halfword form and decodes a read-only maximum; it never repairs authored memory. Loader must relocate pvar[0] from0x30 to pvar+0x30; this is a runtime prerequisite checked before any meter is shown.

## Implemented separate include

`ratchet-and-clank-vita-pattchs/rc3_arena_siege_hud.inc` provides `arena_siege_hud_service()` and `arena_siege_hud_release()`. Parent owns canonical callouts. Include after pause helper definitions, service in the established main-thread UI service, release before level teardown and module stop. Slots: context0 root slot0x13, group0xD0400, root0xD040B. Rectangles/text reuse native primitives; this is a functional health projection, not a claim that original PS3 atlas frame art was restored. Packed native colors are ABGR: blue0xFFEE8844, red0xFF4455EE.

Guards: running exactlevel44, oneplayer, MP maincontext+C8, validlocalHero, bounded current authored Moby span, unique config, distinct reciprocal linked base/light pairs, nativehealthflag0x20, exact relocated record pointer, positive decodedmaximum, finite current0..max. Current canonical launcher commits only Siege/Metropolis; no selectable game-mode variable exists. If future work introduces Deathmatch/CTF launches, add an explicit Siege-mode guard before calling service.

Every frame resolves source pointers afresh. No current/max writes, callback replacements, hit consumption, effects, destruction, friendly-fire decisions, or victory events are performed. Native gadget eligibility is logged as a diagnostic. A decrease in native current must be observed in the emulator before claiming base damage works end to end.

Failure diagnostic stages:1 arena scope,2 MP context,3 Moby span,4 uniqueconfig,5 configpvar; per team use10..18 (blue) and20..28 (red): lightindex, lightpvar, computerindex, computerpvar, reciprocalreference, healthflag, relocatedhealthpointer, maximumword, currentfloat. Stage30 is duplicate team objects. `detail` reports the relevant raw reference/field where available. Stage16/26 withdetail00000030 means native rewiring did not occur: withhold the meter and repair lifecycle/data conversion separately, never fabricate a pointer inside this UI.

## Validation

Exact readback graph and health fields were parsed using `rc3_vita_gameplay_converter.parse_header/pvar_entries` and checked against the primary binary functions above. A derived translation unit referencing service/release passed Vita GCC `-O2 -Wall -Wextra -Werror`, including the final colors and diagnostic stages. No hardware deployment performed by this agent. Emulator visual layout, root lifetime, current-health changes and hit acceptance require parent runtime validation.

Parent's subsequent emulator run rendered both meters; log `ux0:data/rc3mp/native_menu.log` line1968 records blue100/100 at0x879A35C0, red100/100 at0x879A36C0, **gadget_eligible=1/1**. Thus reciprocal graph, relocated health pointers and native gadget target preconditions pass live. Same run line1982 has Hero current10/max10. No actual Native damage call was present when inspected, so impact/decrease remains unverified. Parent observed BLUE BASE/RED BASE labels touching; labels were shortened to BLUE/RED without moving meters. This small text correction requires visual confirmation on the next build.
