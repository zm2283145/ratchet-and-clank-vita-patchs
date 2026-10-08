# Original local setup modals: implementable PS3 evidence

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

Read-only research, 2026-10-07. Canonical main unchanged. Raw disassembly is in
weapons-modal-ps3.txt and advanced-modal-ps3.txt beside this report.

## Weapons modal: exact graph and controls

Parent Create Game input93DDA8 row3 calls90C2B8(manager,parent+2D0).
This uses manager+104 modal, copy-in95A6A4, selector28, nested manager loop,
and copy-out95A6CC. The private modal is eight byte values at+2A8..2AF and
selected index+2B0. It preserves edited values on ordinary close; no separate
cancel rollback is present in this wrapper. Constructor9598F8, enter959FA8,
input95A248, leave95A208. Enter pushes resource group00320000.

This resolves the old mapping report's icon uncertainty. These are descriptor
type12 glyph quads, NOT image-atlas IDs. Generic90D90C chooses95E9C8; its native
creation95EB8C calls2C3FA8 with descriptor glyph, and95EC28 uses2C0DB0 to assign
it. Use the already verified Vita rect/material primitive pair used by the
weapon wheel, after resource validation. Do not pass these values to image
sprite constructor8120D1DC.

Exact row-major order (CB0158 label table; locale names checked against Vita):

| Index/mask bit | Glyph | Locale | Text |
|---|---|---|---|
|0|ED32|0AA3|Flux Rifle|
|1|ED2E|00B8|N60 Storm|
|2|ED31|0D31|Blitz Gun|
|3|ED2F|0D32|Mini Rocket Tube|
|4|ED4F|0D2F|Gravity Bomb|
|5|ED2D|0D30|Mine Glove|
|6|EA77|14D4|Morph-O-Ray|
|7|EA69|0038|Lava Gun|

Geometry, decoded from9598D0 constants and CB018C..1A8:
center origin(.502,.505), framewidth.475,height.300,padding.020;
icon extent(.050,.050). X coordinates .338875,.447625,.556375,.665125;
upper rowY=.41166667, lower rowY=.505. This is the exact descriptor coordinate
calculation: x=.502+(.475-2*.020)*columnOffset*.25, where offset=-1.5,-.5,.5,1.5;
upperY=.505+(.020-.300)/3. Label descriptor at(.502,.59833333),extent(.435,.050).
Enter adjusts label width.435,height0 through virtual40; native text flags
and font need reproducing rather than assuming .050 as final font scale.

Enabled glyph color706EC8FF; disabled80404040 (packed native values).
Selection frame is generic90FC18 centered at current glyph, size.075,.075
(1.5*glyphsize), zero offsets; mode arguments0,3,3. Frame artwork is from
original modal resource group32 and needs the same resource resolver audit as
existing lobby frame, not a guessed atlas parity.

Controls95A49C..5D0: left/right wrap WITHIN each row (0<->3,4<->7).
Either up/down flips row preserving column: (selection+4)%8. Native sound3
for navigation. Confirm event7 toggles byte via!old and sound4. In ordinary
local control mapping event5 or6 closes with sound17 and manager selector2C;
Japanese/alternate confirmation flags D9AA34/35 also accept event6/7 toggles.
Map event numbers through existing physical frontend convention (main already
uses Cross row action/Circle commit), do not swap by intuition.

Each nonzero byte becomes an ENABLED bit in PS3 rulesC56D49 during93DC80..CC8.
Session keys4..B store inverse bool(disabled), whereas the gameplay mask is
positive enabled. Keep these distinct. There is no at-least-one check in the
modal: all eight can be off. Exact mask order above is unrelated to native
Vita gadget numbering; N60 is bit1, Flux bit0. This must agree with weapon
availability and loading-strip representation.

## Advanced Options: entry/update correction and data contract

Old mapping report calls92BE70 update; it is actually ENTER (resource group
002E0000). Actual input/update92CA40; constructor92B828; leave92C998;
copy-in92D078, copy-out92D0F0. Manager90B580 uses manager+98, selector0D.
Values must remain plugin-owned; these offsets describe PS3 objects only.

| Row | Locale | Label | Modal field | Parent Create field |
|---|---|---|---|---|
|0|0F41|Vehicles|2B0|2B0|
|1|1628|Nodes|2DC byte|2E4 byte|
|2|1642|Player Names|2B8|2B8|
|3|17F0|Base Defenses|2C0|2C0|
|4|17F1|Unlimited Ammo|2C4|2C4|
|5|17F2|Spawn with Weapons|2C8|2C8|
|6|17F3|Charge Boot Mode|2CC|2CC|
|7|0F52|Frag Limit|2D8|2DC|
|8|162B|Teams|2B4|2B4|
|9|1629|CTF Mode|2BC|2BC|
|10|1656|CTF Caps|2D4|2E0|
|11|18B5|Siege Rules|2BC shared|2BC shared|

