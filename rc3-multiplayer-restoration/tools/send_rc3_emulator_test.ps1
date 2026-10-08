param(
    [Parameter(Mandatory)][ValidateSet('snapshot','ammo','crate','craten','crates','cratee','cratew','health','bluehealth','redhealth','pad','swing','node','vehicle','turret')][string]$Command,
    [int]$Value = -1,
    [string]$VitaRoot = "$env:APPDATA\Vita3K\Vita3K"
)
$ErrorActionPreference = 'Stop'
if ($Command -eq 'turret' -and ($Value -lt 0 -or $Value -ge 2)) { throw 'Turret test index must be 0..1 for authored objects185/186.' }
if ($Command -eq 'vehicle' -and ($Value -lt 0 -or $Value -ge 2)) { throw 'Vehicle test index must be 0..1 for authored Hoverships43/44.' }
if ($Command -eq 'node' -and ($Value -lt 0 -or $Value -ge 6)) { throw 'Node test index must be 0..5 in authored config order.' }
if ($Command -eq 'pad' -and ($Value -lt 0 -or $Value -ge 8)) { throw 'Pad test index must be 0..7.' }
if ($Command -eq 'swing' -and ($Value -lt 0 -or $Value -ge 14)) { throw 'Swing target test index must be 0..13.' }
if ($Command -eq 'ammo' -and ($Value -lt 0 -or $Value -gt 500)) { throw 'Ammo test value must be 0..500.' }
if ($Command -in @('crate','craten','crates','cratee','cratew') -and ($Value -lt 0 -or $Value -ge 32)) { throw 'Crate test index must be 0..31.' }
if ($Command -in @('health','bluehealth','redhealth') -and ($Value -lt 0 -or $Value -gt 100)) { throw 'Health UI fixture value must be 0..100; live maximum is validated by the emulator helper.' }
$request = Join-Path $VitaRoot 'ux0\data\rc3mp\emulator_test.request'
if (-not (Test-Path -LiteralPath (Split-Path -Parent $request))) { throw 'Emulator test directory is absent.' }
$sequence = 1
if (Test-Path -LiteralPath $request) { $sequence = [int]([IO.File]::ReadAllText($request).Split(' ')[0]) + 1 }
$line = "$sequence $Command $Value"
[IO.File]::WriteAllText($request,$line)
Write-Output $line
