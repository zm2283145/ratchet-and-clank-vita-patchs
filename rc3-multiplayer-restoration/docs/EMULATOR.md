# Optional Vita3K developer build

Physical Vita setup is the primary route described in the project README. The
emulator adapter is a separate build, tested during development with Vita3K 4134.
It changes module lookup and supplies compatibility hooks; it is not a hardware
plugin. Compatibility with other emulator versions has not been established.

From the repository root in PowerShell:

```powershell
.\rc3-multiplayer-restoration\tools\build_rc3_vita3k.ps1
```

Output defaults to `rc3-multiplayer-restoration/build/emulator/`. The script
records a manifest of source inputs and checks that they did not change during
the build. `-TestHarness` includes development fixtures; `-CrateDiagnostics`
requires that harness. Keep diagnostic builds separate from ordinary tests.

The published adapter and request helpers are intended for developers with an
existing Vita3K setup and legally supplied converted resources. This is not an
automated emulator installation guide. Development used a separately assembled
resource archive; the physical Vita loose-overlay instructions must not be
assumed to reproduce that setup automatically.

`send_rc3_emulator_input.ps1` and `send_rc3_emulator_test.ps1` write request files
under a supplied `-VitaRoot` (default: the user's AppData Vita3K directory).
The input helper additionally needs the matching controller helper; merely
building the plugin does not install that helper. Test commands can position
the player or alter HUD fixture values. Such fixtures do not establish genuine
damage, capture, collection or respawn behavior.

Never transfer the emulator build, compatibility hooks or fixtures to hardware.
The latest native and emulator candidates have build/test evidence only; runtime
acceptance remains pending. See the main README for the version matrix.