Vehicles is INVERTED: checked means field0. Nodes is direct byte boolean.
Player Names/Teams/Base Defenses/Unlimited Ammo/Spawn with Weapons/Charge Boot
Mode display checked when field==1; input normalizes true/false. CTF Mode
and Siege Rules share the same mode-dependent integer, options Normal1658 /
Chaos1659 or Normal1658 / Attrition18B6. Frag limit descriptor0..35 step5,
formatter1328; CTF caps0..15 step1 formatter1657.

Copy-in modal2A8=context0 for this local caller,2D0=parent map selector value,
2AC=parent game mode. Do not confuse these with a Vita runtime rule address.

Constructor geometry: rowX=.3845, width.435,height.050. Rows0..6 Y=
.39388889,.44666669,.49944445,.55222225,.605,.65777779,.71055555.
Rows7/9/11 shareY=.76333332; rows8/10 shareY=.81611115, with mode-specific
visibility. Native enter changes width of rows3..6 to.32625,height0.
Base modal cursor/frame enters using90FC18 with constants1.5,1.5,.455,.035,
.041,.1, native mode0,3,3. Full grouping/header artwork is resource2E.

Enter92BF8C branches on game mode: mode0 presents Nodes, Base Defenses, Siege
Rules; hides Frag Limit, Teams, CTF Mode/Caps. Mode1 presents Nodes, Base
Defenses, CTF Mode/Caps; hides FragLimit,Teams,SiegeRules. Other modes disable
Nodes/BaseDefenses and hide CTF/Siege rows while presenting FragLimit/Teams.
Confirm semantic game enums at parent handoff before wiring; PS3 branch0 is
Siege by this exact visible-row combination, branch1 CTF, other deathmatch.

Siege Attrition selection (mode0 and sharedfield==1) forces Nodes byte=1 and
BaseDefenses field=1, then widgetstate2 (locked). Normal unlocks both with
widgetstate3. Preserve that coupling; independently editable toggle UI would
be wrong. Entry also has context2+game2 team locking, outside local context0.

## Bounded implementation proposal

1. New frontend-only rules snapshot and modal substate, preserving parent row
selection while child owns input. Use original IDs28/0D and layout above with
retained widgets/glyphs. Confirm frame resource namespace through established
lobby art resolver; no invented artwork.
2. Commit edits on close, with a single positive eight-bit enabled mask and
explicit booleans named for behavior. Preserve original row visibility and
Attrition coupling. Keep map/mode fixed if runtime currently only supports
Metropolis/Siege; do not make unrelated mode selection appear restored.
3. Connect each option to the actual arena producer: nodes admission/ownership,
vehicle admission/spawning, base defenses, weapon grants, shot ammo accounting,
Charge Boots stance, etc. Displaying editable defaults without those consumers
is menu reconstruction only, not working match options. Unsupported consumers
must be tracked honestly, not silently ignored.
4. Loading Weapons heading must use locale116D above the original loadout
strip, using enabled mask order from original producer rather than weapon
class order. Its exact widget geometry is a separate loading-screen trace.

No UI candidate was built or deployed for this report. Turret include ready
SHA2562557234F3E073A515FFB97A6C9E37AF8DA9A8FA09A3880CAF21EA794BF72A3AC.

## First modal candidate implementation

New rc3_arena_setup_modals.inc uses original modal namespaces32/2E and five
90F0C0 frame layers (3F shadow+006,3F fill+001,40,3D,3E) at the original draw
parameters: Weapons(.5,.5,1,1,depth.56), Advanced(.6,.6,1,1,depth1.5).
The parent Create Game remains resident in group10 while popupgroup11 owns
modal widgets. Closing keeps the exact parent selected row and mask; cleanup
on frontend exit removes both. Worker only edits requests and mask; native UI
calls stay on the existing UI tick. Full-TU strict syntax compilation passed.

