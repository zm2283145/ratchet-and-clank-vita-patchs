# October 2026 reverse-engineering notes

These authored notes document original PS3 behavior, retained Vita functions, implementation boundaries and version-specific tests for the RC3 multiplayer restoration. They are developer research, not a claim of a finished multiplayer release. The supported test scope is **one local player, Siege, Metropolis**.

## Read the status before individual reports

The reports preserve the order in which findings were established. Earlier proposals, failed experiments, temporary UI, pending tests and source hashes can be superseded later in the same file or by a newer report. “Verified” applies to the named source check or particular runtime test; it does not imply hardware acceptance. Mocked actual-source tests do not run ARM physics, original rendering, controller timing or network play.

This is the **2026-10-08 publication checkpoint**:

| Platform/build | Status |
|---|---|
| Physical Vita1F3C | Installed native checkpoint with updated traversal/map resources. User confirms startup and genuine Nanotech healing. Reports unresolved Flux/wrench Swingshot acquisition, magnetic-wall pause, lethal surface-damage behavior, and node/bridge flicker. Newer wheel/inventory changes have not reached this checkpoint. |
| Vita3K5F8B | Installed emulator checkpoint. Directly observed genuine pad-edge injury and healing, plus fall121 → map/countdown → Cross → valid base/full health. Other subsystem successes below come from earlier individual emulator runs, not a complete5F8B regression. |
| Native4B45 / emulator8759 | Latest frozen builds pass strict compilation, eight focused actual-source suites and independent reviews. **Neither installed or runtime tested at this checkpoint.** Includes surface-policy/death126 corrections, magnetic-pause handling, Nanotech arrival ownership, manual Swingshot equipment page and deferred Circle arbitration. These are not yet hardware-confirmed fixes. |

Full SHA-256 identities:

```text
Physical installed native1F3C:
1F3C4D755AEF7EB32A7164B7D8910B17296F93AD32F62CF0F51735E50AA67CCE
Installed emulator5F8B:
5F8B2E7A09BC504F5B9091FAECF9E8DC98521F6A1D12DF19F5D3D32FDC98D0CA
Latest native4B45, not installed:
4B45D34E52091DB707F6B0D929240E14CD802D20A1E7219B4EA2C25A9A469A7F
Latest emulator8759, not installed:
8759C1BA71D86DF5A4F2E2EA119BD76FBB245CDCB2A9562B2E578434F21BDE79
```

The latest pair uses main source2E083103, traversal47E60D8D, wheel59573A7A and pickups6358D521. Earlier intermediate review hashes remain in dated reports for traceability. Never substitute the emulator binary for the native hardware plugin.

Publication verification rebuilt the native plugin from the clean public layout
and reproduced the full `4B45D34E…` hash above. The emulator test-harness build also
passed, producing `4DBC02E3979B13070701CACD913A1774AF85FB0044CE8C48442D252ACC0FF4CB`;
its generated include paths differ from the original frozen workspace build.
Neither rebuilt artifact was deployed. All eight portable host suites passed;
their optional legal-ELF reference checks are separately reported, not silently
treated as passes when inputs are absent.

## What has been observed, and what remains

Earlier emulator runs observed original health/Siege/radar/map/pause presentation; node capture and linked supplies; four-side crate strikes; repeated base/captured-node fall respawns; N60 and Flux construction; dedicated Flux scope/zoom-in/scoped shot; acquired Flux pickup and inventory reset; native jump pads/double-jump; Swingshot attach/release/reacquire; node-unlocked Hovership flight/passive settling/shots/dismount; and both player turrets' aim/reticle/projectiles/dismount. These narrow observations are preserved in the relevant subsystem reports.

They do **not** establish network multiplayer, all maps/modes, split-screen, complete weapon/item coverage, hostile hit attribution, automated defense AI, vehicle damage/destruction/respawn or full effects/audio parity. Hovership hulls remain visibly grey despite correct color values reaching draw records; pad rim tint is unclear. Base meter fixtures establish presentation, not combat. Four original supply pads are below playable geometry; no guessed relocation is justified. Flux retains campaign tutorial/zoom differences. Hardware surface flicker is not an emulator-only issue.

## Traversal and input arbitration

- [Original Swingshot equipment page and automatic selection](swingshot-wheel-original.md): PS3 page records, modifier/grace behavior, icon/name/no-ammo and latest implementation/tests.
- [Weapon-origin acquisition audit](swingshot-weapon-origin-audit.md): reported hardware failures and native preconditions.
- [Deferred Circle arbitration](circle-fallback-arbitration.md): fresh native acquisition precedes firearm fallback.
- [Circle and page independent review](circle-equipment-independent-review.md) and [manual equipment selector review](swingshot-equipment-independent-review.md).
- [Native trigger and runtime progression](hypershot-native-trigger.md), [slot0 placement](hypershot-placement-chain.md), and [original release/chaining](hypershot-ps3-chain.md).
- [Required original D1 resource graft](hypershot-resource-graft.md): conversion boundaries and verification, without distributing assets.
- [Magnetic availability ownership](boots-availability-review.md), [magnetic pause correction](magnetic-pause-audit.md), and [native double-jump](double-jump-native.md).

