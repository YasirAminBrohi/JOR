param(
    [string]$BuildDirectory = "build-release",
    [string]$Destination = "dist"
)

$ErrorActionPreference = "Stop"
$exe = Join-Path $BuildDirectory "JOR.exe"
if (-not (Test-Path -LiteralPath $exe)) { throw "Release executable not found: $exe. Build Release first." }

New-Item -ItemType Directory -Force -Path $Destination | Out-Null
Copy-Item -LiteralPath $exe -Destination (Join-Path $Destination "JOR.exe") -Force
$windeployqt = Get-Command windeployqt -ErrorAction SilentlyContinue
if (-not $windeployqt) { throw "windeployqt was not found on PATH. Run this from a Qt environment." }
& $windeployqt.Source --release --compiler-runtime (Join-Path $Destination "JOR.exe")
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed with exit code $LASTEXITCODE" }

Write-Host "Portable JOR package created at $Destination"
Write-Host "To build an installer, run ISCC against an organization-approved Inno Setup script after validating the package on clean Windows 11."
