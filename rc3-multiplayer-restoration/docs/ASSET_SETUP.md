# Reproduce the Metropolis resources from your own game files

This is the tested resource pipeline for the USA Vita title **PCSA00133**, the
level39 multiplayer frontend and the one-player level44 Metropolis experiment.
It does not unlock the other weapons, implement AI, or establish that other
arenas work. The plugin is still experimental; see the main README for the
separate installed, tested and newly built code status.

No executables, extracted/converted levels, textures, audio or archives are
provided. Supply decrypted/extracted files from your own PS3 and Vita copies.
Work in a new output directory and keep the game originals unchanged.

On October 8, 2026 this sequence was rerun using the source-equivalent local
Replanetizer build and the scripts published here. The generated level39 engine,
vertices, VRAM and gameplay and level44 engine, vertices, VRAM, gameplay and sound
matched the current test resources byte-for-byte. Both Metropolis map files also
matched. [ASSET_HASHES.json](ASSET_HASHES.json) contains all22 final file lengths
and SHA-256 fingerprints, including unchanged Vita donor files.

## Prerequisites and input layout

Use Python3.11+ and .NET8 SDK/runtime (or a newer SDK capable of targeting
net8.0, with the .NET8 runtime installed). The conversion Python scripts below
use the standard library. Static disassembly tools have separate dependencies
in `tools/requirements.txt`; they are not needed for this asset conversion.
The vendored Replanetizer project restores its NuGet dependencies during build.

Prepare these roots, preserving `levelN` directory names:

```text
inputs/
  ps3/
    level39/engine.ps3, gameplay_ntsc, vram.ps3
    level44/engine.ps3, gameplay_ntsc, vram.ps3, sound.bnk
    global/maps/maps_mp[0].ps3, maps_mp[0].vram, ... maps_mp[5].ps3, maps_mp[5].vram
  vita/
    level1/engine.ps3, engine_vert.ps3, vram.ps3, sound.bnk
    level1/mobyload0.ps3, mobyload1.ps3, mobyload2.ps3, mobyload3.ps3, mobyload4.ps3
  training-ps3/
    level1/gameplay_ntsc, sound.bnk
    ... each shared campaign level listed below ...
  training-vita/
    level1/gameplay_ntsc, sound.bnk
    ... matching Vita campaign levels ...
```

The34 training levels are `1–14, 16–24, 26–36`. Both gameplay and sound conversion
learn platform-specific fields from those matching pairs. Do not mix regional
revisions or substitute a training bank from another game. Gameplay conversion
keeps the original PS3 section layout and applies learned mixed-endian rules;
the raw Replanetizer gameplay output alone is **not** the deployable file.

Archive source paths are `rc3/ps3data/...` on PS3 and `rc3/psp2data/...` on Vita.
There is no PS3 `engine_vert.ps3`; the serializer generates it. The Vita donor
models are native wrench0047, Hypershot00D0, its child00D1 and Gravity Boots00AD.
Keep stock Vita `global/gadgets.ps3` and `global/hudw3d.ps3` in the installation;
this pipeline does not replace them. No separate HUD-art graft is needed for
the retained native UI; the additional global UI files here are the map pair.

If your input is a standalone PSARC, the included extractor can select files:

```powershell
# Run from rc3-multiplayer-restoration. Substitute your archive paths.
python .\tools\psarc_select.py .\owned-ps3-rc3.psarc `
  '*level39/engine.ps3' '*level39/gameplay_ntsc' '*level39/vram.ps3' `
  '*level44/engine.ps3' '*level44/gameplay_ntsc' '*level44/vram.ps3' `
  '*level44/sound.bnk' '*global/maps/maps_mp*.ps3' '*global/maps/maps_mp*.vram' `
  --out .\extracted-ps3
```

The extractor preserves archive paths; arrange or point the roots below at the
resulting directories. Use `maps_mp*` in extraction patterns: literal square
brackets are glob syntax. Extract paired campaign `gameplay_ntsc` and `sound.bnk`
and the Vita level1 donor files similarly. A PSARC embedded in another container
requires an independently established archive offset; do not reuse another
person's ISO offset. Decryption/container extraction is outside these scripts.

## 1. Export typed engine and split GPU data

Run all commands in this guide from `rc3-multiplayer-restoration`. Set paths to
your prepared inputs; these example output paths must be new, separate folders.

