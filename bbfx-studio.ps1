# Lanceur PowerShell de BBFx Studio, à appeler depuis n'importe quel dossier.
# Même usage que le script bash « bbfx-studio » :
#
#   .\bbfx-studio --build lua/demos/demo_studio.lua   # compile puis lance
#   .\bbfx-studio lua/demos/demo_studio.lua           # lance sans compiler
#   .\bbfx-studio --build                             # compile puis lance sans script
#   .\bbfx-studio mon.bbfx-project                   # ouvre un projet
#   .\bbfx-studio --show ignition                    # joue un show livré
#   .\bbfx-studio --render ignition ignition.mp4 --section Drop
#   .\bbfx-studio -Release --build                    # version rapide, pour jouer
#
# Options du lanceur :
#   --build / -b   compile la cible bbfx-studio avant le lancement
#   -Release / -r  utilise la version Release (rapide). Sans elle : Debug
#
# Tout le reste passe au programme, dans l'ordre. Un script ou un projet se donne par son chemin complet,
# ou depuis le dossier courant, ou depuis celui de ce lanceur.

$ErrorActionPreference = "Stop"

$ProjectRoot = $PSScriptRoot

# Lecture des arguments.
$Build   = $false
$Release = $false
$CmdArgs = @()

foreach ($one in $args) {
    $arg = [string]$one
    if ($arg -eq "--build" -or $arg -eq "-b") { $Build = $true; continue }
    if ($arg -eq "-Release" -or $arg -eq "--release" -or $arg -eq "-r") { $Release = $true; continue }
    if ($arg -match "\.(lua|bbfx-project)$" -and -not (Test-Path -LiteralPath $arg)) {
        $InProject = if ([IO.Path]::IsPathRooted($arg)) { $arg } else { Join-Path $ProjectRoot $arg }
        if (Test-Path -LiteralPath $InProject) { $arg = $InProject }
        elseif (-not $arg.StartsWith("-")) { Write-Error "Fichier introuvable : $arg"; exit 1 }
    }
    $CmdArgs += $arg
}

# Debug et Release ont chacun leur préréglage et leur dossier.
if ($Release) { $Preset = "windows-release"; $Config = "Release" }
else          { $Preset = "windows-debug";   $Config = "Debug" }
$BuildDir = Join-Path $ProjectRoot "build\$Preset"
$Exe      = Join-Path $BuildDir "$Config\bbfx-studio.exe"

# Compilation.
if ($Build) {
    Write-Host "[bbfx-studio] Compilation $Config..."
    $CMakeExe = & (Join-Path $ProjectRoot "tools\find-cmake.ps1")
    # Configuration initiale si la cible n'existe pas encore dans la solution.
    if (-not (Test-Path (Join-Path $BuildDir "bbfx-studio.vcxproj"))) {
        Write-Host "[bbfx-studio] Configuration (cmake --preset $Preset)..."
        if (-not $env:VCPKG_ROOT) { $env:VCPKG_ROOT = "C:/vcpkg" }
        Push-Location $ProjectRoot
        try {
            & $CMakeExe --preset $Preset
            if ($LASTEXITCODE -ne 0) { Write-Error "Échec de la configuration CMake (code $LASTEXITCODE)."; exit $LASTEXITCODE }
        }
        finally { Pop-Location }
    }
    & $CMakeExe --build $BuildDir --target bbfx-studio --config $Config
    if ($LASTEXITCODE -ne 0) {
        Write-Error "Échec de la compilation (code $LASTEXITCODE)."
        exit $LASTEXITCODE
    }
    Write-Host "[bbfx-studio] Compilation terminée."
}

if (-not (Test-Path $Exe)) {
    Write-Error "Exécutable introuvable : $Exe`nAstuce : .\bbfx-studio $(if ($Release) { '-Release ' })--build"
    exit 1
}

# L'exécutable se place lui-même dans son dossier au démarrage.
# Une ligne écrite sur la sortie d'erreur n'est pas un échec, même redirigée vers un fichier.
$ErrorActionPreference = "Continue"
& $Exe @CmdArgs
exit $LASTEXITCODE
