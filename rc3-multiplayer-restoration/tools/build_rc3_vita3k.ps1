param([string]$OutputDirectory = 'build\emulator', [switch]$TestHarness, [string]$SourceFile = '', [switch]$CrateDiagnostics)
$ErrorActionPreference = 'Stop'
if ($CrateDiagnostics -and !$TestHarness) { throw '-CrateDiagnostics requires -TestHarness.' }
$workspace = Split-Path -Parent $PSScriptRoot
$sdkBin = if ($env:VITASDK) { Join-Path $env:VITASDK 'bin' } else { 'C:\vitasdk\bin' }
$outputRoot = if ([IO.Path]::IsPathRooted($OutputDirectory)) { $OutputDirectory } else { Join-Path $workspace $OutputDirectory }
New-Item -ItemType Directory -Path $outputRoot -Force | Out-Null
$source = if ($SourceFile) { [IO.Path]::GetFullPath($SourceFile) } else { Join-Path $workspace 'plugin\rc3_native_menu.c' }
$buildInputs = @{}
function Read-BuildInput([string]$Path, [string]$Role) {
    $resolved = [IO.Path]::GetFullPath($Path)
    if ($buildInputs.ContainsKey($resolved)) { return $buildInputs[$resolved].text }
    $bytes = [IO.File]::ReadAllBytes($resolved)
    $sha = [Security.Cryptography.SHA256]::Create()
    try { $hash = [BitConverter]::ToString($sha.ComputeHash($bytes)).Replace('-', '') }
    finally { $sha.Dispose() }
    $content = [Text.Encoding]::UTF8.GetString($bytes).TrimStart([char]0xFEFF)
    $buildInputs[$resolved] = [ordered]@{ path = $resolved; role = $Role; sha256 = $hash; text = $content }
    # Track only files referenced by quoted includes, including nested includes;
    # unrelated arena modules sitting beside the source are not build inputs.
    foreach ($match in [regex]::Matches($content, '(?m)^\s*#\s*include\s*"([^"\r\n]+)"')) {
        $include = $match.Groups[1].Value
        $includePath = if ([IO.Path]::IsPathRooted($include)) { $include } else { Join-Path (Split-Path -Parent $resolved) $include }
        $includeRole = if ($Role -eq 'source' -or $Role -eq 'source_include') { 'source_include' } else { 'auxiliary_include' }
        $null = Read-BuildInput $includePath $includeRole
    }
    return $content
}
function Assert-BuildInputsUnchanged {
    foreach ($inputFile in $buildInputs.Values) {
        if (!(Test-Path -LiteralPath $inputFile.path) -or
            (Get-FileHash -LiteralPath $inputFile.path).Hash -ne $inputFile.sha256) {
            throw "Build input changed while compiling; discard this candidate and rebuild: $($inputFile.path)"
        }
    }
}
$sourceText = Read-BuildInput $source 'source'
$exports = Join-Path $workspace 'plugin\exports_rc3_native_menu.yml'
$null = Read-BuildInput $exports 'exports'
$oldLookup = 'taiGetModuleInfo(TAI_MAIN_MODULE, &tai_info)'
if (($sourceText.Split(@($oldLookup), [StringSplitOptions]::None).Length - 1) -ne 1) {
    throw 'Expected exactly one main-module lookup; review the emulator adaptation.'
}
# Vita3K 4134 rejects TAI_MAIN_MODULE (NULL); retain every original source check.
# NetBootVita is read from this title's verified rc3.self module-info record.
$derivedSource = Join-Path $outputRoot 'rc3_native_menu.emulator.c'
$hookAdapter = Join-Path $PSScriptRoot 'rc3_vita3k_hooks.h'
$null = Read-BuildInput $hookAdapter 'hook_adapter'
$adapterInclude = '#include "' + $hookAdapter.Replace('\', '/') + '"' + "`n"
$derivedText = $adapterInclude + $sourceText.Replace($oldLookup, 'taiGetModuleInfo("NetBootVita", &tai_info)')
if ($TestHarness) {
    $testHarnessPath = Join-Path $PSScriptRoot 'rc3_vita3k_test.h'
    $null = Read-BuildInput $testHarnessPath 'test_harness'
    $testCallSite = '    arena_damage_service();'
    if (($derivedText.Split(@($testCallSite), [StringSplitOptions]::None).Length - 1) -ne 1) {
        throw 'Expected exactly one arena test-service call site.'
    }
    $derivedText = "static void rc3emu_test_service(void);`n" + $derivedText.Replace($testCallSite, $testCallSite + "`n    rc3emu_test_service();")
    $derivedText += "`n" + '#include "' + (Join-Path $PSScriptRoot 'rc3_vita3k_test.h').Replace('\', '/') + '"' + "`n"
}
if ($CrateDiagnostics) {
    # Resolve beside the selected source, including isolated source snapshots.
    # Never silently fall back to a different version of the include.
    $crateDiagnosticsPath = Join-Path (Split-Path -Parent $source) 'rc3_arena_crate_diag.inc'
    $null = Read-BuildInput $crateDiagnosticsPath 'crate_diagnostics'
    $crateReplacements = @(
        @('static void arena_crate_service(void);', "static void arena_crate_service(void);`nstatic void arena_crate_diag_service(void);`nstatic void arena_crate_diag_poll(uintptr_t m, unsigned int raw_slot, uintptr_t accepted_hit);`nstatic void arena_crate_diag_release(void);"),
        @('    arena_crate_service();', "    arena_crate_diag_service();`n    arena_crate_service();"),
        @('            uintptr_t hit = get_hit(m, 0x0B030001u, 0);', "            unsigned int raw_slot = *(volatile uint8_t *)(m + 0xA8u);`n            uintptr_t hit = get_hit(m, 0x0B030001u, 0);`n            arena_crate_diag_poll(m, raw_slot, hit);"),
        @('static void release_arena_damage_service(void) {', "static void release_arena_damage_service(void) {`n    arena_crate_diag_release();")
    )
    foreach ($replacement in $crateReplacements) {
        if (($derivedText.Split(@($replacement[0]), [StringSplitOptions]::None).Length - 1) -ne 1) {
            throw "Expected exactly one crate diagnostic callout: $($replacement[0])"
        }
        $derivedText = $derivedText.Replace($replacement[0], $replacement[1])
    }
    $derivedText += "`n" + '#include "' + $crateDiagnosticsPath.Replace('\', '/') + '"' + "`n"
}
[IO.File]::WriteAllText($derivedSource, $derivedText)
$derivedHash = (Get-FileHash -LiteralPath $derivedSource).Hash
$elf = Join-Path $outputRoot 'rc3_emulator.elf'
$velf = Join-Path $outputRoot 'rc3_emulator.velf'
$suprx = Join-Path $outputRoot 'rc3_emulator.suprx'
Assert-BuildInputsUnchanged
# Reserve SDK module/import metadata before the next ELF load segment.
& "$sdkBin\arm-vita-eabi-gcc.exe" -DRC3_LOBBY_TEST -O2 -Wall -Wextra -Werror -nostdlib '-Wl,-e,module_start' '-Wl,-q' '-Wl,--defsym,__sce_headroom=0x1000' '-I' (Split-Path -Parent $source) -o $elf $derivedSource -ltaihen_stub -lSceLibc_stub_weak -lSceLibKernel_stub_weak -lSceKernelModulemgr_stub -lSceKernelThreadMgr_stub -lSceIofilemgr_stub -lSceCtrl_stub -lgcc
if ($LASTEXITCODE -ne 0) { throw 'Emulator plugin compilation failed' }
Assert-BuildInputsUnchanged
if ((Get-FileHash -LiteralPath $derivedSource).Hash -ne $derivedHash) { throw 'Derived source changed during compilation; discard this candidate and rebuild.' }
& "$sdkBin\vita-elf-create.exe" -e $exports $elf $velf
if ($LASTEXITCODE -ne 0) { throw 'Emulator plugin ELF conversion failed' }
& "$sdkBin\vita-make-fself.exe" $velf $suprx
if ($LASTEXITCODE -ne 0) { throw 'Emulator plugin packaging failed' }
Assert-BuildInputsUnchanged
$manifest = [ordered]@{
    source = $source
    source_sha256 = $buildInputs[$source].sha256
    source_includes = @($buildInputs.Values | Where-Object { $_.role -eq 'source_include' } | Sort-Object { $_.path } | ForEach-Object {
        [ordered]@{ path = $_.path; sha256 = $_.sha256 }
    })
    inputs_verified_unchanged = $true
    input_snapshots = @($buildInputs.Values | Sort-Object { $_.path } | ForEach-Object {
        [ordered]@{ path = $_.path; role = $_.role; sha256 = $_.sha256 }
    })
    adaptation = 'TAI_MAIN_MODULE -> NetBootVita; emulator-only validated manual hooks for allocator, particle and frontend short prologues'
    hook_adapter = $hookAdapter
    hook_adapter_sha256 = $buildInputs[$hookAdapter].sha256
    test_harness = [bool]$TestHarness
    test_harness_sha256 = if ($TestHarness) { $buildInputs[$testHarnessPath].sha256 } else { $null }
    crate_diagnostics = [bool]$CrateDiagnostics
    crate_diagnostics_path = if ($CrateDiagnostics) { $crateDiagnosticsPath } else { $null }
    crate_diagnostics_sha256 = if ($CrateDiagnostics) { $buildInputs[$crateDiagnosticsPath].sha256 } else { $null }
    derived_source_sha256 = $derivedHash
    output = $suprx
    output_sha256 = (Get-FileHash -LiteralPath $suprx).Hash
}
$manifest | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $outputRoot 'build-manifest.json') -Encoding UTF8
$manifest | ConvertTo-Json