```powershell
$ps3Inputs = (Resolve-Path .\inputs\ps3).Path
$vitaInputs = (Resolve-Path .\inputs\vita).Path
$trainingPs3 = (Resolve-Path .\inputs\training-ps3).Path
$trainingVita = (Resolve-Path .\inputs\training-vita).Path
$work = Join-Path $PWD 'asset-work'
$overlay = Join-Path $work 'overlay\psp2data'
$serializerProject = '.\tools\Replanetizer\LibReplanetizer.SerializationDiffTool\LibReplanetizer.SerializationDiffTool.csproj'

New-Item -ItemType Directory -Force -Path $work | Out-Null
dotnet build $serializerProject -c Release
if ($LASTEXITCODE -ne 0) { throw 'Replanetizer build failed' }
$serializer = '.\tools\Replanetizer\LibReplanetizer.SerializationDiffTool\bin\Release\net8.0\LibReplanetizer.SerializationDiffTool.dll'
$env:RC3_VITA_LITTLE_ENDIAN = '1'
$env:RC3_VITA_SPLIT_ENGINE = '1'

foreach ($level in @(39,44)) {
  dotnet $serializer --input "$ps3Inputs\level$level\engine.ps3" `
    --output "$work\typed$level" --hex-bytes 0 --html "$work\diff$level.html"
}
```

**The diff tool normally exits1 here because the Vita serialization differs
from its PS3 source.** This is not by itself a conversion failure or success.
Require `Serialization complete`, inspect errors, and verify the final hashes
in step6. The tool also writes diagnostic access logs/HTML; those are local
research outputs, not files to install or publish. A GUI `dotnet run` without
this headless project does not perform an automated conversion.

The serializer already converts textures and writes `engine.ps3`,
`engine_vert.ps3` and `vram.ps3`; do not run the separate texture converter on
these outputs again. `rc3_vita_engine_reference_finalize.py` and
`rc3_engine_section_splice.py` are historical validation tools, not steps in
this production recipe.

## 2. Restore the required level44 native resources

Use separate intermediate files: each graft rejects duplicate class rows.
The order below reproduces the tested model indices and output fingerprints.

```powershell
python .\tools\rc3_graft_native_wrench.py `
  "$vitaInputs\level1\engine.ps3" "$work\typed44\engine.ps3" `
  "$work\wrench44\engine.ps3" --report "$work\wrench44\report.json"

python .\tools\rc3_graft_headerless_classes.py `
  "$work\wrench44\engine.ps3" "$work\base44\engine.ps3" `
  1851 1855 1858 1862 1869 186F 1883 1888 1889 188B 188D 188F 1890 1896 1898 189A `
  --report "$work\base44\report.json"

Copy-Item -LiteralPath "$work\typed44\engine_vert.ps3" -Destination "$work\base44\engine_vert.ps3"
Copy-Item -LiteralPath "$work\typed44\vram.ps3" -Destination "$work\base44\vram.ps3"

python .\tools\rc3_graft_traversal_models.py `
  "$vitaInputs\level1" "$work\base44" "$work\traversal44"
python .\tools\rc3_graft_hypershot_child.py `
  "$vitaInputs\level1" "$work\traversal44" "$overlay\level44"
python .\tools\rc3_vita_engine_validator.py `
  "$overlay\level44\engine.ps3" "$overlay\level44\engine_vert.ps3" `
  --report "$work\level44-validation.json"
if ($LASTEXITCODE -ne 0) { throw 'Final engine validation failed' }
```

The first graft preserves PS3 cosmetic wrench18AB and appends native functional
0047. The16 headerless rows provide registration for native weapon logic; they
do **not** grant ownership or make unsupported weapons functional. D0/AD and D1
grafts copy exact retail model/animation, vertex/index and texture payloads,
rebasing only necessary pointers/indices. Earlier payloads remain unchanged.
Each graft writes its own report. Do not omit D1: the native Swingshot controller
lazily creates that real child resource.

## 3. Convert gameplay and assemble level39

```powershell
New-Item -ItemType Directory -Force -Path "$overlay\level39" | Out-Null
foreach ($name in @('engine.ps3','engine_vert.ps3','vram.ps3')) {
  Copy-Item -LiteralPath "$work\typed39\$name" -Destination "$overlay\level39\$name"
}
foreach ($level in @(39,44)) {
  python .\tools\rc3_vita_gameplay_converter.py `
    "$ps3Inputs\level$level\gameplay_ntsc" "$overlay\level$level\gameplay_ntsc" `
    --typed-gameplay "$work\typed$level\gameplay_ntsc" `
    --training-ps3-root $trainingPs3 --training-vita-root $trainingVita `
    --report "$work\gameplay$level.json"
  if ($LASTEXITCODE -ne 0) { throw "Gameplay conversion failed: level$level" }
}
```

