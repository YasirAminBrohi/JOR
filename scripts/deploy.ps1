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

# MSYS2's windeployqt does not always copy MinGW and other non-Qt runtime DLLs.
# Walk PE imports for the executable and deployed plugins, and copy only DLLs
# that exist in the active compiler's own bin directory. Windows system DLLs
# are intentionally left to Windows.
$objdump = Get-Command objdump -ErrorAction SilentlyContinue
if ($objdump) {
    $compilerBin = Split-Path -Parent $objdump.Source
    $pending = [System.Collections.Generic.Queue[string]]::new()
    $seen = [System.Collections.Generic.HashSet[string]]::new([System.StringComparer]::OrdinalIgnoreCase)
    $pending.Enqueue((Join-Path $Destination "JOR.exe"))
    Get-ChildItem -LiteralPath $Destination -Recurse -Filter '*.dll' | ForEach-Object { $pending.Enqueue($_.FullName) }
    while ($pending.Count -gt 0) {
        $binary = $pending.Dequeue()
        if (-not $seen.Add([System.IO.Path]::GetFullPath($binary))) { continue }
        $imports = & $objdump.Source -p $binary | Select-String 'DLL Name:\s*(\S+)'
        foreach ($match in $imports) {
            $name = $match.Matches[0].Groups[1].Value
            $source = Join-Path $compilerBin $name
            if (Test-Path -LiteralPath $source -PathType Leaf) {
                $destinationFile = Join-Path $Destination $name
                if (-not (Test-Path -LiteralPath $destinationFile)) { Copy-Item -LiteralPath $source -Destination $destinationFile }
                $pending.Enqueue($destinationFile)
            }
        }
    }
}

Write-Host "Portable JOR package created at $Destination"
Write-Host "To build an installer, run ISCC against an organization-approved Inno Setup script after validating the package on clean Windows 11."
