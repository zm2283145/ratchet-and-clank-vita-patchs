# Swingshot wheel selection and automatic equip — original PS3 evidence

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

2026-10-08; read-only local primary executable analysis. The user's memory is correct: multiplayer Swingshot is both manually selectable from an alternate wheel page and automatically requested after valid target acquisition. These are separate paths. No game source or device state changed.

## Alternate page and exact entries

`3382B0(owner)` rebuilds eight records of1Chex bytes per player inC57F3C (player strideE0). C582CC[player] selects the page. Zero produces normal `[1,5,4,7,2,6,3,9]`; nonzero produces:

| Direction/slot | Entry | Icon | Admission |
|---|---:|---:|---|
| Up0 | Swingshot11 | EABE (definition+B*80+12) | owner1AF0 &0800 |
| Upper-right1 | Holo Shield12 | ED30 (definition+C*80+12) | owner1AF0 &1000 |
| Right2 | Command-2 | ED49 | Original unconditional command |
| Lower-right3 | Empty0 |0| No entry created |
| Down4 | Command-4 | ED4C | Original unconditional command |
| Lower-left5 | Command-1 | ED3A | Only owner1A74 nonzero |
| Left6 | Command-3 | ED4E | Original unconditional command |
| Upper-left7 | Empty0 |0| No entry created |

Command names use locales1357/1359/1163/1358 respectively (339BB0..BF8). Exact actions at339154..1B4: -1 sets owner1A74=2; -2/-3/-4 write2/1/0 toD991C4[player]. They are not extra restored weapons. Their complete gameplay semantics are outside this audit; do not enable them or Holo on the strength of wheel art alone.

Positive selected entries are real equipment selections:339118 loads record+18;3391B8..BC calls36506C(owner,id).365070 publishes owner1A7C. Gadget11 is not filtered out. Its definition byte8=0 means it does not enter the ordinary recent-weapon list, while still being selectable from this fixed equipment page.

## Page input and release

Wheel init338540 and frame338760 both test controller+C0 against `(248BAC(8,playerID) | 2)`.248BAC is a control-remapping helper, not action-number lookup: in default mode input8 is unchanged; alternate configuration maps8 to2. Consequently the exact default page modifier mask is **0A**, and the alternate-control mask is **02**. This is the game's right-shoulder pair encoding (R1/R2); the static audit's hard guarantee is the exact masks and remapper, not an inferred Vita button equivalence.

At wheel opening3385D0..610, a held modifier seeds C582CC[player] with native-scaled5.5; otherwise it starts0. During open wheel3388A8..FC, a modifier sets the page counter only when it was0 and rebuilds immediately. Without modifier, while wheel-held bit10 remains present,338914..938 decrements this byte via993694 and rebuilds when it reaches0. Thus the original is a held modifier page with a short release grace period, not a permanent toggle. Releasing the wheel commits the highlighted positive gadget through36506C; no special Swingshot firing/attachment is synthesized by the wheel.

For Vita integration, raw SCE_CTRL_RTRIGGER while holding Triangle is a reasonable explicit port binding, but it is a platform adaptation requiring normal runtime acceptance. Do not confuse the game's internal02/08 masks with Vita SDK button constants. Preserve release quarantine so the modifier does not leak into normal aim/fire when the wheel closes.

## Swingshot name, icon and no-ammo presentation

PS3 row11 atC576A0: held class18DF, display name locale0BA7, iconEABE, byte8=0, capacity+1E=0. The shared renderer uses the same eight-slot radial geometry and selected-name path as the normal page.339730..73C skips ammo for byte8=0 unless gadget12;33975C..764 also suppresses zero-capacity ammo. Therefore Swingshot shows its original localized name and icon, **no numeric0, red empty marker or invented infinity counter**.

Vita's semantic counterpart is native gadget11/class00D0, not PS3 class18DF. Reading the proper RW ELF segment (do not extend RX file offsets through the segment gap) proves native definition81809500+11*F0 has classD0 at+10, glyphEABE at+38 and name0BA7 at+44. These match the original wheel presentation. Runtime identity-map81816468 is initialized data and must be validated live rather than assumed from uninitialized static bytes.

The retained wheel mesh layers29/28/25/26/27 and pointer2A already used by the plugin can be reused for the alternate page. Swingshot occupies the top/up slot, not a ninth radial direction and not one of the eight normal weapon slots.

## Acquisition and automatic selection

Original player inventory setup33ACA8..CC8 explicitly calls8C0318(owner+1AF0,11,0), followed by14. The inventory reset/init path344704..718 also grants11.8C0488..4C4 sets ownership bit1<<11 once. Because capacity is0, it initializes no ammo; because definition byte8=0, it does not insert11 into the ordinary eight-entry recent-weapon list (8C04F4..4FC). This is default equipment ownership, not proximity-based acquisition or a weapon-crate requirement.

