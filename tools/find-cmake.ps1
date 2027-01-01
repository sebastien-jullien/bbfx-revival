<#
Rend le chemin de cmake.exe : celui de extern\cmake s'il est là, sinon celui du PC ou de Visual Studio, à partir de la version 3.26.

    $cmake = .\tools\find-cmake.ps1
    & $cmake --preset windows-release
#>
$own = Join-Path $PSScriptRoot "..\extern\cmake\bin\cmake.exe"
if (Test-Path -LiteralPath $own) { return (Resolve-Path -LiteralPath $own).Path }

# La copie des greffons d'OGRE demande la version 3.26 : un CMake plus ancien est écarté.
$found = @(Get-Command cmake.exe -CommandType Application -All -ErrorAction SilentlyContinue | ForEach-Object { $_.Source })
$vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
if (Test-Path -LiteralPath $vswhere) {
    $found += @(& $vswhere -products * -property installationPath) | ForEach-Object { Join-Path $_ "Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" }
}
$old = @()
foreach ($exe in $found | Where-Object { Test-Path -LiteralPath $_ }) {
    if ((& $exe --version | Select-Object -First 1) -notmatch "(\d+\.\d+)") { continue }
    if ([version]$Matches[1] -ge [version]"3.26") { return $exe }
    $old += "$exe ($($Matches[1]))"
}
$seen = if ($old) { " Trop ancien : " + ($old -join ", ") + "." }
throw "CMake 3.26 ou plus est introuvable.$seen Installez-le depuis https://cmake.org, puis relancez."
