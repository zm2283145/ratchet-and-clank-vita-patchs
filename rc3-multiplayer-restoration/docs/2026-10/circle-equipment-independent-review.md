# Independent Circle arbitration and equipment page review

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

2026-10-08. Read-only source review; no game-source edits, installation, or emulator input. No concrete blocker found in the reviewed changes.

## Deferred Circle

Reviewed main SHA256 `2E083103306D2B5B6E1398277FF2A1E970431BC4A43CC52F8FA840EE9482724A`, including the delta against D993 in `circle-fallback-main.diff` and the actual firearm request/service helpers.

The intent is initialized on the enclosing view0 C stack, captured before the native Hero invocation, and consumed after that exact invocation while `arena_hero_frame_active` is still set. It is consumed before traversal availability is restored and before the invocation counter advances. Skipping the native invocation cannot carry intent into another frame. Code/data/span/Hero/counter and ordinary camera ownership are checked again; death, UI, mounts, quarantine, competing weapon transactions and manual equipment intent cancel it. Native held/pressed Square also cancels resolution.

The only `arena_weapons_service()` call remains in the poll before intent capture. Both the old pre-Hero queue and the new post-Hero queue therefore reach that service on the next frame. The current native scanner/selector can now acquire/request11 before the fallback decides. This removes the previously premature stream request without inserting another scanner, controller-history read, native selector write, or immediate stream operation.

The old diagnostic Select+Circle refill branch and Square switch branches are preserved. The removed explicit `built != ARENA_NATIVE_GUN_GADGET` check is already covered by `arena_weapon_supported_selection()`, which recognizes built/pending supported firearms and an existing request. Deliberate manual equipment intent wins independently of automatic target availability.

Independently reran `tools/test_rc3_circle_fallback.py` (SHA256 `4A89598287009AE33DCF6C0AEAF0B577A4883499E03598A7D0D4C834AF3E53AB`): PASS. It executes extracted actual capture/owner/resolution code and verifies call ordering, but mocks native acquisition and the existing restoration helper. Thus actual LOS acquisition, native streaming and camera behavior remain runtime checks.

## Equipment page fidelity

Reviewed wheel SHA256 `59573A7A903A4AAC3CC9E60D5FEEDA4EE43BD622BD0010A0BBE49BD7E77E7ABA` against the primary PS3 evidence in `swingshot-wheel-original.md`. Traversal at review was `EAE1774451DEB957380D2A4DD0D760658DBC95192FCE6EBE941F82FB54F3216F`; the other independent review covers its native selector completion in detail.

The page reuses the existing eight-direction mesh graph, places gadget11 at top/up, reads native glyph EABE and locale0BA7, and hides its ammo widget. The other unsupported original equipment/command slots remain unselectable. Normal N60/Flux positions and ownership checks are preserved. This is a bounded Swingshot page restoration, not implementation of the original Holo Shield or command actions.

The modifier seeds the original truncated `5.5 * nativeScale` counter only when zero; releasing the modifier while Triangle remains held decrements it, and releasing Triangle commits without decrementing away the chosen page. Page rebuild refreshes only the owned overlay graph and selected details. The R trigger is an explicit Vita adaptation of the original right-shoulder modifier; the existing release quarantine blocks gameplay until buttons and direction return neutral.

Manual selection queues resident equipment separately from streamed firearms. UI code does not create a target, grant persistent inventory, write ammo or directly publish native pending selection. The exact Hero-frame selector handoff remains subject to resource/owner/availability and modal-release guards. The new Circle fallback checks both private pending intent and native built/requested11, preventing immediate firearm restoration over the manual choice.

Independently reran `tools/test_rc3_equipment_wheel.py` (SHA256 `7441819DB14268E699CA7143CDA87DBC41681A059E072802E83009FC474BE881`): PASS. It executes extracted page/detail/queue/handoff functions with native call stubs. Full translation-unit `-DRC3_LOBBY_TEST -O2 -Wall -Wextra -Werror -fsyntax-only` also PASS.

Remaining acceptance: render correct icon/name/no-ammo; manually equip away from a target; acquire/attach/release using native input; return to both firearms without ammo changes; no-target Circle restoration; modifier release, pause/map, death, mounts and Quit/reentry. Neither test simulates ARM physics, original native rendering or real controller timing.