Do not pass unrelated Vita level1 gameplay as `--reference-vita` for level44:
that option is a same-level comparison, not an additional donor or correction.

## 4. Supply the tested sound and Moby bundles

The old README's all-level1-sound description is obsolete. Level44 uses a
converted original PS3 bank; its report validates all34 paired campaign banks.
Four unseen quantized rate keys require estimated Vita sample-rate floats,
explicitly recorded in the report. The result is structurally validated and
matches the tested bank, but is not claimed retail-exact audio fidelity.

```powershell
python .\tools\rc3_vita_sound_bank_converter.py `
  "$ps3Inputs\level44\sound.bnk" "$overlay\level44\sound.bnk" `
  --reference-root $trainingPs3 $trainingVita --validate-references `
  --allow-estimated-rates --report "$work\sound44.json"
if ($LASTEXITCODE -ne 0) { throw 'Sound conversion failed' }

# These unchanged donors match the actual tested setup, including level39.
Copy-Item -LiteralPath "$vitaInputs\level1\sound.bnk" -Destination "$overlay\level39\sound.bnk"
foreach ($level in @(39,44)) {
  foreach ($index in 0..4) {
    Copy-Item -LiteralPath "$vitaInputs\level1\mobyload$index.ps3" `
      -Destination "$overlay\level$level\mobyload$index.ps3"
  }
}
```

## 5. Convert the original tactical-map image

```powershell
python .\tools\convert_rc3_mp_maps.py "$ps3Inputs\global\maps" "$work\maps"
if ($LASTEXITCODE -ne 0) { throw 'Map conversion failed' }
New-Item -ItemType Directory -Force -Path "$overlay\global\maps" | Out-Null
foreach ($name in @('maps_mp[4].ps3','maps_mp[4].vram')) {
  Copy-Item -LiteralPath (Join-Path "$work\maps" $name) `
    -Destination (Join-Path "$overlay\global\maps" $name)
}
```

The converter currently expects all six PS3 map pairs. It converts the36-byte
Vita descriptor and losslessly swizzles every BC3 mip, checking an inverse
roundtrip. Metropolis uses index4; its VRAM payload is349,552bytes. No replacement
art or generated image is used. Use literal-path operations for bracketed names.

## 6. Verify and install the loose files

```powershell
$manifest = Get-Content -Raw .\docs\ASSET_HASHES.json | ConvertFrom-Json
foreach ($file in $manifest.files) {
  $path = Join-Path $overlay $file.path
  $item = Get-Item -LiteralPath $path
  $hash = (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
  if ($item.Length -ne $file.bytes -or $hash -ne $file.sha256) {
    throw "Resource mismatch: $($file.path)"
  }
}
```

All22 files must match before treating this as the same resource set. A mismatch
can mean different source revision, missing training pairs or an incomplete
conversion; it is not permission to bypass plugin resource guards.

For physical Vita, use the combined loose-file plugin and `ioplus.skprx` described
in the repository README. Build/install the **native** RC3 plugin, not the
Vita3K-only diagnostic build. Preserve backups of any existing loose files and
close RC3 fully before transfer. Copy the verified `overlay/psp2data` tree to:

```text
ux0:data/rc_override/rc3/psp2data/
  level39/  (engine, engine_vert, gameplay_ntsc, vram, sound, mobyload0..4)
  level44/  (engine, engine_vert, gameplay_ntsc, vram, sound, mobyload0..4)
  global/maps/maps_mp[4].ps3
  global/maps/maps_mp[4].vram
```

Keep the installed game archive unchanged for this hardware workflow. Download
or otherwise read back the uploaded files and compare SHA-256 against the same
manifest, then fully relaunch RC3. `psarc_add.py` and `psarc_replace_grow.py` are
included for separate development/emulator archive work; they are not required
for physical loose-file installation.

The recent five-file hardware update was an **incremental** replacement of the
level44 engine/vertex/VRAM trio plus the two map files. A clean installation
needs the complete22-file set above and the plugins. Installing only those five
files onto an unprepared game is insufficient.

## Limits of reproduction

The byte-for-byte checks cover this specific resource set and supplied source
revisions, not every regional release. Proprietary source extraction/decryption,
Vita homebrew setup, emulator configuration and game runtime acceptance remain
separate. Mobyload donors are a bootstrap, sound has the disclosed rate estimates,
and unsupported gameplay features remain unsupported even if their original
models are present. Do not publish generated outputs, private logs, training
files or game archives with this source repository.
