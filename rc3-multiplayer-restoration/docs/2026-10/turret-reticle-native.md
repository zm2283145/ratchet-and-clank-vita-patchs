# Original turret aiming display

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

2026-10-07. Read-only audit; implementation belongs to the turret agent.

The original stable mounted branch at PS3 `0040B84..0040D78` queues the
reticle before the aim/camera update at `0040F18`. It is not a modern GUI
widget and is not the tactical map turret icon.

Exact retained mappings:

| PS3 | Vita | Contract |
| --- | --- | --- |
| 00124CF8 | 810DB2A4 | Queue one reticle record |
| 00124F10 | 810DB426 | Per-view queue consumer, already called at 810E5F52 |
| 00123C60 | 810DA3E8 | Draw original logical texture through 810E4BB4/810E87DA |
| 00128420 | 810DDBF8 | Project world position for secondary target marker |
| 00236F10 | 811AE5A8 | Target center `(moby,outVec4,optionalCollision)` |

Queue ABI has integers `(view,moby,color,worldPoint,logicalTexture,mode,
multiplicity)` and seven VFP floats `(scale,angle,angleStep,normalizedX,
normalizedY,width,height)`. Current native routine consumes the first six
integer arguments; original retained callers still pass seventh integer 4.
The queue is 14 records of 0x40 bytes at 819D5E80, count at +380. Native
consumer checks view and live Moby, projects non-null worldPoint, draws, and
clears the count on the ordinary final view pass. Do not manually clear it.

Original no-lock primary call:

```
(view0,turret,0x600FFF0F,NULL,0x21,-1,4,
 1.0,0.0,90.0,0.5,0.5,40.0,40.0)
```

When `abs(*(float *)(pvar+2B0)) >= 0.9`, primary color is 600F0FFF.
The second call uses logical texture 26, world center of target Moby at
pvar+28C (via 811AE5A8(target,out,0)), and the same other arguments except:

- scale = `abs(.65 - distance(cameraPosition,targetCenter)*.0066666668*.9)`;
- color = original PS3 995DAC blend FF0FFFFF to FF0F0FFF with
  `clamp((focus-.9)*9.999998,0,1)`.

Camera position is pvar+230 (aim context+30). The primary sight is authentically
centered. The movable projected secondary is conditional on acquired target;
do not manufacture an always-on projected marker. Missing MP team-aware aim
callback remains a separate limitation. Resolve/validate logical texture21/26
through the raw HUD map; these are not hudw3d widget keys.

## Nanotech observer side-effect audit

Root reported visible native orbs with observer snapshot FFDB. Both observer
getters are read-only: 810E6D3A..6D8E has only loads/address arithmetic;
810E4BB4 positive logical43 branch has only loads/map lookup/descriptor
arithmetic. Neither initializes textures or mutates renderer resources.
The wrapper records plugin fields then calls unchanged 8150DF04. Visibility
is verified by parent, but the cause of the difference from earlier screenshots
has not been isolated; do not attribute it to lazy texture initialization.

## Vehicle camera clone independent relocation audit

Fresh disassembly of original 810CC03C..810CC9DE and compiled
vehicle-camera-clone.o found 673 instructions with matching widths. Bytes
are identical except the two intended branch-to-NOP edits and seven BL sites.
Every relocated BL reaches an aligned `ldr.w pc,[pc,#0]` veneer whose literal
is the exact original Thumb target (four unique native callees). No ADR or
other PC-relative operand hazards exist. Internal branch bytes are unchanged.
The final restored native path writes Hero98 from Hero24->10; the dispatch
guard must still establish exact owned Hero, class and scene identity.
