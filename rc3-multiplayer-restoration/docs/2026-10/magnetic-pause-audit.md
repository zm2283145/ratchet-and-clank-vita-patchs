# Magnetic-wall pause regression

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

2026-10-08. User reports physical1F3C drops Hero from a magnetic wall when pause opens. No emulator/hardware control or deployment during this audit.

## Proven source mechanism

Pause is a live-world modal: rc3_arena_pause.inc neutralizes game input, while the existing owner loop still calls native Hero81124126. Previously arena_traversal_before returned on arena_local_ui_blocks_input before its per-frame availability lease for gadget13/AD. Every preceding arena_traversal_after restored the original FDAC+13 value, normally0, so menu frames ran native Hero without boots availability.

Native Hero8112418A calls81111ED6 each frame. That routine clears fixedHero+368 at81111F1A. After its real material2/11hex/12hex, timer/contact and F494 checks,81111FCA..FDE reads availabilityFDAC+0D and sets368 only when nonzero. Losing scoped availability therefore suppresses original magnetic support even though the controller still runs. This is a concrete adapter regression; input-neutral pause itself does not require deleting passive equipment capability.

## Narrow source correction

Keep existing session, live owner/camera, authored target cache, transition, positiveHP, alive-respawn, stream and resource guards. Lease only boots13 immediately before the modal input return. Hypershot availability, target acquisition, weapon selection and other user actions remain after the modal return. The existing after-frame path restores the exact original byte, with no save/inventory write or forced surface/contact/state. This also preserves passive support during wheel/map/input-release quarantine because those use the same input gate. No globally paused clock, position snapshot or physics bypass was introduced.

Only rc3_arena_traversal.inc and the new focused test were edited for this task. Accepted pickup timing code was untouched. Boots still depend on original material/contact checks; this does not grant attachment to arbitrary walls.

## Validation and limits

python -B tools/test_rc3_traversal_pause.py PASS: executes actual before/after functions in x86 mock memory. Covers modal boots-only lease, blocked acquisition, exact restoration including a nonzero original byte, unblocked existing combined path, missing resource, and invalid owner/camera/session/transition/HP/respawn/cache/stream exclusions. Native physics and resource predicates are stubs, so the test proves adapter ordering/ownership, not a real wall result. Strict native main syntax compilation with -O2 -Wall -Wextra -Werror PASS; scoped whitespace check PASS. Independent review requested from emulator_compat.

Next runtime acceptance: genuine wall attachment, open pause, wait several seconds, resume without a direction/jump held; Hero should remain on the wall, retain normal controls afterward, and still detach through original controls. Repeat close-input quarantine and Quit/reentry to verify restoration/lifecycle. No test input was sent in this assignment.

New tools/test_rc3_traversal_pause.py is currently ignored by root /tools/* policy; parent should whitelist it when retaining source in Git. I did not modify .gitignore outside my assignment.

Source SHA256 E44D9BEB7FA70262FEBF4FEEBCAFAE15975E9BB3635A2477209957602E9D46D7.
Test SHA256 E3FFED20487921B7BBFC28ACFFBFC3CC02E5EF765655B3B9F77D8806336EFB27.

Independent emulator_compat review PASS for E44D: bounded lease ordering/unchanged restoration checked; focused actual-source test rerun independently PASS. Parent independently reviewed/reran too.
