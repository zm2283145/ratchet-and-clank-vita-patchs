# Physical Vita surface flicker: bounded offline audit

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

2026-10-08. The user reports texture fighting on node lights/team surfaces and black flickering lines on bridge sections **on physical Vita**. This supersedes older notes saying hardware behavior was unknown. This pass made no source, asset, device, emulator-setting, or controller changes. No image of the new hardware symptom was inspected, so the report does not classify its appearance as proven depth fighting or identify a particular bridge mesh by sight.

## Result

No malformed converted index stream, newly duplicated static placement, changed primary-node geometry, or newly changed node texture was found. This is a negative structural result, not proof that rendering is correct. Seven coincident model/transform pairs are present in both the original PS3 level and the converted level; missing original visibility/pass behavior could make those significant, but deleting them without identifying the reported bridge would be speculative.

The next decisive work is identifying the affected object/material in a fixed-view sequence and observing its native draw/pass and depth state. The reported physical-hardware occurrence rules out an explanation confined to Vita3K.

## Exact assets checked

Input conversion: `research/20261007-subsystems/traversal-d1-assets/output/level44`.

* engine.ps3:0327CC1A4A841F1C8FBEB6842CE76EFA7223751E944A68F61B0320F53442E7B6
* engine_vert.ps3:D818D951F07EDB7EF019B70DA71A61C7C38134168DEB17100F44064748324D13
* vram.ps3:33DF532615EECC88B2215EC83E4102BFF24EB1E4D848F689B9F2B86A3344097B

These hashes match the successful final binary readbacks in `research/20261007-subsystems/hardware-assets-20261008/transfer-manifest.json`. This pass read the matching local artifacts, not the device. Original reference is `mp_level_analysis/ps3_multiplayer_source/rc3/ps3data/level44/engine.ps3`.

Reproducible read-only audit: `audit_static_geometry.py`; detailed output: `static-geometry-audit.json`. It writes only its analysis JSON.

## Static meshes and placements

| Scope | Models/fragments | Vertices | Indices |
|---|---:|---:|---:|
| Static tie models |83|29,581|72,468|
| Terrain fragments |825|45,078|110,772|

Across these streams:

* Endian-normalized XYZ and UV words match the original exactly.
* Converted triangle indices match original indices (terrain comparisons account for the fragment's vertex base). Every index is in its expected vertex range.
* No nonfinite XYZ values were found.
* Packed normal bytes match the converter's specified signed-normalized truncation formula for the source float normals.
* Culling data and material IDs/counts/raw mode bytes match. Terrain vertex colors also match byte-for-byte.
* All921 static tie model IDs and sixteen-word placement matrices match the original. Counts match; no extra static placement was introduced.

The normal check establishes faithful execution of the current packing formula, not an independent proof of the Vita shader's interpretation. Material byte equality does not establish identical platform depth, blending, culling, or shader state. Raw mode bytes are not decoded here as depth-test instructions.

### Original coincident static placements

These pairs have the same model ID and exact same sixteen matrix words in both files. Their instance IDs/color-buffer pointers differ; this is not enough to conclude that they should be removed.

| Tie rows | Model | Authored XYZ |
|---|---|---|
|62,70|028D|713.0202,381.6841,356.5895|
|71,79|028D|797.6531,296.6890,356.5895|
|326,327|1D1A|884.7392,586.4120,341.7972|
|509,512|1D88|638.7326,391.9649,363.1165|
|517,518|1D88|871.9407,286.4081,363.1165|
|547,548|1D8E|747.3923,458.4093,332.5865|
|698,699|1E77|746.1949,458.3328,328.0941|

The exact visual identity of these models has not been established against the reported hardware image. Original occlusion/group/pass selection may intentionally prevent simultaneous presentation. This audit does not inspect those selection tables or prove same-view same-pass submission. Near-coincident surfaces with different topology/transforms and overlaps between terrain and ties are also outside this exact-equality scan.

## Node meshes and textures

New checks against the currently deployed artifact extend the prior node audit:

| Class | Vertices | Indices | Results |
|---|---:|---:|---|
|1A47 tower|925|1944|XYZ/UV/index/material/normal/bone bytes/color2 boundary match|
|1A27 crank|528|1362|same|
|0CBE base light|1833|5208|same|

No index is out of range. No repeated nondegenerate XYZ triangle was found in the primary triangle-list mesh of these three classes, including across material batches. This excludes exact duplicated triangles inside those primary streams; it does not exclude near-coplanar surfaces, optional submeshes, another object's overlapping mesh, or duplicate runtime draws.

The21 texture descriptors covered by `node-light-texture-audit.json` are unchanged between its prior traversal artifact and the current D1 artifact. The prior pixel file is an exact prefix of the current pixel file. Therefore the earlier payload/dimensions/mips/alpha audit still applies to these textures. Its important limitation also remains: it compared using the converter's own Morton swizzle, not an independently proven hardware decoder. It found BC3 transparency preserved for2A0/2A5; all primary1A47 textures had opaque original metadata. That evidence does not establish runtime sampler/material state.

The current node adapter updates existing Moby78 team color and attached-object colors; it does not create a second tower light mesh or add a tower draw callback. Original PS3 color pulsing is real, but does not explain away user-reported spatial texture interleaving.

## Rendering boundary and next evidence

Existing `node-draw-boundary.md` remains accurate:

* 8117E73A builds0x2C-byte admitted Moby records; record28 is the Moby. Admission count is not GPU draw count.
* 8117D3E4 selects primary and optional submeshes, including Moby7C parts and separate renderer streams. Distinguish view, pass and submesh before labeling repeated ownership a duplicate draw.
* 8117AF06 has complex integer/stack/VFP ABI. It is not safe to wrap with a guessed four-argument C prototype.
* Current admission diagnostics target Hovership43/44. They do not yet measure node89..94 or bridge tie/terrain submission.

Next observation should first correlate a named visible node or bridge section with class/instance/fragment and material. Capture the unchanged camera/view, color ownership, primary/submesh pointer and count. Then observe the proven downstream command/GXM boundary with correctly preserved ABI to record actual depth compare/write/bias, alpha state, shader and per-material index ranges. Compare neutral and captured nodes and the exact same bridge viewpoint. The affected bridges may use tie/terrain renderers rather than the Moby renderer; the node boundary alone cannot diagnose both.

Evidence-backed exclusions from this pass: corrupted index values, new exact tie duplicates, misplaced tie transforms, changed node primary geometry, or the D1 graft changing node texture descriptors/pixels. Remaining hypotheses: original overlapping geometry admitted differently, near-coplanar geometry/depth precision, material/pass/depth state mismatch, or an independently incorrect platform texture/normal interpretation. None is yet a proven defect. No depth-bias override, disabled depth write, geometry deletion, or emulator-specific workaround is justified by this audit.
