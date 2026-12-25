[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$FfmpegPackageDirectory,
    [Parameter(Mandatory = $true)]
    [string]$ApplicationDirectory
)

$ErrorActionPreference = "Stop"
$source = (Resolve-Path -LiteralPath $FfmpegPackageDirectory).Path
$application = [System.IO.Path]::GetFullPath($ApplicationDirectory)
$sourceBin = Join-Path $source "bin"
$encoder = Join-Path $sourceBin "ffmpeg.exe"
if (-not (Test-Path -LiteralPath $encoder -PathType Leaf)) {
    throw "The selected package must contain bin\ffmpeg.exe."
}

# Ensure the packaged build can encode both primary video formats.
$encoderInfo = (& $encoder -hide_banner -encoders 2>&1 | Out-String)
if ($LASTEXITCODE -ne 0 -or $encoderInfo -notmatch "libx264" -or $encoderInfo -notmatch "libvpx-vp9") {
    throw "The selected build must include H.264 (libx264) and VP9 (libvpx-vp9) encoders."
}

# Keep the exact build notices with the redistributed encoder.
$noticeFiles = Get-ChildItem -LiteralPath $source -Recurse -File | Where-Object {
    $_.Name.StartsWith("COPYING", [StringComparison]::OrdinalIgnoreCase) -or
    $_.Name.StartsWith("LICENSE", [StringComparison]::OrdinalIgnoreCase) -or
    $_.Name.StartsWith("NOTICE", [StringComparison]::OrdinalIgnoreCase) -or
    $_.Name.StartsWith("README", [StringComparison]::OrdinalIgnoreCase) -or
    $_.Name.StartsWith("GPL", [StringComparison]::OrdinalIgnoreCase) -or
    $_.Name.StartsWith("LGPL", [StringComparison]::OrdinalIgnoreCase)
}
if (-not $noticeFiles) {
    throw "No licence notices were found. Refusing to stage this encoder package."
}

$binDestination = Join-Path $application "tools\ffmpeg\bin"
$licenceDestination = Join-Path $application "tools\ffmpeg\licenses"
New-Item -ItemType Directory -Force -Path $binDestination | Out-Null
New-Item -ItemType Directory -Force -Path $licenceDestination | Out-Null
# Copy the whole bin folder so shared-library builds retain their DLL dependencies.
Get-ChildItem -LiteralPath $sourceBin -File | Copy-Item -Destination $binDestination -Force

foreach ($notice in $noticeFiles) {
    $relative = $notice.FullName.Substring($source.Length).TrimStart([char]92)
    $destination = Join-Path $licenceDestination $relative
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $destination) | Out-Null
    Copy-Item -LiteralPath $notice.FullName -Destination $destination -Force
}

Write-Host "Bundled video encoder staged at $binDestination"
Write-Host "Licence notices copied to $licenceDestination"
Write-Warning "Check the selected build redistribution terms and include any required source-code offer or corresponding source package."
