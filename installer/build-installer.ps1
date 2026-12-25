[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$PayloadDirectory,

    [Parameter(Mandatory = $true)]
    [string]$MainExecutable,

    [string]$Version = "0.1.0",

    [string]$ISCC = ""
)

$ErrorActionPreference = "Stop"
$installerDirectory = Split-Path -Parent $MyInvocation.MyCommand.Path
$repoRoot = Split-Path -Parent $installerDirectory
$payload = (Resolve-Path $PayloadDirectory).Path
$mainExePath = Join-Path $payload $MainExecutable

if (-not (Test-Path -LiteralPath $mainExePath -PathType Leaf)) {
    throw "Main executable not found in payload: $mainExePath"
}

if (-not $ISCC) {
    $candidates = @(
        (Join-Path $env:ProgramFiles "Inno Setup 6\\ISCC.exe"),
        (Join-Path ${env:ProgramFiles(x86)} "Inno Setup 6\\ISCC.exe")
    )
    $ISCC = $candidates | Where-Object { $_ -and (Test-Path -LiteralPath $_) } | Select-Object -First 1
}
if (-not $ISCC -or -not (Test-Path -LiteralPath $ISCC -PathType Leaf)) {
    throw "Inno Setup 6 compiler (ISCC.exe) was not found. Install Inno Setup 6 or pass -ISCC."
}

$dist = Join-Path $repoRoot "dist"
New-Item -ItemType Directory -Force -Path $dist | Out-Null
$payloadForCompiler = $payload.Replace("\\", "\\\\")
$mainExeForCompiler = $MainExecutable.Replace('"', '')
$versionForCompiler = $Version.Replace('"', '')

& $ISCC "/DAppVersion=$versionForCompiler" "/DPayloadDir=$payloadForCompiler" "/DMainExe=$mainExeForCompiler" (Join-Path $installerDirectory "3DMM-Reborn.iss")
if ($LASTEXITCODE -ne 0) {
    throw "Inno Setup failed with exit code $LASTEXITCODE"
}

Write-Host "Installer created in: $(Join-Path $dist 'installer')"
