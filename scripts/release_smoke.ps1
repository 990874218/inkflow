param(
    [string]$DistDir = ".\dist",
    [string]$Version = "1.0.0"
)

$ErrorActionPreference = "Stop"

function Fail {
    param([string]$Message)
    Write-Error $Message
    exit 1
}

if (-not (Test-Path $DistDir)) {
    Fail "Dist directory not found: $DistDir"
}

$latest = Get-ChildItem -Path $DistDir -Directory | Where-Object { $_.Name -like "InkFlow-$Version-*" } |
    Sort-Object LastWriteTime -Descending | Select-Object -First 1

if (-not $latest) {
    Fail "No packaged release found for version $Version in $DistDir"
}

$root = $latest.FullName
$required = @(
    "app\InkFlow.exe",
    "release-manifest.json",
    "updates\update.json"
)

foreach ($rel in $required) {
    $path = Join-Path $root $rel
    if (-not (Test-Path $path)) {
        Fail "Missing required artifact: $path"
    }
}

$updateFile = Join-Path $root "updates\update.json"
$update = Get-Content $updateFile -Raw | ConvertFrom-Json
if (-not $update.version -or -not $update.url -or -not $update.sha256) {
    Fail "update.json missing required fields (version/url/sha256)"
}

Write-Host "Release smoke check passed: $root"
