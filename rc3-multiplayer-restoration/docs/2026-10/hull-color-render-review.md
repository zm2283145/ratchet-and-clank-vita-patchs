# Hovership visible color — source review and pending runtime evidence

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

User confirms occupied hull remains grey/white. Prior positive visual-color
notes are superseded by this report. Setter logs prove writes, not the screen
result. Capture/spawn/boarding/passive settling acceptance is separate.

## Proven original field and native consumer

PS3 shared manager381D2C selects team0 RGB60,60,100 for type1;381D50 selects
team1 RGB120,15,0. 381DC4..DD4 callsEDF58. Type0 instead writes Moby78 at
381DBC. EDF58 packs RGB in the high32 of Moby's38 64-bit field, matching
retained Vita810B42F0 and little-endian Moby3C. It is not the same as Moby78.

Ordinary Vita mesh renderer8117AF06 reads Moby38/3C atB020, saves3C atfp1E0,
then B7FC/B808 feeds it to8168AA30. That helper unpacks RGBA bytes and divides
by255. B87E..B8B2 emits that vector as native command13 constant index1F;
alpha is replaced by the native opacity value. Moby78 is separately read at
B038, converted atB8C6, and emitted as constant23 atB932. Therefore a missing
3C-to78 bridge is not supported. Do not overwrite78 to force a visual tint.

107E primary mesh has2346 regular vertices, zero metal vertices and color2
vertex threshold1847 in both original/converted assets. Both material lists
match: texture2A7, index ranges0/110D and110D/477, raw primitive05000000.
Model color2 is808C8C8C in both assets. This is not yet proof of shader output
or live color persistence.

## Bounded observer added

Only existing main `moby_draw_builder_hook` was extended. It observes admitted
records for authored ship43/44 with exact107E/callback validation. Captures
current38/3C/78, mounted state, model/mesh/view, flags, parts, frame and call.
Maximum32 records per generation: each key change plus one60-frame persistence
sample. Atomic nonblocking capture; deferred owner-thread logging. No new
hook, drawing, tint write or material mutation. Strict full-TU syntax with
`-O2 -Wall -Wextra -Werror` passed. Root must call the dedicated flush from
the continuing general-game owner, since the earlier Hero sampler expires.

Interpretation: if3C reverts before admission, trace its writer. If the exact
blue/neutral values survive, inspect downstream constant1F and texture/material
shader use, not an invented field transfer. Admission is not actual GPU draw
execution; retain that distinction in acceptance.

## Node attachments

Independently checked sibling's node-defense color helper against PS3:
707454..49C sets BE10/08 by owner while preserving other bits;
70837C..394 copies node78 to1A63 turret78 and optional basechild78. Its bounded
fixed graph/callback/pvar/parent and optional15CA child-parent checks match
that scope. Pad1981 already receives node78 from the original attachment loop.
This establishes original presentation behavior; visible acceptance still
requires runtime observation and does not imply turret AI is restored.


## A0E3 persistence result and shader audit

Root confirms authored ship107E still grey/white. Admission samples at8267/8327
and9917/9977 preserve38/3C/78=00000000/00643C3C/808C8C8C, parked and mounted.
This rules out a later object-field overwrite before draw admission. It does
not establish the actual GPU constant or shader output.

The35 existing local Vita3K GXP dumps include original MobyAmbient/MobyGlow
programs. Parameter metadata extracted without executing or changing shaders
is in hull-gxp-parameters.json. Regular lit root-bone program6b8627... has
MobyLightInterp resource56, MobyAmbient60 and MobyGlow64; skeletal equivalent
d3ad4c... has the same uniform indices. Its native USSE disassembly adds the
ambient vector to the computed directional-light contribution, then selects
Glow separately by the vertex-index threshold. The unlit programs also select
between the two vectors using that threshold. These are genuine game shader
binaries, unlike Replanetizer preview shaders.

8117B01E reads mesh+1C as that threshold. B072..88 selects regular variant1
unless both light-index bytes in Moby38 are0F, when it selects2; bonecount>1
adds1000. B688..6F4 emits the two low38 bytes and high-half blend as constant1E.
8102AB66 selects definition8196472C[11], computes the variant using descriptor
halfword strides28..3A, and queues the chosen entry+4 with command14.
Live low38=0 therefore selects the lit variant and light0/light0 blend0.
White light dominance is a plausible explanation, not a proven cause; do not
force0F0F or move the team tint into78 without original-source justification.

Existing observer extended only with bounded read-only mesh18/1A/1C counts,
bonecount, predicted variant and validated native definition/program entry.
Expected asset counts are2346/0/1847. It labels selection as predicted at
admission, not observed GPU execution. No new hook, draw callback, command or
render state mutation. Strict canonical -O2 -Wall -Wextra -Werror syntax PASS.
Root owns the next runtime observation. Node-defense top surfaces are now
visually blue aftercapture; pad rim and hull visible-color acceptance remain
unresolved.

Authored-light cross-check: original PS3 gameplay44 moby table at1D2310,
records43/44 (107E) and79/80 (1981), has RGB63/63/63 and light index0 in
all four. Record size88, RGB at74/78/7C, light80. Consequently the live
light0/0 state is compatible with authored lighting and is not itself evidence
of an omitted initialization. An unlit override remains unjustified.

## 27ECE3 exact live mesh/variant result

Ship0 boarding609: meshValid1 vertices2346 metal0 color2Begin1847 bones22,
predictedVariant1001 definition8190055C program829E5DD0, light0/0 blend0.
The expected asset counts/threshold/bone variant match; neither wrong threshold
nor object tint overwrite explains the observed grey hull.

Extracted original archive shader resources into hull-shaders/ (no archive
mutation). vp_moby.flux variant1001 has wrapper84C0 and GXP9B30, exact SHA256
d3ad4c929f8904ebd0a126b33f37bf414609703ef22ce166eccadd4198ea9731.
The original wrapper's name-binding records independently prove Ambient1F
(record6F4 relative towrapper) and Glow23(record704), LightInterp1E(6D4),
RotMat20(6E4). Thus the previous field/uniform correspondence is confirmed.

Native uniform upload8101BCCA..BD5C reads currentprogram+18 relative table,
count+1C; each6-byte entry is sourceconstant, destination scalar resource,
scalarcount. It copies from renderer+25C0+sourceconstant*16 into the reserved
GXM vertex default uniform buffer. Expected map for1001 is1F→60/count4 and
23→64/count4. Existing observer now captures its selected program8-wordheader
and, only with originalFLUX magic and bounded relative/count/address checks,
the two mapping entries. This remains admission-time evidence, not an actual
command-consumption/GPU trace. Strict syntax passed; root owns runtime.

Further unresolved boundary: material selection uses each texture record and
Moby7E bits4..6 to choose a74-byte texture variant; regular shader metadata
and mesh counts alone do not identify the actual fragment shader used by the
hull. Standalone fp_moby.flux GXP hash was not in the35 current dumps, so do
not assume that file is the active pixel program based on its name.