Separately379CBC..D60 and33B654..6AC run target scanner35B520 when already holding11 or when the original MP environment context permits acquisition. The scanner supplies target validity; only a valid result with owner gates clear publishes owner1A76=1. The context excludes the original combination of nonzero floorZ, material-1 and absolute floor distance<=10. It is not simply nearest distance or any visible orb.

3506B0..6F4 consumes that request: on channel0, if not already holding/pending11 and not death category20, it saves the prior held gadget to1AAC and sets requested1A94=11. Ordinary constructor/switch logic owns teardown and equip. The wheel's deliberate selection through1A7C remains distinct from this transient automatic request. Original scanner range/LOS and43/44 attach/release contracts are documented in `hypershot-ps3-chain.md`.

## Safe integration proposal for current source

Current `rc3_arena_weapon_select.inc` is normal-page-only: gadget mapping returns47 at0 and111 at6, root creation requires an owned firearm, details always print ammo, and release calls `arena_weapon_select()` which only accepts those firearm tuples. A UI-only icon addition would be nonfunctional.

Recommended narrow next implementation:

1. Add a two-page state with only the original eight bounded directions. Preserve the weapon page and its acquired-inventory gating. On equipment page expose only top Swingshot11 after exact residentD0/D1 resources, native callbacks, scene/owner readiness and local equipment capability validation. Leave unsupported Holo/commands/empty entries noninteractive; do not suggest those systems are restored.
2. Render glyphEABE/name0BA7 from validated native11 definition. Hide ammo for11. Reuse existing group/mesh and destroy/rebuild or update only this overlay on page changes; preserve pause/map/interaction precedence and child-count bounds.
3. Provide a distinct queued local equipment request, serviced at the validated Hero boundary after modal release. Do not push11 through `ArenaNativeWeapon`'s streamed-firearm path: it is resident equipment, and the firearm service currently rejects non47/111 by design. Native selection11 must use the existing safe constructor/cleanup and availability lease. Preserve previous firearm and existing Square/auto-return behavior; manually chosen11 must not be immediately overwritten by automatic gun restoration.
4. Model default equipment ownership as arena-local capability initialized per scene, separate from acquired firearm bits and setup weapon mask. Do not call81100344 or leaveFDAC+11 set globally: the native acquisition helper writes serializable inventory and quickselect data. Continue the existing synchronous availability lease, extending only as necessary for a validated deliberate selection. Reset pending page/equipment request on death/quit/generation change.
5. Acceptance: open both pages with ordinary controls; correct top icon/name/no ammo; manual11 selection away from an orb builds original model without forced target; automatic nearby equip still works; attach/release/chain remain native; select a firearm afterward with unchanged ammo; pause/map, mounted interactions, death, Quit/reentry and held-modifier release remain safe.

Source snapshots: `swingshot-selection-3382B0.txt`, `swingshot-wheel-dispatch.txt`, `swingshot-wheel-draw-tail.txt`, `swingshot-acquisition-8C0318.txt`, `swingshot-default-grant.txt`, `swingshot-auto-equip-3506B0.txt`, `swingshot-auto-acquisition-379CBC.txt`. A primary-site manual search did not produce a useful original control manual; conclusions above come from local executable code, not web recollection.


