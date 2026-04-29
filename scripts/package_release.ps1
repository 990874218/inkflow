param(
    [string]$BuildDir = ".\build",
    [string]$Config = "Release",
    [string]$QtBinDir = "",
    [string]$OutputRoot = ".\dist",
    [string]$Version = "1.0.0",
    [switch]$CreateInstaller,
    [string]$InnoCompiler = "ISCC.exe"
)

$ErrorActionPreference = "Stop"

function Resolve-ExePath {
    param([string]$PreferredPath, [string]$CmdName)
    if ($PreferredPath -and (Test-Path $PreferredPath)) {
        return (Resolve-Path $PreferredPath).Path
    }
    $cmd = Get-Command $CmdName -ErrorAction SilentlyContinue
    if ($cmd) {
        return $cmd.Source
    }
    throw "Cannot find $CmdName. Please provide explicit path."
}

function Ensure-Dir {
    param([string]$Path)
    if (-not (Test-Path $Path)) {
        New-Item -Path $Path -ItemType Directory | Out-Null
    }
}

$root = (Get-Location).Path
$resolvedBuild = Resolve-Path $BuildDir
$exePath = Join-Path $resolvedBuild.Path $Config
$exePath = Join-Path $exePath "InkFlow.exe"
if (-not (Test-Path $exePath)) {
    $exePath = Join-Path $resolvedBuild.Path "InkFlow.exe"
}
if (-not (Test-Path $exePath)) {
    throw "InkFlow.exe not found. Build Release first."
}

$windeployqt = Resolve-ExePath -PreferredPath (Join-Path $QtBinDir "windeployqt.exe") -CmdName "windeployqt.exe"

$stamp = Get-Date -Format "yyyyMMdd-HHmmss"
$releaseRoot = Join-Path $OutputRoot "InkFlow-$Version-$stamp"
$appDir = Join-Path $releaseRoot "app"
$logsDir = Join-Path $releaseRoot "logs"
$updatesDir = Join-Path $releaseRoot "updates"

Ensure-Dir $releaseRoot
Ensure-Dir $appDir
Ensure-Dir $logsDir
Ensure-Dir $updatesDir

Copy-Item $exePath (Join-Path $appDir "InkFlow.exe") -Force
if (Test-Path ".\translations") {
    Copy-Item ".\translations" (Join-Path $appDir "translations") -Recurse -Force
}
if (Test-Path ".\updates\update.json") {
    Copy-Item ".\updates\update.json" (Join-Path $updatesDir "update.json") -Force
}

& $windeployqt --release --compiler-runtime --dir $appDir (Join-Path $appDir "InkFlow.exe")
if ($LASTEXITCODE -ne 0) {
    throw "windeployqt failed with code $LASTEXITCODE"
}

$manifest = @{
    product = "InkFlow"
    version = $Version
    createdAtUtc = (Get-Date).ToUniversalTime().ToString("o")
    appDir = "app"
    logsDir = "logs"
    updatesDir = "updates"
}
$manifest | ConvertTo-Json -Depth 3 | Out-File -FilePath (Join-Path $releaseRoot "release-manifest.json") -Encoding utf8

if ($CreateInstaller) {
    $iss = ".\scripts\installer.iss"
    if (-not (Test-Path $iss)) {
        throw "Missing installer script: $iss"
    }
    $iscc = Resolve-ExePath -PreferredPath "" -CmdName $InnoCompiler
    & $iscc "/DAppVersion=$Version" "/DReleaseRoot=$releaseRoot" $iss
    if ($LASTEXITCODE -ne 0) {
        throw "Inno Setup compile failed with code $LASTEXITCODE"
    }
}

Write-Host "Release packaged at: $releaseRoot"
