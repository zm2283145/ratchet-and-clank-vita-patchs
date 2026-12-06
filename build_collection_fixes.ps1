$ErrorActionPreference = 'Stop'
$toolbin = if ($env:VITASDK) { Join-Path $env:VITASDK 'bin' } else { 'C:\vitasdk\bin' }
if (-not (Test-Path -LiteralPath (Join-Path $toolbin 'arm-vita-eabi-gcc.exe'))) {
    throw "VitaSDK not found at $toolbin. Set VITASDK to your VitaSDK directory."
}
Push-Location $PSScriptRoot
try {
    & "$toolbin\arm-vita-eabi-gcc.exe" -std=gnu11 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -nostdlib '-Wl,-e,module_start' '-Wl,-q' -o rc_collection_fixes.elf rc1_combined_fixes.c -ltaihen_stub -lSceFios2_stub_weak -lSceLibc_stub_weak -lSceLibKernel_stub_weak -lSceKernelModulemgr_stub -lSceKernelThreadMgr_stub -lSceIofilemgr_stub -lSceCtrl_stub -lSceGxm_stub -lgcc
    if ($LASTEXITCODE -ne 0) { throw 'C compilation failed' }
    & "$toolbin\vita-elf-create.exe" -e exports_collection_fixes.yml rc_collection_fixes.elf rc_collection_fixes.velf
    if ($LASTEXITCODE -ne 0) { throw 'Vita ELF conversion failed' }
    & "$toolbin\vita-make-fself.exe" rc_collection_fixes.velf rc_collection_fixes.suprx
    if ($LASTEXITCODE -ne 0) { throw 'suprx packaging failed' }
    Get-FileHash .\rc_collection_fixes.suprx -Algorithm SHA256
} finally {
    Pop-Location
}
