# Hardware diagnostic: full rc_collection_fixes plugin + RC2/RC3 music stream logger.
# Canonical sources are read, never modified; derived copies go to build\.
# Log: ux0:data/rc_collection_fixes/music_trace.log
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$src = Split-Path -Parent (Split-Path -Parent $here)
$toolbin = if ($env:VITASDK) { Join-Path $env:VITASDK 'bin' } else { 'C:\vitasdk\bin' }
$out = Join-Path $here 'build'
New-Item -ItemType Directory -Path $out -Force | Out-Null

function Replace-Once([string]$text, [string]$old, [string]$new) {
    $count = $text.Split(@($old), [StringSplitOptions]::None).Length - 1
    if ($count -ne 1) { throw "Expected exactly one match ($count): $old" }
    return $text.Replace($old, $new)
}

$loop = [IO.File]::ReadAllText((Join-Path $src 'rc_music_loop.c')).Replace("`r`n", "`n")
$loop = Replace-Once $loop "    return TAI_CONTINUE(int, rcml_ref, sub_params, flags, a2, a3, a4, a5);" "    rcd_note_call(sub_params, flags, (uintptr_t)__builtin_return_address(0));`n    return TAI_CONTINUE(int, rcml_ref, sub_params, flags, a2, a3, a4, a5);"
[IO.File]::WriteAllText((Join-Path $out 'rc_music_loop.diag.c'), $loop)

$diag = [IO.File]::ReadAllText((Join-Path $here 'rc_music_diag.h')).Replace("`r`n", "`n")
$combined = [IO.File]::ReadAllText((Join-Path $src 'rc1_combined_fixes.c')).Replace("`r`n", "`n")
$combined = Replace-Once $combined "#include `"rc_music_loop.c`"`n#undef module_start`n#undef module_stop`n" "#include `"rc_music_loop.diag.c`"`n#undef module_start`n#undef module_stop`n$diag`n"
$combined = Replace-Once $combined "    rc_music_loop_component_start(argc, args);" "    rc_music_loop_component_start(argc, args);`n    rcd_start();"
$combined = Replace-Once $combined "    rc_music_loop_component_stop(argc, args);" "    rcd_stop();`n    rc_music_loop_component_stop(argc, args);"
# rcd_note_call must be declared before the music loop component is included.
$combined = Replace-Once $combined "#define module_start rc_music_loop_component_start" "static void rcd_note_call(uint8_t *sub_params, unsigned int flags, uintptr_t ret);`n#define module_start rc_music_loop_component_start"
[IO.File]::WriteAllText((Join-Path $out 'rc_collection_fixes_diag.c'), $combined)
Copy-Item (Join-Path $src 'exports_collection_fixes.yml') (Join-Path $out 'exports.yml') -Force

Push-Location $out
try {
    & "$toolbin\arm-vita-eabi-gcc.exe" -std=gnu11 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -nostdlib "-I$src" '-Wl,-e,module_start' '-Wl,-q' -o rc_collection_fixes.elf rc_collection_fixes_diag.c -ltaihen_stub -lSceFios2_stub_weak -lSceLibc_stub_weak -lSceLibKernel_stub_weak -lSceKernelModulemgr_stub -lSceKernelThreadMgr_stub -lSceIofilemgr_stub -lSceCtrl_stub -lSceSysmem_stub -lSceGxm_stub -lgcc
    if ($LASTEXITCODE -ne 0) { throw 'compile failed' }
    & "$toolbin\vita-elf-create.exe" -e exports.yml rc_collection_fixes.elf rc_collection_fixes.velf
    if ($LASTEXITCODE -ne 0) { throw 'vita-elf-create failed' }
    & "$toolbin\vita-make-fself.exe" rc_collection_fixes.velf rc_collection_fixes.suprx
    if ($LASTEXITCODE -ne 0) { throw 'fself failed' }
    Get-FileHash rc_collection_fixes.suprx -Algorithm SHA256 | % { "{0} {1} {2}" -f $_.Hash, (Get-Item $_.Path).Length, (Split-Path -Leaf $_.Path) }
} finally { Pop-Location }
