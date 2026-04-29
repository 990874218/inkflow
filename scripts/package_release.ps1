param(
    [string]$BuildDir = ".\build",
    [string]$Config = "Release",
    [string]$QtBinDir = "",
    [string]$OutputRoot = ".\dist",
    [string]$DeployCacheRoot = ".\.deploy-cache",
    [string]$Version = "1.0.0",
    [switch]$NoDeployCache,
    [switch]$SkipQtDeploy,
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

function Copy-DirFast {
    param(
        [string]$Source,
        [string]$Destination
    )
    Ensure-Dir $Destination
    $null = robocopy $Source $Destination /E /R:1 /W:1 /NFL /NDL /NJH /NJS /NP
    if ($LASTEXITCODE -gt 7) {
        throw "robocopy failed with code $LASTEXITCODE (source: $Source, destination: $Destination)"
    }
}

$resolvedBuild = Resolve-Path $BuildDir
$exePath = Join-Path $resolvedBuild.Path $Config
$exePath = Join-Path $exePath "InkFlow.exe"
if (-not (Test-Path $exePath)) {
    $exePath = Join-Path $resolvedBuild.Path "InkFlow.exe"
}
if (-not (Test-Path $exePath)) {
    throw "InkFlow.exe not found. Build Release first."
}

$windeployqt = $null
if (-not $SkipQtDeploy) {
    $windeployqt = Resolve-ExePath -PreferredPath (Join-Path $QtBinDir "windeployqt.exe") -CmdName "windeployqt.exe"
}

$stamp = Get-Date -Format "yyyyMMdd-HHmmss"
$releaseRoot = Join-Path $OutputRoot "InkFlow-$Version-$stamp"
$appDir = Join-Path $releaseRoot "app"
$logsDir = Join-Path $releaseRoot "logs"
$updatesDir = Join-Path $releaseRoot "updates"

Ensure-Dir $releaseRoot
Ensure-Dir $appDir
Ensure-Dir $logsDir
Ensure-Dir $updatesDir

$cacheHit = $false
$cacheDir = $null
if (-not $NoDeployCache -and -not $SkipQtDeploy) {
    Ensure-Dir $DeployCacheRoot
    $exeHash = (Get-FileHash -Path $exePath -Algorithm SHA256).Hash
    $cacheKey = "$exeHash-$Config"
    $cacheDir = Join-Path $DeployCacheRoot $cacheKey
    $cacheReadyFlag = Join-Path $cacheDir ".cache-ready"
    if (Test-Path $cacheReadyFlag) {
        Copy-DirFast -Source $cacheDir -Destination $appDir
        $cacheHit = $true
        Write-Host "Deploy cache hit: reused Qt runtime from $cacheDir"
    }
}

Copy-Item $exePath (Join-Path $appDir "InkFlow.exe") -Force
if (Test-Path ".\translations") {
    Copy-Item ".\translations" (Join-Path $appDir "translations") -Recurse -Force
}
if (Test-Path ".\updates\update.json") {
    Copy-Item ".\updates\update.json" (Join-Path $updatesDir "update.json") -Force
}

if (-not $SkipQtDeploy -and -not $cacheHit) {
    & $windeployqt --release --compiler-runtime --dir $appDir (Join-Path $appDir "InkFlow.exe")
    if ($LASTEXITCODE -ne 0) {
        throw "windeployqt failed with code $LASTEXITCODE"
    }

    if (-not $NoDeployCache) {
        if (Test-Path $cacheDir) {
            Remove-Item -Path $cacheDir -Recurse -Force
        }
        Ensure-Dir $cacheDir
        Copy-DirFast -Source $appDir -Destination $cacheDir
        New-Item -Path (Join-Path $cacheDir ".cache-ready") -ItemType File -Force | Out-Null
        Write-Host "Deploy cache updated: $cacheDir"
    }
}

if ($SkipQtDeploy) {
    Write-Host "SkipQtDeploy enabled: skipped Qt runtime deployment."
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
