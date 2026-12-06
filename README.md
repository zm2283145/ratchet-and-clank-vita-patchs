# Ratchet & Clank Collection Vita patches

A taiHEN plugin containing hardware-tested fixes and replacement-file support
for the USA PS Vita release of *Ratchet & Clank Collection* (`PCSA00133`), the
European *Ratchet & Clank Trilogy* (`PCSF00482`), and the European standalone
releases of *Ratchet & Clank* (`PCSF00484`), *Ratchet & Clank 2*
(`PCSF00485`) and *Ratchet & Clank 3* (`PCSF00486`).

## RC3 multiplayer restoration — experimental

The [RC3 restoration project](rc3-multiplayer-restoration/README.md) now contains
the October 8 source, original UI and gameplay subsystem work, conversion tools,
and instructions for building and testing on your own Vita. Its README separates
physical-Vita confirmations from emulator observations and newer untested fixes,
and lists the remaining weapons, combat/AI, traversal and rendering work.

Current test scope is **one local player, Siege, Metropolis**. This is not a
completed multiplayer release; it requires your own game resources and additional
setup. The audio/movie fixes below and their release binary remain separate.

## Features

- Corrects Ratchet & Clank 1 music transitions while preserving crossfades.
- Reduces the long silence between streamed-audio loop restarts in RC1.
- Loops RC1 level music bodies in-stream as the PS2 game does. The Vita stream
  wrapper ignores the game's loop request, so each body played once before the
  track restarted from its intro. Confirmed in Vita3K and on Vita hardware.
- Applies the same in-stream music body loop to RC2 and RC3, which share the
  Vita stream wrapper. Confirmed on Vita hardware: a stream log showed the
  level music seeking back to the start of the same stream at each loop, with
  no restart.
- Stops Tesla Claw and Morph-o-Ray audio that can continue after firing ends.
- Prevents duplicate starting-state voices for looping sound objects throughout
  RC1. The Veldin elevator and Kerwan helicopter are confirmed examples, but
  the fix operates on the game's shared looping-audio path rather than on
  those two objects specifically.
- Restores the PS2/PS3 sound-update cadence in RC1 and RC2. The Vita port can
  skip every other sound update, leaving newly requested or stop-requested
  voices unprocessed across an object update; looping objects can then start
  a duplicate voice or miss their stop. The plugin runs the skipped update only
  when such a voice is pending. This change has been confirmed on Vita
  hardware.
- Reduces RC1's pending display queue from two frames to one, substantially
  reducing the port's display-queue latency. Hardware measurements found a
  median reduction from 123.06 ms to 51.02 ms between frame submission and
  the display callback. This is not a complete button-to-screen measurement.
- Displays pre-rendered movies fullscreen and centered in RC1, RC2, and RC3.
- Moves hidden side-anchored HUD elements fully off the widescreen display in
  RC1, RC2, and RC3. The games slide a hidden element only its width plus 20
  units past its anchor, which clears the PS2's 4:3 screen but leaves gauges
  such as RC1's O2 meter half visible at the Vita's wider edge. Hidden
  elements now travel a further 160 units; their shown position and slide-in
  bounce are unchanged. The RC1 O2 meter has been exercised in Vita3K, not yet
  on Vita hardware; the other elements and games use the same code but have not
  been checked at runtime.
- Adds an optional 60 fps mode to RC1, RC2, and RC3. The Vita port runs game
  logic at 60 Hz but draws and presents only every other tick; the plugin
  draws every tick and presents each frame for one vblank, so the game runs
  at normal speed. 60 fps mode is enabled by default. Press **L + R + Select**
  in game to toggle it; `60 FPS MODE: ON` or `60 FPS MODE: OFF` appears in the
  top-left corner for three seconds. The choice is saved to
  `ux0:data/rc_collection_fixes/60fps.txt` (`1` = on, `0` = off). Game logic
  is tied to rendered frames, so busy scenes that cannot sustain 60 fps run
  slower than normal; turn the mode off if that occurs. The plugin does not
  change clock speeds. For 60 fps, set the CPU to **444 MHz** and the GPU to
  **222 MHz** with an overclocking plugin such as PSVshell. Hardware testing
  at stock clocks found RC1 at about 45 fps, RC2 at 60 fps and RC3 at
  55-60 fps in their first levels. RC1 needs 444/222 MHz to reach 60 fps.
  Later, busier RC2 and RC3 levels have not been tested and may also need
  these clocks.
