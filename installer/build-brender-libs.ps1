[CmdletBinding()]
param(
    [string]$SourceDirectory = (Join-Path $PSScriptRoot "..\BREN\UPSTREAM"),
    [string]$OutputDirectory = (Join-Path $PSScriptRoot "..\elib\WINUS")
)

$ErrorActionPreference = "Stop"

$dmake = Get-Command dmake -ErrorAction SilentlyContinue
if (-not $dmake) {
    throw "dmake was not found. Install the Windows dmake executable and run this script from an x86 Visual Studio developer environment."
}

$source = (Resolve-Path $SourceDirectory).Path
$env:BASE_DIR = $source
$env:MAKE_EXT = ".MSC"
$env:BUILD = "RELEASE"
$env:BASE_TYPE = "FIXED"
$env:BLD_BASE = "bld"
$env:STATIC = "static"
$env:DEBUG = "0"

New-Item -ItemType Directory -Force -Path (Join-Path $source "lib") | Out-Null

foreach ($part in @("FW", "ZB", "FMT")) {
    $directory = Join-Path $source $part
    Push-Location $directory
    try {
        Write-Host "Building BRender $part library..."
        & $dmake.Source
        if ($LASTEXITCODE -ne 0) {
            throw "BRender $part build failed with exit code $LASTEXITCODE"
        }
    }
    finally {
        Pop-Location
    }
}

New-Item -ItemType Directory -Force -Path $OutputDirectory | Out-Null
foreach ($library in @("brfwmxr.lib", "brzbmxr.lib", "brfmmxr.lib")) {
    $built = Join-Path (Join-Path $source "lib") $library
    if (-not (Test-Path -LiteralPath $built -PathType Leaf)) {
        throw "Expected BRender output was not produced: $built"
    }
    Copy-Item -LiteralPath $built -Destination (Join-Path $OutputDirectory $library) -Force
}

Write-Host "BRender libraries restored to $OutputDirectory"
