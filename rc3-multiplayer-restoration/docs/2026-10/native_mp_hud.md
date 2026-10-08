# Original PS3 multiplayer HUD sources and Vita adaptation boundary

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

2026-10-07, read-only static analysis. Sources: local PS3/Vita ELF, linear disassembly pickles, both English locale tables, current plugin native UI helper declarations. No source edits, build, deployment, or visual verification.

## Weapon level is an authentic MP feature

Retail MP has **V1/V2 with progress to upgrade**. This is not campaign V1..V8 XP, despite similar presentation. Active weapon feed `0x3377E0..E8` calls `0x2D07F0(weapon_id,owner)`:

```
if (owner.upgraded_bits & (1 << weapon_id)) {
    text(0x2000A, localize(0x18B9)); // V2
    progress(0x20009, 1.0);
} else {
    text(0x2000A, localize(0x18B8)); // V1
    progress(0x20009, clamp(owner.byte_1B54[weapon_id] / 3.0, 0, 1));
}
```

The text IDs were decoded from both the PS3 level39 English table and Vita global English table with `tools/rc3_locale_dump.py`; V1 and V2 remain in Vita. The divisor is the exact float1/3 at `0x2D07E4`.

Producer `0x34443C(owner,kill_event)` is called by the local killer branch of kill scoring `0x335C30` at `0x335CC8`. It reads signed weapon byte event+3, excludes -1 and10, ignores already upgraded weapons, and if victim byte+2>=0 rejects same-team victims. It increments `owner+0x1B54+weapon_id`, and on exactly3 invokes `0x8C05DC(owner+0x1AF0,weapon_id)`. Another weapon9 event path calls this at `0x3453F0`; its full event origin is outside this pass. Therefore the normal evidence is qualifying weapon kills, not damage XP. Reset at `0x3446D8..` clears ammo/progress arrays. Do not increment for hitting crates or dealing arbitrary damage.

The current retained Vita campaign feed `0x812115DC` instead writes campaign XP to widget`0x20007` via `0x81215960` and V1..V8 strings to `0x2000B` via `0x8120BAC0`, then re-shows text via `0x8120B8F0(id,1)` every update. Those IDs belong to the campaign page2 definition; **PS3 MP page2 uses a different constructor and different IDs**. To adapt the current display correctly, override the campaign feed's source with plugin-owned MP progress/upgrade state after native feed, or use a narrowly guarded replacement of that feed. Suppression is appropriate only as an explicitly unsupported temporary state, not on a claim that MP had no upgrade indicator. A truthful initial state is V1/0 progress until actual qualifying kill events exist; displaying V2 must also be consistent with real weapon behavior/capacity rather than cosmetic alone.

## Native screen inventory

| Screen | Getter | Create | Update | Group / root |
|---|---|---|---|---|
| MP weapon/ammo | 0x2D01F8 | 0x2D0D48 | 0x2D20F0 | 6 / 0x20000 |
| MP player health | 0x2D4438 | 0x2D49D8 | 0x2D5028 | 7 / 0x90000 |
| Shared Siege/team status | 0x2D2518 | 0x2D2AB0 | 0x2D39D8 | 0x19 / 0x70000 |
| Tactical map | 0x2D55B4 | 0x2D5D30 | 0x2D7748 | 0x17 / 0x50000 |
| Directional nearby-player radar | 0x2D8608 | 0x2D8AC0 | 0x2D9F18 | 0x15 / 0x30000 |
| Score/status text | 0x2DA984 | 0x2DADA0 | 0x2DB918 | 0x18 / 0x60000 |

All are PS3 code addresses, not callable Vita functions. MP initialization queues distinct per-view screens and the shared status screen. Do not register a second page2 into a context already owning the campaign page2 without resolving ID/group ownership.

## Player health: percentage, not raw health

`0x2D4750` is the health value producer used by create/update. Current context chooses an owner pointer cached by `0x2D4398(duration,owner)`. At `0x2D4798..B8` it computes `int(owner.current_health * 100.0 / owner.max_health)`, using floats +0x2568 and+0x2648 and exact100.0 at`0x2D4730`. It decomposes this into units/tens/hundreds:

| Widget | Purpose | Native construction |
|---|---|---|
| 0x90001 | border/background image | logical atlas0x53 |
| 0x90002 | companion image | logical atlas0x52 |
| 0x90003 | units digit | glyph base0xED1C + digit |
| 0x90004 | tens digit | glyph base0xED1C + digit |
| 0x90005 | hundreds digit | glyph base0xED1C + digit; hidden at<100 |
| 0x90006 | additional colored health element | image/glyph-like widget; exact role not named |

The constructor binds atlas0x52/53 at`0x2D4ACC/EC`. Digit updates are `0x2D4874/88/9C`; hundreds visibility at`0x2D4920/74`. A plugin percentage must use a validated semantic maximum, not guess that raw MP health itself was100. Subsequent constructor trace proves default15.0 at`0x33A6D0/D8`; spawn packet+0x44 can replace both current/max. Retained Vita local current/max addresses and exact Base health/data conversion corrections are in `base_health_feed.md`. Guard max>0 and finite values before formatting.

