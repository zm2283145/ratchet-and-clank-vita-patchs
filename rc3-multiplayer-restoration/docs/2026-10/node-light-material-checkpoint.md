# Node light material audit checkpoint — 2026-10-07

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

Offline only; no emulator input, asset mutation or rendering change.

`audit_node_textures.py` compares all 21 unique textures referenced by the
primary meshes of tower1A47, crank1A27 and base light0CBE. Results are saved
in `node-light-texture-audit.json`. Every converted payload matches the
original PS3 payload after the converter's documented BC1/BC3 transformation
and Morton swizzle. Dimensions, mip counts and descriptor flags match.
All alpha metadata matches. Transparent textures2A0 (alpha0..255) and2A5
(alpha78) remain BC3; they were not mistakenly converted to opaque BC1.
The opaque BC1 textures have original minimum alpha254 or255; the audit's
`alpha_preserved` flag means no meaningful transparency was removed, not
bit-identical 254-to255 alpha preservation. All tower1A47 primary textures
are opaque according to their original metadata.

Earlier `node-light-geometry-audit.json` verifies original XYZ, UV, index
sequences and material primitive metadata for these three meshes. No added
primary-mesh duplicate was found. These checks do not prove correct runtime
depth state, alpha blending, shader selection or number of draw submissions.
Using the converter's own swizzle routine checks artifact consistency; it
does not independently validate the platform's Morton interpretation.

The original PS3 node controller intentionally pulses its team color; this
does not establish that spatial interleaving or depth fighting is intended.
No evidence currently justifies changing depth bias, disabling depth writes,
removing geometry, or attributing the symptom to Vita3K.

Next diagnostic when user relinquishes control: obtain a fixed-view sequence
of the named lights, distinguish uniform brightness changes from spatial
interleaving, then inspect the affected material's native draw submissions,
depth/write/compare state, alpha state and geometry identity. Compare both
the team-colored and neutral state. Physical-Vita behavior remains unknown.

## Bounded draw diagnostic proposal

Do not reuse the Nanotech callback-queue observer for the tower. Nanotech
explicitly queues its own sprite callback; tower1A47 uses the ordinary mesh
submission path. An extra callback would count that callback rather than
prove how often the primary tower mesh is drawn.

First pass can record existing node identity, model pointer, XYZ/orientation,
current/target team RGB, frame and view at a bounded rate without modifying
them. The exact emulator source `research/vita3k-20261007/config.cpp:389`
supports `--log-active-shaders`; that can identify programs, but it does not
establish depth state or duplicate geometry by itself.

For decisive instrumentation, first prove the actual mesh/GXM draw boundary
and ABI. Correlate the validated tower model's relocated index/vertex buffers
and per-material index ranges to submissions, recording view/pass identity,
texture binding, shader identity, depth compare/write/bias and alpha state.
Count within a view/pass; shadow or other intentional passes are not duplicate
color submissions. Preserve all original calls/arguments, use a fixed-size
buffer and flush outside rendering, stop after a bounded frame window, and
release at scene transition. No such hook is implemented or claimed safe yet.

## Independent vehicle passive-collision review

Reported to vehicle owner: native812E0398..812E0454 takes ship only, damps
XY velocity and applies double gravity when unoccupied. Its internal call
to812DF684 leaves r1 equal to pvar, so only a synchronous scoped collision
hook can safely replace the missing MP occupant count with zero. Entire
collision function reads full count only at812E02F6/0302 for the uninitialized
local-list restoration tail; low-byte count is used only in the SP tail.
Current authored unoccupied scope retains MP mode and validates lifecycle,
BC0, exact ship/pvar/class/cuboid/barriers, no selected/attached Hero, and
bounded timestep. No blocker found; ordinary callers remain untouched.