Weapons glyphs/order/navigation are original. Flux/N60 bits0/1 are editable
and connect to the weapon adapter availability/default loadout. Other glyphs
are gray and locked pending real weapon restoration. Parent explicitly
requires keeping at least one supported firearm enabled; this is a temporary
capability constraint, NOT original behavior (original permitted all-off).
Advanced displays original Siege rows and original defaults from93CD0C..50
as disabled native state2 color80808080. It does not pretend to apply those
unconnected settings. Original defaults: VehiclesYes,NodesYes,PlayerNamesYes,
BaseDefensesYes,UnlimitedAmmoNo,SpawnWithWeaponsNo,ChargeBootsNo,SiegeNormal.
These are configuration defaults, not evidence that each arena subsystem works.

Boolean fields are original localized Yes102B/No102C text, not invented
checkbox art: original95D374 allocates native text widgets;95D76C..7BC chooses
these two locale strings. The native text setter is8120BAC0 (already used by
retained minimap). Runtime font/layout and modal frame resource resolution
still need visual validation; no runtime claim yet. Exact generic cursor
outline defaults also need comparison during that validation.


Runtime40F55: original Weapons frame/eight glyphs/cursor appeared, but all
modal text was absent. The helper omitted original text flag0x40 and passed
PS3 descriptor width/zero height through the Vita ctor. Corrected to native
1,1 initial dimensions, visible0x40, and the existing Vita lobby font scale
.425/.85. Original positions/locales/anchors are retained. This scale is a
Vita display calibration; exact PS3 descriptor-to-font mapping is not yet
proven and still needs visual validation. It must not be called pixel parity.

FFDB verified Weapons name and Advanced text now visible. Advanced label overflow exposed a misnamed shared API:8120CB2A toggles widget flag1 as boolean, not left/center/right alignment. Actual text horizontal centering is mode8120D0E8 firstargument, implemented8121017E flag1 and consumed81210560..82 to choose bounds midpoint. Advanced labels/values now request0 (left), centered Weapons name remains1. No descriptor coordinates were shifted. Long-label/value overlap at current Vita font calibration remains a runtime check; original descriptor sizing/autofit needs further mapping if needed.

Runtime135FC still shows Advanced labels centered/overflowing the left popup edge after the proposed mode0 change. That change is not a verified horizontal-alignment fix. Weapons labels render correctly; Advanced containment remains unresolved and requires native text draw/descriptor semantics investigation. Do not call the modal finished from text visibility alone.

## Independent type/anchor/fit correction

The previous diagnosis used the wrong text class. `8120D27C` creates via
`81689D54`, which calls constructor `8120FBC4`: legacy type2, vtable817F69A0,
draw8120FCFA, measured bounds8120FE24. It does not create modern text81210228.
`8120D0E8` checks the modern class before calling8121017E, so its mode changes
had no effect on these modal labels. The unchanged centered appearance is
consistent with that rejected type check, not evidence of a later reset.

The real measured-box anchor API is8120B788. Registry81FC39C8 is populated
with text wrapper8168C395 at8120D78C..98; that wrapper calls8120DF40, storing
horizontal/vertical codes in widget+C bits9..10/11..12. The bounds routine
8120FEAA..FEC8 reads these codes. Horizontal1 puts the left bound at X,2
puts the right bound at X,3 centers. Vertical3 centers. Original PS3
95D3C4..D0 sets label(1,3),95D474..80 sets value(2,3).

`8120CB2A` enables fitting (widget44 bit1), and `8120CA76` sets maximum
width/minimum scale at widget48/4C. They are **not** an alignment call and an
X/Y glyph-scale pair.8120FEFC..FF48 calls810F7046(text,-1,maxWidthPixels,
minimumScale), which keeps scale1 for text already fitting, otherwise uses
maxWidth/measuredWidth clamped upward to minimumScale. Thus the former
`.425,.85` capped shrink at85%, explaining long-label overflow.

PS3 boolean vtableB26890+40 resolves through descriptorBF6708 to95DB20.
Advanced92C344..400 passes(.32625,0) to that method for rows3..6.95DB20
enables fitting and sets those limits on the **label widget only**. The
value-column X is always labelX + original descriptor width.435 at
95D6D0..E8; shortening the label's fit width must not move the value column.

Corrected only setup include: labels anchor left, values right, Weapons
name center; natural constructor glyph scale remains1×1. Labels use original
fit width (.435 or .32625) with minimum0; values keep natural sizing and all
use X=.8195. Native fitting determines any reduction from the actual localized
text rather than a guessed font scale. Parent page/frame positions unchanged.
Strict full-TU syntax with-Werror passed. Include SHA256
`A6EF7C092336830EF2E5BAE5BCC29DE05835B332CFB4D7BD4F95E6DEBD3DCB80`.
Runtime containment remains to be checked; this section supersedes the earlier
modern-text mode/calibration interpretation.
