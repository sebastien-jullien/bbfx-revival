# lint.ps1 — analyse statique du code de BBFx (.clang-tidy) avec le clang-tidy de Visual Studio.
#
#   .\tools\lint.ps1                    # tout src/
#   .\tools\lint.ps1 -Only src/core     # un dossier
#
# Les réglages de compilation sont relus dans les projets Visual Studio déjà construits. Rend 1 si une alerte
# grave reste ; le relevé complet va dans -Out.
param(
    [string]$BuildDir = "build/windows-release",
    [string]$Only = "src",
    [string]$Out = "lint.txt",
    [int]$Parallel = 6
)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$tidy = Get-ChildItem "${env:ProgramFiles(x86)}\Microsoft Visual Studio", "$env:ProgramFiles\Microsoft Visual Studio" -Directory -ErrorAction SilentlyContinue |
    ForEach-Object { Get-ChildItem $_.FullName -Directory } |
    ForEach-Object { Join-Path $_.FullName "VC\Tools\Llvm\x64\bin\clang-tidy.exe" } | Where-Object { Test-Path $_ } | Select-Object -Last 1
if (-not $tidy) { throw "clang-tidy est introuvable : ajoutez « Outils Clang » à Visual Studio." }

$build = if ([IO.Path]::IsPathRooted($BuildDir)) { $BuildDir } else { Join-Path $root $BuildDir }

# Dossiers d'en-têtes et définitions de chaque cible, tels que CMake les a écrits.
function Read-Project([string]$path) {
    $text = Get-Content $path -Raw -Encoding UTF8
    $release = [regex]::Match($text, "(?s)<ItemDefinitionGroup Condition=`"[^`"]*Release\|x64[^`"]*`">.*?</ItemDefinitionGroup>").Value
    $own = [regex]::Match($release, "(?s)<ClCompile>.*?</ClCompile>").Value
    $folders = ([regex]::Match($own, "<AdditionalIncludeDirectories>(.*?)</AdditionalIncludeDirectories>").Groups[1].Value -split ";") | Where-Object { $_ -and $_ -notmatch "%\(" }
    $outside = [regex]::Matches($own, '/external:I "?([^";<]+?)"?(?=\s|<|$)') | ForEach-Object { $_.Groups[1].Value }
    $defines = ([regex]::Match($own, "<PreprocessorDefinitions>(.*?)</PreprocessorDefinitions>").Groups[1].Value -split ";") | Where-Object { $_ -and $_ -notmatch "%\(|CMAKE_INTDIR" }
    @{ Folders = $folders; Outside = $outside; Defines = $defines
       Files = [regex]::Matches($text, '<ClCompile Include="([^"]+\.cpp)"') | ForEach-Object { $_.Groups[1].Value } }
}

$jobs = foreach ($target in "bbfx-core", "bbfx-studio", "bbfx") {
    $project = Join-Path $build "$target.vcxproj"
    if (-not (Test-Path $project)) { throw "$project est absent : lancez une compilation d'abord, ou donnez -BuildDir." }
    $read = Read-Project $project
    foreach ($file in $read.Files) {
        if ($file -notlike (Join-Path $root ($Only -replace "/", "\")) + "*") { continue }
        [pscustomobject]@{ File = $file; Read = $read }
    }
}
Write-Host "$($jobs.Count) fichiers à analyser"
$outPath = if ([IO.Path]::IsPathRooted($Out)) { $Out } else { Join-Path $root $Out }
$pool = [runspacefactory]::CreateRunspacePool(1, $Parallel); $pool.Open()
$running = foreach ($job in $jobs) {
    # /std:c++latest : le clang-tidy livré avec Visual Studio 2019 ne connaît pas encore /std:c++20.
    $options = @("--quiet", $job.File, "--", "--driver-mode=cl", "/std:c++latest", "/EHsc", "/MD", "/permissive-", "/utf-8", "-Wno-everything", "-D_ALLOW_COMPILER_AND_STL_VERSION_MISMATCH")
    $options += $job.Read.Folders | ForEach-Object { "/I$_" }
    $options += $job.Read.Outside | ForEach-Object { "-imsvc$_" }
    $options += $job.Read.Defines | ForEach-Object { "/D$_" }
    $shell = [powershell]::Create().AddScript({ param($exe, $arguments) & $exe $arguments 2>$null }).AddArgument($tidy).AddArgument($options)
    $shell.RunspacePool = $pool
    @{ Shell = $shell; Handle = $shell.BeginInvoke(); File = $job.File }
}
$lines = foreach ($one in $running) { $one.Shell.EndInvoke($one.Handle); $one.Shell.Dispose() }
$pool.Close()
$lines = $lines | Where-Object { $_ }
$lines | Out-File $outPath -Encoding utf8
$alerts = $lines | Where-Object { $_ -match "(warning|error): .*\[(.+)\]$" } | Sort-Object -Unique
$alerts | ForEach-Object { if ($_ -match "\[([^\]]+)\]$") { $Matches[1] -replace ",-warnings-as-errors", " (grave)" } } | Group-Object | Sort-Object Count -Descending |
    ForEach-Object { Write-Host ("{0,5}  {1}" -f $_.Count, $_.Name) }
$serious = @($alerts | Where-Object { $_ -match "error: " })
Write-Host "$($alerts.Count) alertes, dont $($serious.Count) graves. Relevé : $outPath"
exit [int]($serious.Count -gt 0)
