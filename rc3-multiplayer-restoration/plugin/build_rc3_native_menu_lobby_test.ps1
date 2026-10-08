$ErrorActionPreference = 'Stop'
$toolbin = if ($env:VITASDK) { Join-Path $env:VITASDK 'bin' } else { 'C:\vitasdk\bin' }
if (-not (Test-Path -LiteralPath (Join-Path $toolbin 'arm-vita-eabi-gcc.exe'))) {
    throw "VitaSDK not found at $toolbin. Set VITASDK to your VitaSDK directory."
}
# vita-elf-create appends module/import metadata to the executable segment.
# The SDK's __sce_headroom linker symbol reserves room before the next load
# segment. Without it a near-64KiB boundary can leave too little room and the
# installed Windows converter terminates with heap corruption. Verify the ELF
# directly so a SDK that ignores this optional symbol fails before conversion.
function Assert-SceMetadataHeadroom([string]$Path, [uint64]$Minimum = 0x1000) {
    $elfBytes = [IO.File]::ReadAllBytes($Path)
    if ($elfBytes.Length -lt 52 -or $elfBytes[0] -ne 0x7F -or
        $elfBytes[1] -ne 0x45 -or $elfBytes[2] -ne 0x4C -or
        $elfBytes[3] -ne 0x46 -or $elfBytes[4] -ne 1 -or $elfBytes[5] -ne 1) {
        throw "Expected a little-endian ELF32 executable: $Path"
    }
    $elfEntry = [uint64][BitConverter]::ToUInt32($elfBytes, 24)
    $programOffset = [uint64][BitConverter]::ToUInt32($elfBytes, 28)
    $programSize = [uint64][BitConverter]::ToUInt16($elfBytes, 42)
    $programCount = [uint64][BitConverter]::ToUInt16($elfBytes, 44)
    if ($programSize -lt 32 -or $programCount -lt 1 -or $programCount -gt 64 -or
        $programOffset + $programSize * $programCount -gt $elfBytes.Length) {
        throw "Invalid ELF program-header table: $Path"
    }
    $loadSegments = @()
    for ($segmentIndex = 0; $segmentIndex -lt $programCount; $segmentIndex++) {
        $headerOffset = [int]($programOffset + $segmentIndex * $programSize)
        if ([BitConverter]::ToUInt32($elfBytes, $headerOffset) -ne 1) { continue }
        $loadSegments += [pscustomobject]@{
            Address = [uint64][BitConverter]::ToUInt32($elfBytes, $headerOffset + 8)
            Size = [uint64][BitConverter]::ToUInt32($elfBytes, $headerOffset + 20)
            Flags = [BitConverter]::ToUInt32($elfBytes, $headerOffset + 24)
        }
    }
    $entrySegments = @($loadSegments | Where-Object {
        ($_.Flags -band 1) -and $elfEntry -ge $_.Address -and
        $elfEntry -lt $_.Address + $_.Size
    })
    if ($entrySegments.Count -ne 1) { throw "Cannot identify the executable entry segment: $Path" }
    $entrySegment = $entrySegments[0]
    $followingSegments = @($loadSegments | Where-Object {
        $_.Address -gt $entrySegment.Address
    } | Sort-Object Address)
    if ($followingSegments.Count -lt 1) { throw "Cannot verify the following load segment: $Path" }
    $metadataStart = $entrySegment.Address + $entrySegment.Size
    $metadataStart += (4 - ($metadataStart % 4)) % 4
    $nextAddress = $followingSegments[0].Address
    if ($nextAddress -lt $metadataStart -or $nextAddress - $metadataStart -lt $Minimum) {
        throw ("Insufficient SCE metadata space: executable end 0x{0:X}, next load 0x{1:X}; need at least 0x{2:X}. SDK linker must honor __sce_headroom." -f
            $metadataStart, $nextAddress, $Minimum)
    }
    Write-Host ("Verified SCE metadata headroom: 0x{0:X} bytes before next load segment." -f ($nextAddress - $metadataStart))
}
Push-Location $PSScriptRoot
try {
    $buildRoot = Split-Path -Parent $PSScriptRoot
    $buildElf = Join-Path $buildRoot 'rc3_native_menu_lobby_test.build.elf'
    $buildVelf = Join-Path $buildRoot 'rc3_native_menu_lobby_test.build.velf'
    $buildSuprx = Join-Path $buildRoot 'rc3_native_menu_lobby_test.build.suprx'
    & "$toolbin\arm-vita-eabi-gcc.exe" -DRC3_LOBBY_TEST -O2 -Wall -Wextra -Werror -nostdlib '-Wl,-e,module_start' '-Wl,-q' '-Wl,--defsym,__sce_headroom=0x1000' -o $buildElf rc3_native_menu.c -ltaihen_stub -lSceLibc_stub_weak -lSceLibKernel_stub_weak -lSceKernelModulemgr_stub -lSceKernelThreadMgr_stub -lSceIofilemgr_stub -lSceCtrl_stub -lgcc
    if ($LASTEXITCODE -ne 0) { throw 'C compilation failed' }
    Assert-SceMetadataHeadroom $buildElf
    & "$toolbin\vita-elf-create.exe" -e exports_rc3_native_menu.yml $buildElf $buildVelf
    if ($LASTEXITCODE -ne 0) { throw 'Vita ELF conversion failed' }
    & "$toolbin\vita-make-fself.exe" $buildVelf $buildSuprx
    if ($LASTEXITCODE -ne 0) { throw 'suprx packaging failed' }
    $finalSuprx = Join-Path $buildRoot 'rc3_native_menu_lobby_test.suprx'
    Copy-Item -LiteralPath $buildSuprx -Destination $finalSuprx -Force
    Get-FileHash $finalSuprx -Algorithm SHA256
} finally {
    Pop-Location
}
