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
$encoder = Join-Path $source "bin\ffmpeg.exe"
if (-not (Test-Path -LiteralPath $encoder -PathType Leaf)) {
    throw "The selected FFmpeg package must contain bin\ffmpeg.exe."
}

# Preserve the notices supplied by the exact encoder build being redistributed.
$noticeFiles = Get-ChildItem -LiteralPath $source -Recurse -File |
    Where-Object {
        $_.Name -match '^(COPYING|LICENSE|NOTICE|README)(\..*)?foreach ($notice in $noticeFiles) {
    $relative = $notice.FullName.Substring($source.Length).TrimStart('\')
    $destination = Join-Path $licenceDestination $relative
    $parent = Split-Path -Parent $destination
    New-Item -ItemType Directory -Force -Path $parent | Out-Null
    Copy-Item -LiteralPath $notice.FullName -Destination $destination -Force
}

Write-Host "Bundled video encoder staged at $binDestination"
Write-Host "Licence notices copied to $licenceDestination"
Write-Warning "Verify the selected FFmpeg build's redistribution terms and include its corresponding source-code offer/source package where required."
 -or
        $_.Name -match '^(GPL|LGPL|COPYING|LICENSE)'
    }
if (-not $noticeFiles) {
    throw "No FFmpeg licence notices were found. Do not redistribute a build without its required notices."
}

$binDestination = Join-Path $application "tools\ffmpeg\bin"
$licenceDestination = Join-Path $application "tools\ffmpeg\licenses"
New-Item -ItemType Directory -Force -Path $binDestination | Out-Null
New-Item -ItemType Directory -Force -Path $licenceDestination | Out-Null
Copy-Item -LiteralPath $encoder -Destination (Join-Path $binDestination "ffmpeg.exe") -Force
foreach ($notice in $noticeFiles) {
    $relative = $notice.FullName.Substring($source.Length).TrimStart('\')
    $destination = Join-Path $licenceDestination $relative
    $parent = Split-Path -Parent $destination
    New-Item -ItemType Directory -Force -Path $parent | Out-Null
    Copy-Item -LiteralPath $notice.FullName -Destination $destination -Force
}

Write-Host "Bundled video encoder staged at $binDestination"
Write-Host "Licence notices copied to $licenceDestination"
Write-Warning "Verify the selected FFmpeg build's redistribution terms and include its corresponding source-code offer/source package where required."