- Loads loose replacement files for all three games without rebuilding a
  PSARC archive.
- Makes RC1's reflective glass translucent again, such as the Novalis Town
  Hall windows. The Vita draws the glass's environment-map pass with plain
  alpha blending, but its environment-map texture is fully opaque, so the
  panes render as solid pale blue. The plugin redraws that pass with the
  game's own BlendFactor shader variant, which the port already uses to
  emulate PS2 fixed-alpha blending, at 72/255 opacity. The reflection remains
  as a faint sheen over a see-through pane. The fix only changes draws that
  pair the `vp_tfrag` vertex shader with the plain `fp_singlepass` fragment
  shader under source-alpha blending. The Town Hall window has been confirmed
  correct on Vita hardware with the release build.

The plugin identifies each supported executable by its segment sizes and
verifies original instructions before applying game-code patches. Audio fixes
apply to RC1, apart from the sound-update cadence fix, which also applies to
RC2. Loose-file overlays remain registered while the collection
switches between its three executables.

## Installation

1. Install taiHEN-compatible custom firmware and back up the active
   `ur0:tai/config.txt`.
2. Install [`ioplus.skprx`](https://github.com/TeamFAPS/PSVita-RE-tools/blob/master/ioPlus/ioPlus-0.2/release/ioplus.skprx)
   under `*KERNEL` and reboot. `ioplus` is required for the loose-file
   replacement layer to access files under `ux0:data` from the retail game
   process:

   ```text
   *KERNEL
   ur0:tai/ioplus.skprx
   ```

3. Download `rc_collection_fixes.suprx` from the
   [latest release](https://github.com/zm2283145/ratchet-and-clank-vita-patchs/releases/latest)
   and copy it to:

   ```text
   ur0:tai/rc_collection_fixes.suprx
   ```

4. Add the plugin beneath the title section of each game you own, or create
   the section if needed. The USA collection uses one section:

   ```text
   *PCSA00133
   ur0:tai/rc_collection_fixes.suprx
   ```

   The European *Trilogy* collection uses one section for all three games:

   ```text
   *PCSF00482
   ur0:tai/rc_collection_fixes.suprx
   ```

   The European standalone games are separate apps, each with its own
   section:

   ```text
   *PCSF00484
   ur0:tai/rc_collection_fixes.suprx
   *PCSF00485
   ur0:tai/rc_collection_fixes.suprx
   *PCSF00486
   ur0:tai/rc_collection_fixes.suprx
   ```

5. Remove entries for superseded versions of this plugin, refresh taiHEN, and
   reboot the Vita. Earlier releases were named `rc1_audio_fixes.suprx`;
   replace that line rather than loading both plugins.

The plugin binary is not stored in this repository; it is attached to each
GitHub release. The v1.3.0 release file is 45,722 bytes and has SHA-256:

```text
F71EB10D9AA93DD0991475224F5190091465AB0250772176368E37F66BA8B95B
```

## Changes in v1.3.0

- Added support for the European releases: the *Ratchet & Clank Trilogy*
  collection (`PCSF00482`) and the standalone *Ratchet & Clank*
  (`PCSF00484`), *Ratchet & Clank 2* (`PCSF00485`) and *Ratchet & Clank 3*
  (`PCSF00486`). All fixes and loose-file replacements apply to them.
  - The EU and USA games are essentially the same. EU RC2 and RC3 are
    byte-identical to the USA collection's `rc2.self` and `rc3.self`, only
    under different title IDs, so they use the existing fixes unchanged.
  - EU RC1 is a separate build that adds more languages. Its code matches
    the USA `rc1.self` except for one enlarged function, which moves
    everything after it 4 bytes later. The HUD and audio fixes select USA or
    EU addresses by checking the original code at both locations. The other
    RC1 fixes touch code before the moved region or hook system imports, so
    they are unchanged.
  - EU RC1 fixes and EU RC2 and RC3 60 fps mode are confirmed working on
    Vita hardware. The Trilogy is expected to contain the same three
    executables; this will be confirmed against its decrypted files.
- RC2 and RC3 level music is confirmed to loop without a restart on Vita
  hardware. The restart reported earlier is no longer reproduced with the
  v1.2.1 loop fix.

## Changes in v1.2.2

- Added the RC1 glass translucency fix (`rc1_glass_translucency.c`). Glass
  such as the Novalis Town Hall windows rendered as an opaque pale-blue pane
  on Vita; it is now see-through with a faint reflective sheen, as on PS2 and
  PS3. Confirmed on Vita hardware.

## Changes in v1.2.1

- Added the in-stream music body loop for RC2 and RC3 (`rc_music_loop.c`).
  All three games share the Vita stream wrapper that drops the loop request,
  so level music played once and then hard-restarted from its intro. The
  restart was reproduced in RC3 on Vita hardware before the fix.

## Changes in v1.2.0

- Renamed the plugin from `rc1_audio_fixes.suprx` to
  `rc_collection_fixes.suprx`, because it now covers all three games.
- Added the optional 60 fps mode for RC1, RC2, and RC3, toggled in game with
  **L + R + Select**.
- Added the widescreen HUD fix for hidden side-anchored elements, such as
  RC1's half-visible O2 meter.
- Added the RC1 in-stream music body loop, so level music no longer restarts
  from its intro after one play.
- Added the sound-update cadence fix for RC1 and RC2, which addresses
  duplicated or stuck looping sound effects.

## Known issues

These issues are known and under investigation. They are not fixed in this
release:

- In RC1, the heli-pack sound can continue after a heli-pack jump or glide is
  cut short, for example by hitting a wall. The game's hero code that stops
  the sound matches the PS2 original, so the cause is being traced in the
  Vita sound engine.
- In RC1, the Gadgetron HelpDesk message about autosaving ("When the game
  shows "Saving..." in the bottom-right corner of the screen...") can stay on
  screen. This message was added for the HD collection. It has been seen in
  Vita3K and on Vita hardware, and the cause is being traced.
- The RC1 glass fix in [Features](#features) uses 72/255 opacity, which
  looked correct on hardware but has not been measured against the PS2 or PS3
  versions. Other draws that use the same shader pair and blending would also
  be faded; none have been seen so far, but levels other than Novalis have not
  been checked.
- Players have reported other audio problems that have not yet been described
  in detail. Reports should give the game, level, and steps to reproduce.

## Loose-file replacements

Place a file below the appropriate directory using the same relative path and
filename it has inside that game's PSARC:

```text
ux0:data/rc_override/rc1/<path inside rc1.psarc>
ux0:data/rc_override/rc2/<path inside rc2.psarc>
ux0:data/rc_override/rc3/<path inside rc3.psarc>
```

For example, RC1's logo movie can be replaced with:

```text
ux0:data/rc_override/rc1/psp2data/movies/logo_movie.bik
```

If a loose file is absent, the game reads the original PSARC normally. The
plugin does not modify the installed archives. Overlay registration results
are written to `ux0:data/rc_loose_override.log`.

## Higher-quality PS3 movie replacements

The PS3 collection's RC1 movies can be converted to a Vita-friendly Bink 1
format and loaded through the loose-file system. The movies are not distributed
with this project. You must provide files extracted from your own PS3 copy.

### Requirements

- A Windows PC.
- Movie files from your own PS3 copy. RC1 stores them under
  `PS3_GAME/USRDIR/rc1/ps3data/movies`.
- The Bink 1-era RAD Video Tools 1.99i installer,
  [`RADTools_1994i.exe`](https://www.videohelp.com/software?d=RADTools_1994i.exe).
  This is the exact version tested by the conversion script. Newer packages
  may expose different command-line tools or produce an incompatible format.
- Enough free storage for the source files, converted files, and FTP transfer.

The output must be Bink 1 with the `BIKi` signature. Bink 2/`.bk2` files are
not supported by the Vita games.

### Tested output settings

- 720 × 408
- 30 frames per second
- 48 kHz, 16-bit stereo audio
- 300,000 bytes/second video data rate
- Largest compressed frame below 65,536 bytes

The frame-size limit matters: larger frame spikes caused reproducible crashes
on Vita hardware even when the file copied correctly. The included conversion
script validates the Bink header, dimensions, frame rate, audio-track count,
file length, and largest compressed frame.

### Convert RC1's movies

After installing RAD Video Tools 1.99i, run:

```powershell
.\convert_rc1_ps3_fmvs.ps1 `
  -SourceRoot 'E:\PS3_GAME\USRDIR\rc1\ps3data\movies' `
  -OutputRoot '.\converted\rc1\psp2data\movies'
```

Change the source path to match the mounted or extracted PS3 game. The script
converts the 42 non-Japanese movie files referenced by the Vita RC1 archive and
skips the unused `_j` variants.

Copy the resulting directory to the Vita so the final layout is:

```text
ux0:data/rc_override/rc1/psp2data/movies/<original filename>.bik
```

Keep every filename unchanged. Restart the game after installing the plugin;
individual movie replacements can then be added or updated without repacking
`rc1.psarc`.

## Building

Install VitaSDK with its taiHEN and system-library stubs, then run:

```powershell
.\build_collection_fixes.ps1
```

Set `VITASDK` if the SDK is not installed at `C:\vitasdk`. The build combines:

- `rc1_audio_fixes.c`
- `rc2_audio_fixes.c`
- `rc_music_loop.c`
- `rc1_input_latency_fix.c`
- `rc_loose_overrides.c`
- `rc_fmv_widescreen.c`
- `rc_hud_widescreen.c`
- `rc_60fps.c`
- `rc1_glass_translucency.c`
- `rc1_combined_fixes.c`

It produces `rc_collection_fixes.elf`, `rc_collection_fixes.velf`, and the
installable `rc_collection_fixes.suprx`. These build outputs are not tracked
in the repository.

### Music loop diagnostic

`diagnostics/music-loop/build.ps1` builds a variant of the full plugin that
also records RC2 and RC3 music stream activity. It logs the stream start
flags and loop count, every loop seek, stream state changes, and the read
position to `ux0:data/rc_collection_fixes/music_trace.log`. The logger only
reads game memory. The build output goes to `diagnostics/music-loop/build/`
under the release file name, so it replaces the release plugin while
installed. Reinstall the release plugin after testing.

Pushes to `main` also run the GitHub Actions build. A successful run uploads
the `.suprx` as a workflow artifact and creates a draft GitHub release for that
commit. Review its version, tag, title, and notes before publishing it.

## Compatibility

The patches were developed and tested with the USA `PCSA00133` release. The
European *Trilogy* `PCSF00482` and the European standalone games `PCSF00484`,
`PCSF00485` and `PCSF00486` are also supported. Their fixes were checked
against the standalone games' decrypted executables, and all three EU
standalone games have been tested on hardware; the Trilogy is expected to
share the same executables and is still to be confirmed. Each fix stays
disabled unless it recognises the executable's original code. Other regions
or executable revisions are not currently supported. The repository and
releases do not include decrypted executables, PSARC contents, or movie
assets.

## RC3 multiplayer restoration research

The in-progress effort to restore the PS3 local multiplayer path in the Vita
port is preserved under
[`rc3-multiplayer-restoration/`](rc3-multiplayer-restoration/README.md).
That snapshot includes the experimental taiHEN plugin, conversion and static
analysis tools, historical notes, and the locally modified Replanetizer source
used during the research. It does not include game executables, archives,
converted levels, extracted assets, memory dumps, or other copyrighted game
data.