Physical-button cross-check: primary [RPCS3 CellPad definitions](https://raw.githubusercontent.com/RPCS3/rpcs3/master/rpcs3/Emu/Io/pad_types.h), Digital2Flags lines111..120, assign08=R1,02=R2,04=L1,10=Triangle,20=Circle. Combined with original248BAC code, default wheel modifier accepts R1 or R2, alternate preset R2. This does not justify changing Vita aim bindings outside the already modal wheel.


## Implemented candidate — equipment page and native request handoff

2026-10-08, source-only; no deployment or runtime acceptance in this change.

`rc3_arena_weapon_select.inc` SHA256 `59573A7A903A4AAC3CC9E60D5FEEDA4EE43BD622BD0010A0BBE49BD7E77E7ABA` adds the held Vita right-trigger equipment page. The normal eight directions and existing N60/Flux ownership checks remain. Equipment page exposes only top11 using the live identity-mapped D0 definition, glyphEABE and locale0BA7; all seven other directions remain unavailable. It creates no ammo text/update/color for11. The original native mesh graph is rebuilt only when the page changes, retaining the16-child bound. Modifier release uses `trunc(native818155B4 * 5.5)` ticks, decremented once while Triangle remains held; wheel release keeps the current page for selection. Invalid/nonfinite scale cannot create an equipment page. Input quarantine includes the modifier and stick until neutral. This is a Vita binding adaptation of PS3 right shoulder, not an additional permanent toggle or inventory page.

`rc3_arena_traversal.inc` SHA256 `47E60D8D1D0593F25884DB20D1914F075E4C09E4DE437D6FF2ECA6CE7DB27441` supplies separate arena-local equipment capability and pending request. Capability requires validated live MP44 single-owner scene, living Hero, same bound authored target cache/span, installed availability support, exact resident D0/D1 models/callbacks and live11 definition identity/glyph/name. It does not require a selected/valid anchor and does not manufacture one. Queuing changes only private Hero/span/request fields. Existing `before` and release paths discard requests on death, ownership/resource/generation changes and Quit. Explicit firearm or Square priority also cancels the private queue. A modal/quarantine delays consumption rather than admitting native selection while input is neutralized.

### Retained manual contract and interrupt-safe completion

Fresh retained listing `swingshot-native-selector-full.txt` proves:

- Native wheel81154696..69E stores selected gadget in81A0F4A8. Following81108518 mutates campaign recent-weapon ordering and is deliberately omitted; it is not selector admission.
- Selector811132F6(slot0), after its native guards, reads F4A8 and at811139BE..DE publishes requestedF4C4 and selectedCE88. It retains original definition+20 readiness bookkeeping and teardown.
- F4FC==0 branches81113844→811138CA before savedF4E0 consumption. Internal return creation at8111374E..52 is slot3-only; later saved read8111397E requires slot1. Therefore a manual slot0 request **and its subsequent selectedCE88==11 / built-or-pending11 continuation** can ignore a dormant evicted saved firearm, but a nonzero actual return flag still requires resident saved value. The continuation condition is necessary after the private queue has completed; automatic11 with selectedCE88 still pointing to a firearm retains its existing saved guard. All built/pending/forced/next/deferred/selected guards remain; no broad residency bypass.
- Native equal-request path81113958..5A→81113A14 clears F4A8. Constructor8111FEAE..FED0 explicitly accepts request0 or request==pending. After our synchronous call accepts pending11 **and** selected11, the adapter completes its still-unchanged owned F4A8=11 store by clearing it immediately. This prevents a death/explicit switch during construction from leaving request11 that blocks a new constructor. It does not clear a foreign replacement. Rejected native calls restore only our still-unchanged11 store to the prior request and keep the private request for retry. No delayed cross-frame inference of native ownership is used.

Publication happens inside the existing `arena_traversal_weapon_stage`, immediately before native selector, after all scene/resource/placement/native-field/Square checks and after modal release. Existing constructor ordering, slot0 private placement clone, native heldD0 callback and availability save/restore remain. No new constructor hook, global FDAC write, ammo grant, save mutation, target selection, F497 publication or forced attachment was added by this manual path. Automatic acquisition remains a separate mechanism.

For independently researched deferred Circle arbitration, existing `arena_traversal_blocks_gun_fallback` now recognizes valid queued manual equipment and applies the native F498 exception only to built9. The unconditional read-only `arena_traversal_equipment_pending()` accessor lets the main arbiter veto firearm fallback even when resource/scene validation would withhold native equipment service.

### Integration and validation

No new service callout is needed: existing traversal `before`, `weapon_stage`, and `release` own the lifecycle. Selector include declares its three later-defined helpers (`equipment_available`, `equipment_queue`, `equipment_cancel`). Main's deferred Circle integration requires only the forward declaration `static int arena_traversal_equipment_pending(void);`; emulator_compat added it with its main arbitration work. No main edits were made by this task.

New `tools/test_rc3_equipment_wheel.py` SHA256 `4E4FA38BADED59B40B9CC4680390C2631AEEFE812192042E971E0109F8CD26F6` compiles actual page, mapping, details, queue, capability, selection stage and fallback helper source in an isolated32-bit process. Native selector/render APIs are controlled stubs; original instruction sites are separately asserted. It passes held/grace/release behavior, all eight mappings, Swingshot name/no-ammo, normal firearm ownership, invalid ownership/resources/cache/generation/HP, manual resident N60/Flux and wrench after N60 eviction, two subsequent empty-slot constructor frames and two heldD0 placement/callback frames with the private queue already cleared, actual return and other stale-field rejection, modal delay, Square cancellation, synchronous acceptance/rollback/foreign request preservation, inventory/ammo/target nonmutation, and F498 wrench-vs-firearm/no-intent/no-LOS/foreign-target cases.

All seven existing suites also pass after extraction-only support updates where the new helpers became dependencies: pickup, Nanotech arrival, traversal pause, traversal saved selection, surface policy, death/respawn and Circle arbitration. Strict native `-Wall -Wextra -Werror -fsyntax-only` and scoped whitespace checks pass. Existing pickup gameplay source was not edited.

Runtime acceptance remains required: choose manual Swingshot away from any target from N60, resident Flux, and wrench after a firearm stream eviction; confirm original top icon/name/no ammo, original held construction, unchanged firearm ammo, return to firearm and Square wrench, pause/map precedence, death during the short switch, Quit/reentry, and trigger-release quarantine. Attach/release/chaining and physical all-weapon auto-acquisition are separate acceptance items and are not claimed resolved by the wheel tests.