## Siege base health and node ownership

Shared status creation builds page7. Feed `0x2D23C0(duration,ratios[2],damage_flash[2])` stores ratios at`0x1359928/2C`, flash at`0x1359930/34`, then shows root. Callsite `0x338050` passes duration10 and two arrays.

Siege branch of `0x3374A0` (identified by mode setting+0x240==0 at`0x337CD4..E0`) builds those arrays at`0x337D20..E98`. Team row data under coordinator pointer `[0x13DFB34+0x20C]` supplies current at row+0x128, max at+0x108 and latest value+0x148; `0x337E30..40` divides current/max and clamps0..1. These are PS3 coordinator fields, not direct Vita Base Computer pvars. The Vita adapter can instead calculate equivalent ratios from its own authoritative base health, initialized from valid authored basepvar+0x34 and updated by its proven damage state machine.

Render update clamps two published ratios then scales colored meters:

| Widget | Meaning / source |
|---|---|
| 0x70004 | team0 base meter, ratio`0x1359928`, scale call`0x2D4154` |
| 0x70005 | team1 base meter, ratio`0x135992C`, scale call`0x2D41B8` |
| 0x70002/03 | status frame images, atlas0x61/0x60 |
| 0x70013/14 | alternate compact frame images, atlas0x90/0x91 |
| 0x7000B..11 | node ownership segments, colors derive team counts |
| 0x7001B..21 | alternate layout's ownership segments |

`0x2D2758` derives team node counts from coordinator row+0xA8 and node count+0x1F4. `0x7000A` is a separate mode/variant-dependent meter at`0x2D403C..F4`; do not conflate it with either base-health meter. The status screen changes composition for mode and view count, so a one-view adaptation should not claim split-screen parity.

## Tactical map versus directional radar

Tactical map getter`0x2D55B4` builds root`0x50000`, five child groups, map widget`0x50006`, and marker pools. Constructor gets map renderer singleton through`0x319820` (returns`0x13A6DD0`), binds it to per-view resource wrapper`0x2DF1CC(0)` with`0x2DF5D0`, and assigns that wrapper to widget+0x50 at`0x2D6168`. Thus the background is a renderer/resource object, not merely an ordinary atlas image. Its Vita equivalent and completed MP level44 background payload are not yet proved. Reusing a level-select thumbnail would be a different representation.

Concrete marker resources from construction:

| IDs | Construction evidence |
|---|---|
| 0x50009 / 0x5000A | paired map markers, glyph0xED33; world projection`0x2D5A08`; rotation calls`0x2D6510/66C0` |
| 0x5000B..12 | eight-marker pool, glyph0xED34 |
| 0x50013..1A | eight-marker pool, glyph0xED35 |
| 0x5001B..22 | eight-marker pool, glyph0xED36 |
| 0x50023/24 | status text IDs0x12A5/12A6, initially hidden |

Do not label marker pools as a specific object family without finishing update-source tracing.

Projection `0x2D5A08(moby,&u,&v)` reads Moby world+x/y at+0x10/+0x14. It selects a32-byte bounds row at`0xC4EE80` by level modulo10 (out-of-range remainder>6 becomes0). For level44 row4 the exact floats are:

```
x_min=610.906982421875; x_max=903.8629760742188;
y_min=199.5590057373047; y_max=478.5150146484375;
u=clamp(0.8*(x-x_min)/(x_max-x_min)+0.1,0,1);
v=clamp(0.7*(1-(y-y_min)/(y_max-y_min))+0.17,0,1);
```

Use actual converted-level coordinate agreement before applying these to Vita. Constants are at`0x2D59EC`; bounds are a game-specific source, not inferred from screen pixels.

The separate page3 directional radar (`0x2D9F18`) uses local camera/hero orientation, world differences to up to8 active owners, team colors, range/fade and heading rotation. Widgets`0x30004..0B` are player markers, and frame images`0x30001/02/03` bind atlas0x2F/30/31; additional frame images`0x3000D/0E` bind0x24/23. This should not be confused with the world-bounds tactical map.

## Retained Vita rendering API

The plugin already declares and uses native Vita container0x81689C68, rectangle0x8120D3B2, image0x8120D1DC, text0x8120D27C, child attach0x8120C76C, group attach0x8120C4D2, group destroy0x8120C6C6, material0x8120BD04, visibility/flag0x8120B620, position0x8120B03A, scale0x8120CA76, color0x8120BC50, localization0x81103294. These are stronger implementation choices than introducing a new renderer. Native per-widget visibility convenience is0x8120B8F0; XP extent helper is0x81215960.

Vita logical atlas IDs for the new MP health/base/map frames require resource lookup/visual verification; a PS3 logical ID alone does not prove matching Vita art. The older retained named constructor0x812400A0 proves campaign BackAmmo/OutlineAmmo/WeaXP/AmmoText/AmmoIcon and quickselect names, not every MP asset above. Start with correctly sourced native percentage and base ratios, then prove material binding before claiming original frame art. Use unique plugin page/group IDs and the already validated context0 lifetime; no guessed PS3 owner overlays or global multiplayer flag changes.
