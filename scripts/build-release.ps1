<#
.SYNOPSIS
    Builds and packages a versioned Windows release of Tanktics.
.DESCRIPTION
    Orchestrates dependency discovery (or optional installation), asset preparation,
    C++17/SDL3 native compilation + self-test, and versioned Windows ZIP packaging.
#>
param(
    [string]$Version = '0.1',
    [string]$Output = '',
    [string]$Compiler = '',
    [string]$SDLRoot = '',
    [switch]$InstallDeps,
    [switch]$SkipSelfTest
)

$ErrorActionPreference = 'Stop'
$ProjectRoot = Split-Path -Parent $PSScriptRoot
$NativeRoot = Join-Path $ProjectRoot 'native-prototype'
$DepsRoot = Join-Path $NativeRoot 'deps'

if ([string]::IsNullOrWhiteSpace($Version) -or $Version -notmatch '^[0-9A-Za-z._-]+$') {
    throw "Invalid release version '$Version'. Use only alphanumeric characters, dots, underscores, or hyphens."
}

if ([string]::IsNullOrWhiteSpace($Output)) {
    $Output = Join-Path $ProjectRoot ("out/release-v$Version")
}
$Output = [IO.Path]::GetFullPath($Output)

# 1. Verify original game data exists before attempting asset extraction or packaging.
$TankData = Join-Path $ProjectRoot 'game/data/tankdata.bin'
if (-not (Test-Path -LiteralPath $TankData)) {
    throw "Missing original game data at '$TankData'. Place your original Tanktics game files in 'game/' before building a release."
}

# 2. Optionally install local LLVM-MinGW + SDL3 dependencies when requested.
if ($InstallDeps) {
    & (Join-Path $NativeRoot 'install-local-deps.ps1')
    if ($LASTEXITCODE -ne 0) { throw 'Local dependency installation failed.' }
}

# 3. Auto-discover compiler and SDL3 root from native-prototype/deps if not explicitly provided.
if ([string]::IsNullOrWhiteSpace($Compiler)) {
    $FoundClang = Get-ChildItem -LiteralPath (Join-Path $DepsRoot 'llvm') -Recurse -Filter 'clang++.exe' -ErrorAction SilentlyContinue |
        Where-Object { $_.Directory.Name -eq 'bin' } |
        Select-Object -First 1
    if (-not $FoundClang) {
        throw "Compiler not specified and not found under '$DepsRoot\llvm'. Pass -Compiler or run with -InstallDeps."
    }
    $Compiler = $FoundClang.FullName
}

if ([string]::IsNullOrWhiteSpace($SDLRoot)) {
    $FoundSdl = Get-ChildItem -LiteralPath (Join-Path $DepsRoot 'sdl') -Recurse -Filter 'SDL3.dll' -ErrorAction SilentlyContinue |
        Where-Object { $_.FullName -match 'x86_64-w64-mingw32[\\/]bin[\\/]' } |
        Select-Object -First 1
    if (-not $FoundSdl) {
        throw "SDLRoot not specified and not found under '$DepsRoot\sdl'. Pass -SDLRoot or run with -InstallDeps."
    }
    $SDLRoot = $FoundSdl.Directory.Parent.FullName
}

$Compiler = (Resolve-Path -LiteralPath $Compiler).Path
$SDLRoot = (Resolve-Path -LiteralPath $SDLRoot).Path

# 4. Prepare assets and compile native-prototype/bin/tanktics-menu.exe.
Write-Host "Building Tanktics v$Version..."
& (Join-Path $NativeRoot 'build.ps1') -Compiler $Compiler -SDLRoot $SDLRoot
if ($LASTEXITCODE -ne 0) { throw 'Native build failed.' }

$BinDir = Join-Path $NativeRoot 'bin'
$ExePath = Join-Path $BinDir 'tanktics-menu.exe'
if (-not $SkipSelfTest) {
    & $ExePath --self-test | Out-Host
    if ($LASTEXITCODE -ne 0) { throw "Native self-test failed with exit code $LASTEXITCODE." }
}

# 5. Package versioned Windows ZIPs when runtime manifest + licenses are present.
$ManifestPath = Join-Path $ProjectRoot 'manifest.json'
$HighScoresPath = Join-Path $ProjectRoot 'game/data/hstable'
$LicensesDir = Join-Path $BinDir 'licenses'
if (-not (Test-Path -LiteralPath $LicensesDir)) {
    $LicensesDir = $BinDir
}

if ((Test-Path -LiteralPath $ManifestPath) -and (Test-Path -LiteralPath $HighScoresPath)) {
    if (Test-Path -LiteralPath $Output) {
        throw "Output folder already exists: '$Output'. Choose a clean folder or bump -Version."
    }
    & (Join-Path $PSScriptRoot 'package-windows.ps1') `
        -Runtime $ProjectRoot `
        -Manifest $ManifestPath `
        -Executable $ExePath `
        -Libraries $BinDir `
        -Licenses $LicensesDir `
        -HighScores $HighScoresPath `
        -Compiler $Compiler `
        -Output $Output
    if ($LASTEXITCODE -ne 0) { throw 'Windows release packaging failed.' }

    $FullZip = Join-Path $Output 'Tanktics-Windows.zip'
    $VersionedFullZip = Join-Path $Output "Tanktics-Windows-v$Version.zip"
    if (Test-Path -LiteralPath $FullZip) {
        Move-Item -LiteralPath $FullZip -Destination $VersionedFullZip -Force
    }
    $UpdateZip = Join-Path $Output 'Tanktics-Windows-Update.zip'
    $VersionedUpdateZip = Join-Path $Output "Tanktics-Windows-Update-v$Version.zip"
    if (Test-Path -LiteralPath $UpdateZip) {
        Move-Item -LiteralPath $UpdateZip -Destination $VersionedUpdateZip -Force
    }
    Write-Host "Release v$Version packaged at: $Output"
} else {
    Write-Warning "Skipping ZIP packaging (missing manifest.json or game/data/hstable). Compiled executable is at: $ExePath"
}
