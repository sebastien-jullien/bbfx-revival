# Lance une démo du moteur seul : .\run-demo.ps1 demo_geosphere.lua [-Release] [-Build pour compiler avant]
param(
    [string]$Demo = "demo_video.lua",
    [switch]$Release,
    [switch]$Build
)

$ErrorActionPreference = "Stop"

$Config   = if ($Release) { "Release" } else { "Debug" }
$Preset   = "windows-" + $Config.ToLower()
$BuildDir = Join-Path $PSScriptRoot "build\$Preset"
$ExePath  = Join-Path $BuildDir "$Config\bbfx.exe"

$ScriptPath = Join-Path $PSScriptRoot ("lua/demos/" + $Demo)
if (-not (Test-Path -LiteralPath $ScriptPath)) { throw "Démo introuvable : $ScriptPath" }

if ($Build) {
    $CMake = & (Join-Path $PSScriptRoot "tools\find-cmake.ps1")
    if (-not (Test-Path -LiteralPath (Join-Path $BuildDir "bbfx.vcxproj"))) {
        if (-not $env:VCPKG_ROOT) { $env:VCPKG_ROOT = "C:/vcpkg" }
        Push-Location $PSScriptRoot
        try { & $CMake --preset $Preset } finally { Pop-Location }
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }
    & $CMake --build $BuildDir --target bbfx --config $Config
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
if (-not (Test-Path -LiteralPath $ExePath)) {
    throw "Programme introuvable : $ExePath. Astuce : .\run-demo.ps1 $Demo$(if ($Release) { ' -Release' }) -Build"
}

Push-Location $PSScriptRoot
try { & $ExePath $ScriptPath } finally { Pop-Location }
exit $LASTEXITCODE
