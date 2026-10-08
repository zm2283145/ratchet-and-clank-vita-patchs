# Native converter failure: missing metadata headroom

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

2026-10-08. Investigated the immutable `surface-nanotech-build` native ELF and compared `reviewed-fixes-build` and the successful emulator variant. Diagnostic products are isolated in `converter-investigation/`. No gameplay source, assets, frozen source snapshots, SDK files, emulator or hardware were changed.

## Finding

The failing native ELF leaves only140bytes between its executable load segment and data. Conversion needs884bytes of SCE metadata for this exact module. The metadata therefore overlaps the next load segment by744bytes. This is a concrete ELF layout defect; the installed Windows converter reports it as process heap corruption (`-1073740940`) rather than a useful diagnostic. The exact host instruction corrupting the heap was not debugged, so the internal crash mechanism is not claimed.

| Input | Executable end | Next load start | Space before conversion |
|---|---|---|---|
|Failing frozen native|8102FF74|81030000|008C(140)|
|Previous working native|8102ED8C|81030000|1274(4724)|
|Frozen emulator|8103251C|81050000|1DAE4(121572)|
|Same frozen native, headroom flag|8102FF74|81040000|1008C(65676)|

The diagnostic log ends partway through relocation printing, but buffered output does not establish that relocation as the failing operation. The native input is a valid ELF32 ARM executable and its ordinary sections fit their load segments; it lacks space for the converter's later metadata append.

The current upstream implementation expressly checks whether appended SCE data overlaps another load segment and rejects that layout. See [sce-elf.c, module-info encoder](https://github.com/vitasdk/vita-toolchain/blob/master/src/vita-elf-create/sce-elf.c#L632-L642). The converter then expands the executable segment to include the metadata; see [module-info writer](https://github.com/vitasdk/vita-toolchain/blob/master/src/vita-elf-create/sce-elf.c#L1037-L1054). The local tool's exact revision was not established; this is supporting source evidence for the format constraint, not a claim that its error path matches current upstream.

## Minimal supported correction

The installed SDK linker script already has an optional `__sce_headroom` symbol between data-segment alignment and final64KiB alignment. Verified in `[local artifact path omitted]` and `arm-vita-eabi-ld --verbose`. Define it at link time:

```text
-Wl,--defsym,__sce_headroom=0x1000
```

This reserves metadata room using the SDK's existing layout mechanism and naturally follows future executable size changes. It does not hardcode a data virtual address, add dummy gameplay code or reduce optimization. The linker relocates data references normally.

As an initial diagnostic, relinking with `-Wl,-Tdata,0x81040000` also converted/packaged successfully. That fixed address is **not** the chosen build-script solution.

Parent authorized the narrow update to `ratchet-and-clank-vita-pattchs/build_rc3_native_menu_lobby_test.ps1`. The script now supplies the headroom symbol and directly reads ELF32 program headers before conversion. It identifies the executable entry segment and requires at least0x1000bytes before the next load segment. A SDK that ignores the optional symbol cannot silently proceed with insufficient space. The parser has ELF class/endian/header bounds checks and needs no Python/readelf dependency. Existing`-O2 -Wall -Wextra -Werror` and libraries remain unchanged.

Script SHA256: `95F5B45B2B11A2F6B197700DFB6D05E427E9B610920C5DCC8C590F46B5159D5B`.

## Validation

Using the same frozen native source and same compiler options/libraries, changing only the linker headroom:

1. Native compile/link passed.
2. `vita-elf-create` exited0.
3. `vita-make-fself` exited0.
4. `readelf -l` and an independent pyelftools read confirmed unchanged executable size2FF74 and moved data base81040000.
5. Converted executable size302E8 equals original2FF74 plus metadata374(884). Its end remains below81040000.
6. The new build assertion rejects the original failing ELF, accepts the headroom ELF and accepts the previous working native ELF.

Machine-readable section/segment/hash evidence: `converter-investigation/elf-layout-proof.json`.

Diagnostic headroom suprx SHA256: `2DA1BF26A0673DED4529F1276C9915701F8E4A6AC0AB8A8AAFB213CBCDC0DE16`.

These diagnostic binaries use the superseded first frozen gameplay source. They are not deployment candidates. Root must rebuild the final reviewed gameplay snapshot with the updated build script and retain normal source/input manifests.

Tool fingerprints:

-`[local artifact path omitted]`:53CF494F900A447B39474670C5919259F975FAA45B7A3A23C904AFC80FF10B02
-`[local artifact path omitted]`:E67BD4445132268D6200777FE62CAC93A07956CF29625E73F36A1529F382195C

No SDK upgrade or executable patch was required. Packaging success does not establish gameplay/runtime acceptance.
