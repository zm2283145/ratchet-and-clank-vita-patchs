# Host regression tests

These eight tests extract C helpers from `../plugin`, replace native game calls with deterministic test substitutes, compile x86 executables, and run them in their own host processes. They do not open the game, change game health, or need private game assets.

Requirements: Windows, Python 3.12 or newer, and Visual Studio 2022 or Build Tools with **Desktop development with C++**, the x86/x64 MSVC tools, and a Windows SDK. `vswhere.exe` selects an installation containing the C++ tools; each test initializes the x86 compiler environment itself. No Vita SDK is required for these host tests.

From `rc3-multiplayer-restoration`, run:

```powershell
Get-ChildItem tools/test_rc3_*.py | Sort-Object Name | ForEach-Object {
    python $_.FullName
    if ($LASTEXITCODE -ne 0) { throw "Failed: $($_.Name)" }
}
```

Generated C, object files and executables go under ignored `build/tests/`. Run tests against the matching plugin source: extraction assertions deliberately fail when that source contract changes.

| Test | Main coverage |
| --- | --- |
| `test_rc3_pickups.py` | Inventory, world drops, pickup timers, pad contacts, healing admission and cleanup |
| `test_rc3_nano_arrival.py` | Arrival geometry, allocation identity, particle retirement and timer ordering |
| `test_rc3_surface_policy.py` | Scoped surface classification lease and restoration |
| `test_rc3_death_respawn.py` | Native death-state admission, resource guards, countdown and relocation permission |
| `test_rc3_traversal_pause.py` | Traversal availability lifetime through live-world pause |
| `test_rc3_traversal_selection.py` | Saved-selection preflight and wrench exceptions |
| `test_rc3_circle_fallback.py` | Deferred Circle arbitration and frame/owner cancellation |
| `test_rc3_equipment_wheel.py` | Equipment page, manual request handoff, continuation, no-ammo display and fallback priority |

## Optional native-reference checks

Surface policy, traversal selection and equipment wheel also have small independent checks against original native instructions. Without `RC3_VITA_ELF`, they explicitly print **SKIP: native-reference checks** before running the host regression. A host PASS does not mean those native checks ran.

To run them, provide your own matching decrypted ARM ELF for this title/build:

```powershell
$env:RC3_VITA_ELF = 'C:\your-private-copy\rc3.self.elf'
python -m pip install 'capstone>=5,<6'
python tools/test_rc3_surface_policy.py
python tools/test_rc3_traversal_selection.py
python tools/test_rc3_equipment_wheel.py
Remove-Item Env:RC3_VITA_ELF
```

The helper reads ELF program headers to map virtual addresses; it does not depend on private disassembly caches or assumed file offsets. Surface byte checks need only Python; instruction checks additionally use Capstone 5. When an ELF is explicitly supplied, invalid input, missing Capstone or mismatching instructions fails the test rather than silently skipping. Each successful native check reports the supplied file's SHA256. The game ELF and private caches are not distributed here.

## Limits

A PASS establishes the extracted adapter behavior under the listed substitutes. It does **not** execute ARM code or establish native calling-convention correctness, rendering/audio fidelity, raycasts, physics, damage from real opponents, streaming safety, or emulator/hardware acceptance. The optional instruction checks cover only their listed addresses, not the complete binary or its behavior. Full native build checks and ordinary gameplay validation remain separate.

## Optional clone generators

The two clone includes already live in `../plugin`. To reproduce them, supply the matching decrypted ELF explicitly and install Capstone 5. No private pickle/disassembly cache is needed. Run normal Python; the generators reject `-O` so the existing instruction assertions remain enabled.

```powershell
python tools/generate_hypershot_placement_clone.py --elf 'C:\your-private-copy\rc3.self.elf' --output build/generator-check/rc3_arena_hypershot_placement_clone.inc
python tools/generate_vehicle_camera_clone.py --elf 'C:\your-private-copy\rc3.self.elf' --output build/generator-check/rc3_arena_vehicle_camera_clone.inc
```

Both arguments are required. The generators map ELF load segments and decode Thumb instructions directly. They require the exact reviewed routine-byte hash, complete instruction coverage, expected patch instructions, internal branch bounds and relocation constraints. Output is written only to the requested path, after validation. The examples generate into ignored `build/`; they do not overwrite the checked-in plugin includes.

The public generators were checked against the local matching ELF: after newline normalization, generated text exactly matched both checked-in includes (805 instructions/36 calls for held placement; 673 instructions/four call veneers for the vehicle camera). This establishes generator reproduction, not runtime behavior.

## Public clean-build identifiers

The 2026-10-08 clean public build's native plugin matches historical SHA256 `4B45D34E52091DB707F6B0D929240E14CD802D20A1E7219B4EA2C25A9A469A7F`. Its emulator test-harness build is `4DBC02E3979B13070701CACD913A1774AF85FB0044CE8C48442D252ACC0FF4CB`, distinct from the development-directory build `8759C1BA71D86DF5A4F2E2EA119BD76FBB245CDCB2A9562B2E578434F21BDE79` because the harness embeds a build path. Do not confuse either build result with installation or runtime acceptance; neither newest candidate was installed or gameplay-tested at this checkpoint.