Latest proposed controls: Triangle + R opens the equipment page with Swingshot at the top; release and return inputs neutral to select. Native swing holds Circle, releases to detach, and accepts a fresh press for an eligible next target. The latest equipment-page behavior remains runtime-unverified.

## Health, death and pickups

- [Damage-death57 and original animation](death57-respawn-audit.md), [surface damage and death126](surface56-damage-audit.md), and [respawn/teleport selection and floor correction](respawn-teleport-native.md).
- [Genuine Nanotech healing evidence](nanotech-real-damage-acceptance.md): physical and emulator observations; environmental injury is not evidence of working hostile combat.
- [Retained native Nanotech orbs](nanotech-retained-orbs.md), [original arrival geometry and factories](nanotech-arrival-native.md), and [exact particle ownership/lifetime](nanotech-particle-lifetime.md).
- [Arrival/surface integration review](arrival-surface-independent-review.md): ABI, ordering and cleanup constraints.
- [Original crate award/timing semantics](crates.md) and [directional hit root cause/repair](crate-hit-directions.md).

## Weapons and combat boundaries

- [Flux scope, controls and post-respawn clock](flux-scope-switch.md): L scope, default L + R zoom-in; rear-touch zoom-out and exact MP cadence remain unverified.
- [Blitz controller closure](blitz-controller-closure.md) and [Blitz pickup/resource audit](blitz-pickup-audit.md): research prerequisites, not a completed weapon.
- [Morph/Holo Shield identity correction](morph-holoshield-correction.md): preserve original identities rather than substitute campaign weapons.
- [Projectile damage review](projectile-damage-review.md): native radius routing and remaining recipient-authority limits.
- [Siege automated-defense research](siege-ai-restoration.md): distinguishes automatic defenses from mountable player turrets.

## Objectives, vehicles and turrets

- [Jump pads and node capture](objectives.md), [node wrench attachment](node-wrench-attachment.md), and [node-linked allegiance/color](node-team-colors.md).
- [Hovership retained controller and lifecycle](vehicles.md), [lifecycle independent review](vehicle-lifecycle-independent-review.md), and [vehicle combat source](vehicle-combat-source.md).
- [Player turret native behavior](player-turret-native.md) and [original reticle queue](turret-reticle-native.md).
- [Hull material/render review](hull-color-render-review.md): source color writes are not proof of visible color.

## Native UI and physical rendering

- [Original MP HUD graph and value producers](native_mp_hud.md) and [base-health data binding](base_health_feed.md). Early base-health placeholder presentation in the latter is historical; original graph restoration followed it.
- [Weapons/Advanced setup modals](setup-modals-native.md): original assets, text alignment and supported setting consumers. Unconnected Advanced settings remain locked.
- [Physical surface-flicker audit](hardware-surface-flicker-audit.md), [node material checkpoint](node-light-material-checkpoint.md), and [node draw boundary](node-draw-boundary.md). Static checks do not establish the visual cause or justify speculative geometry edits.

## Build investigation

- [Vita ELF metadata headroom](converter-investigation.md): measured segment overlap and SDK-supported linker headroom, retaining strict optimization/warning settings. This is a packaging correction, not a gameplay change.

## Evidence and distribution boundaries

These are sanitized copies of authored analysis. Raw logs, screenshots, personal machine paths, network addresses, full device configuration, memory/crash dumps, executable/disassembly inputs, converted resources and game assets are deliberately omitted. Named local artifacts and hashes are provenance identifiers, not downloadable files in this documentation set. Short pseudocode, ABI descriptions and annotated instruction findings are retained to make conclusions reviewable.

Logs cited by the original work were append-only and version-specific. When reporting new results, include platform, plugin/resource version, input sequence, observed result and a short sanitized excerpt. A position-only approach fixture is not evidence of a hit, grant, capture or healing. Tests should use real native actions and preserve rollback copies before replacing plugin/resources.

Hardware installation retains the existing kernel ioplus layer, collection-wide `rc_collection_fixes.suprx` loose-file layer (formerly `rc1_audio_fixes.suprx`), then RC3 plugin. See the main project installation guide; these reports are not a replacement for its current asset requirements. Native hardware overlays and emulator archive workflows must remain separate.
