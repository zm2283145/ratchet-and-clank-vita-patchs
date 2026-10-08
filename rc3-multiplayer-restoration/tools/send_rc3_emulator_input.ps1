param(
    [ValidateRange(0,65535)][int]$Buttons = 0,
    [ValidateRange(1,10000)][int]$DurationMs = 120,
    [ValidateRange(0,255)][int]$LeftX = 128,
    [ValidateRange(0,255)][int]$LeftY = 128,
    [ValidateRange(0,255)][int]$RightX = 128,
    [ValidateRange(0,255)][int]$RightY = 128,
    [string]$VitaRoot = "$env:APPDATA\Vita3K\Vita3K"
)
$ErrorActionPreference = 'Stop'
$request = Join-Path $VitaRoot 'ux0\data\rc3mp\emulator_pad.request'
if (-not (Test-Path -LiteralPath (Split-Path -Parent $request))) {
    throw 'Emulator test-controller directory is absent; install and run the helper first.'
}
$sequence = 1
if (Test-Path -LiteralPath $request) {
    $previous = [IO.File]::ReadAllText($request).Split(' ')[0]
    $sequence = [int]$previous + 1
}
$line = '{0} {1:X8} {2} {3} {4} {5} {6}' -f $sequence,$Buttons,$DurationMs,$LeftX,$LeftY,$RightX,$RightY
[IO.File]::WriteAllText($request,$line)
Write-Output $line
