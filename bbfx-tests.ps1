# Recette de BBFx : une commande, un verdict, un rapport.
#
#   .\bbfx-tests                        # Debug et Release, tout
#   .\bbfx-tests -Config Release        # une seule version
#   .\bbfx-tests -Only presets,types    # quelques étapes seulement
#   .\bbfx-tests -Build                 # compile avant
#
# Étapes : regression, engine (moteur seul), demos (les 22 démos du moteur, 10 s chacune), autotest, audio, video, types, presets, projects,
#          contents, tempo, graph, studio, effects, plugins, performance (mode spectacle), shortcuts,
#          controllers (MIDI et OSC), outputs, reported (défauts relevés en écrivant la documentation),
#          delivery (export, prises, réglages), show (image du public,
#          enchaînement d'un set), ui (vrais clics),
#          nomic (PC sans micro), startup (arrêt brutal et récupération), port (commande locale),
#          package (Release : le dossier livré, seul, sans les outils de développement), intact.
# Ajoutées par la 3.6.0 : music, score, scene, export, light, many (essaims, grains, formes), clips (vidéo), pack et matrix (contenus
#          livrés et leurs licences), gallery, remote (commandes par le réseau), clock (horloge MIDI), take (prises), loading (arrivées en arrière-plan),
#          link (deux BBFx qui jouent le même show), secondstart (Release : programmes graphiques gardés), speed (Release : temps par image, démarrage, mémoire graphique).
# Ajoutées par la 3.6.1 : safety (code Lua et plugins), files (projets, copies, arrêts), projection (image des sorties),
#          arrivals (ce qu'on ajoute n'arrête pas l'image, premier démarrage), rate (Release : cadence des shows, et avec zéro, une et deux sorties).
# Ajoutées par la 3.7.0 : texts (traductions, glossaire), language (deux langues), ui-fr, shortcuts-fr et studio-fr (les mêmes suites en français),
#          assistant (les 44 outils), answers et answers-fr (l'assistant, avec de faux programmes et un faux service), bridge (le pont, seul puis devant un vrai BBFx).
#
# Aucun son, et rien n'est écrit dans « Documents\BBFx » ni dans « AppData\BBFx » : chaque Studio
# lancé reçoit son propre dossier de réglages. Journaux et rapport : build\tests\<date>.
# Code de sortie : 0 si tout passe, 1 sinon.

param(
    [ValidateSet("Both", "Debug", "Release")] [string]$Config = "Both",
    [string[]]$Only = @(),
    [switch]$Build,
    [int]$Parallel = 3,
    [int]$Limit = 5400,        # durée maximale d'une suite, en secondes : « matrix » en prend 2 100 en Debug
    [string]$BuildDir = "",    # dossier de compilation commun, à la place de build\windows-*
    [string]$OutDir = ""
)

$ErrorActionPreference = "Stop"
$Project = $PSScriptRoot
$CMake   = & (Join-Path $Project "tools\find-cmake.ps1")
$Suites  = "audio", "video", "types", "presets", "projects", "contents", "tempo", "graph", "studio", "effects", "plugins", "performance", "shortcuts", "controllers", "outputs", "delivery", "show", "reported", "ui"
$Suites36 = "music", "score", "scene", "export", "light", "many", "clips", "pack", "matrix", "gallery", "remote", "clock", "take", "loading", "speed"
$Suites361 = "safety", "files", "projection", "arrivals", "rate", "repaired"
$Suites362 = "picture", "keyboard"
$Suites370 = "language", "assistant", "answers"
$Suites380 = "tunnel", "fluid", "camera", "points", "worlds", "graphic", "volumes"
$French  = "ui", "shortcuts", "studio", "answers", "camera"       # rejouées avec l'interface en français, sous le nom « ui-fr »
$Alone   = @("scene", "clips", "video", "clock", "speed", "arrivals", "rate", "camera")       # ces suites mesurent des durées : rien d'autre ne tourne en même temps
$Stages  = @("regression", "engine", "demos", "autotest") + $Suites + $Suites36 + $Suites361 + $Suites362 + $Suites370 + $Suites380 + @($French | ForEach-Object { "$_-fr" }) + @("texts", "link", "bridge", "secondstart", "nomic", "startup", "port", "package", "intact")
$Only    = @($Only | ForEach-Object { $_ -split "," } | Where-Object { $_ })
foreach ($name in $Only) {
    if ($Stages -notcontains $name) { Write-Host "Étape inconnue : $name. Étapes : $($Stages -join ', ')"; exit 1 }
}
function Test-Wanted($stage) { return $Only.Count -eq 0 -or $Only -contains $stage }

if (-not $OutDir) { $OutDir = Join-Path $Project ("build\tests\" + (Get-Date -Format "yyyy-MM-dd_HH-mm-ss")) }
New-Item -ItemType Directory -Force $OutDir | Out-Null
$Configs = if ($Config -eq "Both") { "Debug", "Release" } else { , $Config }
foreach ($cfg in $Configs) { New-Item -ItemType Directory -Force (Join-Path $OutDir $cfg) | Out-Null }
$Results = New-Object System.Collections.ArrayList

function Add-Result($cfg, $stage, $ok, $summary, $failures = @(), $seconds = 0) {
    [void]$Results.Add([pscustomobject]@{ Config = $cfg; Stage = $stage; Ok = [bool]$ok; Summary = $summary
                                          Failures = @($failures); Seconds = [int]$seconds })
    $mark = if ($ok) { "OK   " } else { "ÉCHEC" }
    Write-Host ("  {0}  {1,-8} {2,-11} {3}" -f $mark, $cfg, $stage, $summary)
    foreach ($line in @($failures) | Select-Object -First 8) { Write-Host "           $line" }
}

function Get-BinDir($cfg) {
    $base = if ($BuildDir) { $BuildDir } else { Join-Path $Project ("build\windows-" + $cfg.ToLower()) }
    return Join-Path $base $cfg
}

$script:lastPort = 0
# Lance un programme dans un dossier de réglages à lui. Rend un objet à passer à Wait-Run.
function Start-Run($cfg, $name, $exe, $arguments, $environment = @{}, $userDir = "", $workDir = "") {
    $folder = Join-Path $OutDir "$cfg\$name"
    New-Item -ItemType Directory -Force $folder | Out-Null
    $log = Join-Path $folder "output.log"
    $info = New-Object System.Diagnostics.ProcessStartInfo
    $info.FileName = "$env:SystemRoot\System32\cmd.exe"
    $info.Arguments = '/s /c ""' + $exe + '" ' + $arguments + ' > "' + $log + '" 2>&1"'
    $info.WorkingDirectory = if ($workDir) { $workDir } else { Split-Path $exe }
    $info.UseShellExecute = $false
    $info.CreateNoWindow = $true
    if (-not $userDir) { $userDir = Join-Path $folder "user" }
    $values = @{ BBFX_USER_DIR = $userDir; BBFX_REPO = $Project; SDL_AUDIO_DRIVER = "dummy"; BBFX_MIDI = "off"; BBFX_CAMERA = "off"; BBFX_LANGUAGE = "en"; TEMP = $folder; TMP = $folder }
    # Chaque essai a son port de commande : ni un Studio ouvert ni un autre essai ne le gênent. L'étape « port » contrôle le vrai.
    $script:lastPort = 33300 + ($script:lastPort + 1) % 200
    $values.BBFX_COMMAND_PORT = if ($name -eq "port") { 33195 } else { $script:lastPort }
    foreach ($key in $environment.Keys) { $values[$key] = $environment[$key] }
    foreach ($key in $values.Keys) { $info.EnvironmentVariables[$key] = [string]$values[$key] }
    return [pscustomobject]@{ Config = $cfg; Name = $name; Log = $log; Watch = [Diagnostics.Stopwatch]::StartNew()
                              Process = [Diagnostics.Process]::Start($info) }
}

# Lit un journal même si l'antivirus ou un programme en train de se fermer le tient encore.
function Read-Lines($path) {
    if (-not (Test-Path -LiteralPath $path)) { return @() }
    $file = [IO.File]::Open($path, "Open", "Read", "ReadWrite, Delete")
    try { $text = (New-Object IO.StreamReader($file, [Text.Encoding]::UTF8)).ReadToEnd() } finally { $file.Dispose() }
    return @($text -split "\r?\n")
}

# Attend la fin. Rend le code de sortie et les lignes du journal ; au-delà du délai, arrête le programme.
function Wait-Run($run, $limit) {
    $left = [Math]::Max(1000, $limit * 1000 - $run.Watch.ElapsedMilliseconds)
    $ended = $run.Process.WaitForExit([int]$left)
    if (-not $ended) { & "$env:SystemRoot\System32\taskkill.exe" /T /F /PID $run.Process.Id 2>$null | Out-Null; $run.Process.WaitForExit(5000) | Out-Null }
    $lines = @(Read-Lines $run.Log)
    return [pscustomobject]@{ Ended = $ended; Lines = $lines; Seconds = $run.Watch.Elapsed.TotalSeconds
                              Code = $(if ($ended) { $run.Process.ExitCode } else { -1 }) }
}

function Get-Failures($end) {
    $failures = @($end.Lines | Where-Object { $_ -match "^\s*FAIL" } | ForEach-Object { $_.Trim() })
    if (-not $end.Ended) { $failures += "arrêté : délai dépassé" }
    elseif ($end.Code -ne 0) { $failures += "code de sortie $($end.Code)" }
    return $failures
}

function Complete-Run($run, $limit) {
    $end = Wait-Run $run $limit
    $summary = @($end.Lines | Where-Object { $_ -match "=== Results:|tests passed ===" }) | Select-Object -Last 1
    $failures = @(Get-Failures $end)
    if (-not $summary) { $failures += "pas de résultat : le programme s'est arrêté avant la fin" }
    $text = if ($summary) { $summary.Trim(" =") } else { "aucun résultat" }
    $skipped = @($end.Lines | Where-Object { $_ -match "^\s*NON JUG" }).Count
    if ($skipped) { $text += ", $skipped non jugés (PC occupé)" }
    Add-Result $run.Config $run.Name ($failures.Count -eq 0) $text $failures $end.Seconds
}

# ── Démarrage, arrêt brutal, récupération : une suite de lancements qui se partagent leurs réglages ──
function Invoke-Startup($cfg, $studio) {
    $watch = [Diagnostics.Stopwatch]::StartNew()
    $folder = Join-Path $OutDir "$cfg\startup"
    $user = Join-Path $folder "user"
    New-Item -ItemType Directory -Force $folder | Out-Null
    $state = @{ Pass = 0; Failures = @() }
    $step = {
        param($name, $expected = 0, $extra = "")
        $run = Start-Run $cfg "startup\$name" $studio ("lua/tests/v353_startup.lua " + $extra) @{ BBFX_STEP = $name; BBFX_STEP_DIR = $folder } $user
        $end = Wait-Run $run 120
        $state.Pass += @($end.Lines | Where-Object { $_ -match "^\s*PASS" }).Count
        $state.Failures += @($end.Lines | Where-Object { $_ -match "^\s*FAIL" } | ForEach-Object { $_.Trim() })
        if ($end.Code -ne $expected) { $state.Failures += "étape $name : code $($end.Code), attendu $expected" }
    }
    $named = Join-Path $folder "Été à Orléans — scène.bbfx-project"
    & $step "unnamed_crash" 3
    & $step "unnamed_recover"
    & $step "named_crash" 3
    & $step "named_recover"
    & $step "clean"
    $settings = Join-Path $user "settings\settings.json"
    if (Test-Path $settings) {
        # Un jeton écrit par une version d'avant : il doit être converti au lancement.
        $text = [IO.File]::ReadAllText($settings) -replace '"githubToken": ""', '"githubToken": "JSopJ0g/HBU/fiMsJRFIIg=="'
        [IO.File]::WriteAllText($settings, $text)
        Copy-Item $settings (Join-Path $folder "settings_before.json")
    }
    & $step "default" 0 "--default --d3d11"      # le Studio ne dessine qu'en OpenGL : il le dit et démarre
    $missing = @(Get-Content -LiteralPath (Join-Path $folder "default\output.log") -Encoding UTF8 |
                 Where-Object { $_ -match "not found|cannot open|Cannot locate|Can't|Unable to|ScriptCompiler" } | Select-Object -Unique -First 5)
    $state.Failures += @($missing | ForEach-Object { "au démarrage : $_" })
    if (Test-Path -LiteralPath $named) {      # projet coupé en deux, puis disparu
        $bytes = [IO.File]::ReadAllBytes($named)
        [IO.File]::WriteAllBytes($named, $bytes[0..([int]($bytes.Length / 2) - 1)])
        & $step "broken"
        [IO.File]::Delete($named)
        & $step "missing"
        & $step "plugin_on"           # plugin activé, puis relancement
        & $step "plugin_back"
    }
    else { $state.Failures += "le projet d'essai n'existe pas" }
    Add-Result $cfg "startup" ($state.Failures.Count -eq 0) "$($state.Pass) PASS, $($state.Failures.Count) FAIL" $state.Failures $watch.Elapsed.TotalSeconds
}

# ── Port de commande : le Studio tourne, on l'attaque de l'extérieur ──
function Invoke-Port($cfg, $studio) {
    $run = Start-Run $cfg "port" $studio "--deep-link bbfx://enable/example-plasma-wave"
    $ready = $false
    for ($i = 0; $i -lt 120 -and -not $ready -and -not $run.Process.HasExited; $i++) {
        Start-Sleep -Milliseconds 500
        $ready = (Test-Path $run.Log) -and [bool](Select-String -LiteralPath $run.Log -Pattern "Listening" -Quiet)
    }
    $lines = @()
    if ($ready) { $lines = @(& (Join-Path $Project "tests\command_port.ps1")) }
    else { $lines += "FAIL: le port de commande ne s'est pas ouvert" }
    $end = Wait-Run $run 90
    $failures = @($lines | Where-Object { $_ -match "^FAIL" }) + @(Get-Failures $end)
    Set-Content -LiteralPath (Join-Path (Split-Path $run.Log) "checks.log") -Value $lines -Encoding UTF8
    Add-Result $cfg "port" ($failures.Count -eq 0) "$(@($lines | Where-Object { $_ -match '^PASS' }).Count) PASS, $($failures.Count) FAIL" $failures $end.Seconds
}

# ── Deux BBFx en même temps : l'un mène, l'autre suit, chacun avec ses réglages ──
function Invoke-Link($cfg, $studio) {
    $watch = [Diagnostics.Stopwatch]::StartNew()
    $meet = Join-Path $OutDir "$cfg\link\meet_$(Get-Date -Format HHmmss)"      # neuf : les rendez-vous d'un autre passage tromperaient celui-ci
    New-Item -ItemType Directory -Force $meet | Out-Null
    $runs = foreach ($role in "leader", "follower") {
        Start-Run $cfg "link\$role" $studio "lua/tests/v360_link.lua" @{ BBFX_ROLE = $role; BBFX_MEET = ($meet -replace "\\", "/") }
    }
    $passed = 0; $failures = @()
    foreach ($run in $runs) {
        $end = Wait-Run $run $Limit
        $passed += @($end.Lines | Where-Object { $_ -match "^\s*PASS" }).Count
        $failures += @(Get-Failures $end | ForEach-Object { "$(Split-Path $run.Name -Leaf) : $_" })
        if (-not @($end.Lines | Where-Object { $_ -match "=== Results:" })) { $failures += "$($run.Name) : pas de résultat" }
    }
    Add-Result $cfg "link" ($failures.Count -eq 0) "$passed PASS, $($failures.Count) FAIL" $failures $watch.Elapsed.TotalSeconds
}

# ── Le pont des programmes d'IA : seul, puis devant un vrai BBFx ouvert à eux ──
function Invoke-Bridge($cfg, $studio) {
    $watch = [Diagnostics.Stopwatch]::StartNew()
    $bridge = Join-Path (Split-Path $studio) "bbfx-mcp.exe"
    $test = Join-Path $Project "tests\mcp_bridge.py"
    $docs = Join-Path $Project "docs\documentation"
    $lines = @(& python -B $test $bridge $docs | ForEach-Object { "$_" })
    $meet = Join-Path $OutDir "$cfg\bridge\meet_$(Get-Date -Format HHmmss)"
    New-Item -ItemType Directory -Force $meet | Out-Null
    $run = Start-Run $cfg "bridge" $studio "lua/tests/v370_bridge.lua" @{ BBFX_MEET = ($meet -replace "\\", "/") }
    $lines += @(& python -B $test $bridge $docs --live $meet | ForEach-Object { "$_" })
    $end = Wait-Run $run 90
    Set-Content -LiteralPath (Join-Path (Split-Path $run.Log) "checks.log") -Value $lines -Encoding UTF8
    $failures = @($lines | Where-Object { $_ -match "^\s*FAIL" } | ForEach-Object { $_.Trim() }) + @(Get-Failures $end)
    $lines += @($end.Lines)
    if (@($lines | Where-Object { $_ -match "=== Results:" }).Count -ne 3) { $failures += "un des trois passages n'a pas rendu de résultat" }
    Add-Result $cfg "bridge" ($failures.Count -eq 0) "$(@($lines | Where-Object { $_ -match '^\s*PASS' }).Count) PASS, $($failures.Count) FAIL" $failures $watch.Elapsed.TotalSeconds
}

# ── Moteur sans interface : le graphe, vingt lancements de la démo vidéo, les exemples du README ──
function Invoke-Engine($cfg, $engine) {
    $watch = [Diagnostics.Stopwatch]::StartNew()
    if (-not (Test-Path $engine)) { Add-Result $cfg "engine" $false "absent : $engine"; return }
    $passed = 0; $failures = @()
    # Les deux exemples du README, l'un à la suite de l'autre, comme un lecteur les essaierait.
    $examples = [regex]::Matches([IO.File]::ReadAllText((Join-Path $Project "README.md")), '(?s)```lua\r?\n(.*?)```') |
                ForEach-Object { $_.Groups[1].Value } | Where-Object { $_ -match "LuaAnimationNode" }
    $folder = Join-Path $OutDir "$cfg\engine"
    New-Item -ItemType Directory -Force $folder | Out-Null
    $readme = Join-Path $folder "readme.lua"
    [IO.File]::WriteAllText($readme, ($examples -join "`n"))
    if (@($examples).Count -ne 2) { $failures += "README : $(@($examples).Count) exemple(s) trouvé(s), 2 attendus" }
    for ($i = 0; $i -le 21; $i++) {
        $values = if ($i -eq 21) { @{ BBFX_DEMO = $readme.Replace("\", "/") } } elseif ($i) { @{ BBFX_DEMO = "lua/demos/demo_video.lua" } } else { @{} }
        $run = Start-Run $cfg "engine\$i" $engine "tests/lua/engine.lua" $values
        $end = Wait-Run $run 120
        $wrong = @(Get-Failures $end)
        if (-not @($end.Lines | Where-Object { $_ -match "=== Results:" })) { $wrong += "pas de résultat" }
        if ($wrong) { $failures += "lancement $i : " + ($wrong -join " ; ") } else { $passed++ }
    }
    Add-Result $cfg "engine" ($failures.Count -eq 0) "$passed lancements réussis sur 22" $failures $watch.Elapsed.TotalSeconds
}

# ── Les démos du moteur : dix secondes chacune ; celles du Studio doivent le dire et s'arrêter ──
function Invoke-Demos($cfg, $engine) {
    $watch = [Diagnostics.Stopwatch]::StartNew()
    $passed = 0; $failures = @()
    $engineTest = '"' + (Join-Path $Project "tests\lua\engine.lua") + '"'
    $demos = @(Get-ChildItem (Join-Path (Split-Path $engine) "lua\demos") -Filter "*.lua" | ForEach-Object { $_.BaseName })
    foreach ($demo in $demos) {
        $script = "lua/demos/$demo.lua"
        $studio = [bool](Select-String -LiteralPath (Join-Path (Split-Path $engine) $script) -Pattern "studio_only" -Quiet)
        $run = if ($studio) { Start-Run $cfg "demos\$demo" $engine $script }
               else { Start-Run $cfg "demos\$demo" $engine $engineTest @{ BBFX_DEMO = $script; BBFX_SECONDS = "10" } }
        $end = Wait-Run $run 90
        $wrong = @(Get-Failures $end)
        $expected = if ($studio) { "needs the Studio" } else { "=== Results:" }
        if (-not @($end.Lines | Where-Object { $_ -match $expected })) { $wrong += "« $expected » attendu au journal" }
        $wrong += @($end.Lines | Where-Object { $_ -match "FileNotFoundException|No such file|cannot open" } | Select-Object -First 2)
        if ($wrong) { $failures += "$demo : " + ($wrong -join " ; ") } else { $passed++ }
    }
    if ($demos.Count -lt 22) { $failures += "$($demos.Count) démos au lieu de 22" }
    Add-Result $cfg "demos" ($failures.Count -eq 0) "$passed démos sur $($demos.Count)" $failures $watch.Elapsed.TotalSeconds
}

# ── Le paquet livré : installé à part, dossier en lecture seule, chemin de Windows seul, lancé d'ailleurs ──
function Invoke-Package($cfg, $binary) {
    if ($cfg -ne "Release") { return }
    $watch = [Diagnostics.Stopwatch]::StartNew()
    $target = Join-Path $OutDir "$cfg\package\BBFx Studio"
    & $CMake --install $binary --config $cfg --prefix $target | Out-File (Join-Path $OutDir "$cfg\package-install.log") -Encoding utf8
    if ($LASTEXITCODE -ne 0) { Add-Result $cfg "package" $false "installation en échec" @("voir package-install.log"); return }
    $who = [Security.Principal.WindowsIdentity]::GetCurrent().Name
    & icacls $target /deny "${who}:(OI)(CI)(WD,AD)" /q | Out-Null       # comme « Program Files »
    $path = $env:PATH
    $before = @(Get-ChildItem $target -Recurse -File).Count
    try {
        $env:PATH = "$env:SystemRoot\System32;$env:SystemRoot"
        $script = '"' + (Join-Path $Project "lua\tests\v353_package.lua") + '"'
        $run = Start-Run $cfg "package\studio" (Join-Path $target "bbfx-studio.exe") $script @{} "" $env:SystemRoot
        $end = Wait-Run $run 120
        $failures = @(Get-Failures $end)
        if (-not @($end.Lines | Where-Object { $_ -match "=== Results:" })) { $failures += "pas de résultat" }
        $script = '"' + (Join-Path $Project "tests\lua\engine.lua") + '"'
        $run = Start-Run $cfg "package\engine" (Join-Path $target "bbfx.exe") $script @{ BBFX_DEMO = "lua/demos/demo_geosphere.lua" } "" $env:SystemRoot
        $engineEnd = Wait-Run $run 90
        $failures += @(Get-Failures $engineEnd | ForEach-Object { "moteur : $_" })
    }
    finally {
        $env:PATH = $path
        & icacls $target /remove:d $who /q | Out-Null
    }
    # Les réglages du ZIP et de l'installateur se relisent sans avertissement : aucun texte mal échappé.
    $said = & cmd /c "`"$CMake`" -P `"$(Join-Path $binary "CPackConfig.cmake")`" 2>&1"
    if ($LASTEXITCODE -ne 0 -or $said) { $failures += "réglages du paquet : $(@($said)[0])" }
    $licenses = @(Get-ChildItem (Join-Path $target "licenses") -Filter *.txt -ErrorAction SilentlyContinue).BaseName
    $failures += @("ogre", "sdl3", "assimp", "lua", "curl", "libtheora", "imgui" | Where-Object { $licenses -notcontains $_ } | ForEach-Object { "licence absente : $_" })
    if (@(Get-ChildItem $target -Recurse -File).Count -ne $before) { $failures += "un fichier a été écrit dans le dossier du programme" }
    $size = [int]((Get-ChildItem $target -Recurse -File | Measure-Object Length -Sum).Sum / 1MB)
    Add-Result $cfg "package" ($failures.Count -eq 0) "$before fichiers, $size Mo, lancé sans rien ajouter" $failures $watch.Elapsed.TotalSeconds
}

# Le premier démarrage prépare les programmes graphiques, les suivants les relisent. La carte garde aussi les siens d'une
# recette à l'autre : l'étape travaille donc sur une copie dont chaque programme reçoit une constante jamais vue.
function Invoke-SecondStart($cfg, $binary) {
    $folder = Join-Path $OutDir "$cfg\secondstart"
    $target = Join-Path $folder "BBFx Studio"
    $watch = [Diagnostics.Stopwatch]::StartNew()
    New-Item -ItemType Directory -Force $folder | Out-Null
    & $CMake --install $binary --config $cfg --prefix $target | Out-File (Join-Path $folder "install.log") -Encoding utf8
    if ($LASTEXITCODE -ne 0) { Add-Result $cfg "secondstart" $false "installation en échec" @("voir install.log"); return }
    Copy-Item (Join-Path $Project "lua\tests") (Join-Path $target "lua\tests") -Recurse -Force
    $random = New-Object Random
    $programs = @(Get-ChildItem $target -Recurse -File | Where-Object { $_.Extension -in ".glsl", ".vert", ".frag", ".geom", ".comp", ".glslt" })
    foreach ($file in $programs) {
        $text = [IO.File]::ReadAllText($file.FullName)
        if ($text -notmatch "void main" -and $file.FullName -notmatch "RTShaderLib") { continue }
        $name = "bbfxCold" + $random.Next(100000, 999999) + "_" + [Array]::IndexOf($programs, $file)
        $value = $random.NextDouble().ToString("0.000000", [Globalization.CultureInfo]::InvariantCulture)
        [IO.File]::WriteAllText($file.FullName, $text.TrimEnd() + "`nconst float $name = $value;`n")
    }
    $user = Join-Path $folder "user"
    $failures = @(); $times = @()
    foreach ($turn in "premier", "deuxieme", "troisieme") {
        $end = Wait-Run (Start-Run $cfg "secondstart\$turn" (Join-Path $target "bbfx-studio.exe") "lua/tests/v360_start.lua" @{ BBFX_TURN = $turn } $user) 180
        $failures += @(Get-Failures $end | ForEach-Object { "$turn : $_" })
        $times += $end.Seconds
    }
    $second = [Math]::Min($times[1], $times[2])
    if ($second -gt $times[0] * 2 / 3) { $failures += "attendu : un tiers de moins au moins" }
    Add-Result $cfg "secondstart" ($failures.Count -eq 0) ("{0:0.0} s puis {1:0.0} s" -f $times[0], $second) $failures $watch.Elapsed.TotalSeconds
    Remove-Item -LiteralPath $target -Recurse -Force -Confirm:$false -ErrorAction SilentlyContinue      # 200 Mo, faits ici
}

# ── Rien ne doit bouger chez l'utilisateur ──
function Get-UserState {
    $documents = [Environment]::GetFolderPath("MyDocuments")
    $entries = foreach ($folder in (Join-Path $documents "BBFx"), (Join-Path $env:APPDATA "BBFx"), (Join-Path $env:LOCALAPPDATA "BBFx")) {
        if (Test-Path $folder) {
            Get-ChildItem -LiteralPath $folder -Recurse -Force -File | ForEach-Object { "$($_.FullName)|$($_.Length)|$($_.LastWriteTimeUtc.Ticks)" }
        }
    }
    $scheme = Get-ItemProperty "HKCU:\Software\Classes\bbfx\shell\open\command" -ErrorAction SilentlyContinue
    return @($entries) + @("bbfx://|" + $(if ($scheme) { $scheme.'(default)' }))
}

if ($Build) {
    foreach ($cfg in $Configs) {
        Write-Host "Compilation $cfg…"
        $binary = Split-Path (Get-BinDir $cfg)
        if (-not (Test-Path (Join-Path $binary "CMakeCache.txt"))) {
            if (-not $env:VCPKG_ROOT) { $env:VCPKG_ROOT = "C:/vcpkg" }
            Push-Location $Project
            try { & $CMake --preset ("windows-" + $cfg.ToLower()) } finally { Pop-Location }
            if ($LASTEXITCODE -ne 0) { Write-Host "Configuration en échec."; exit 1 }
        }
        & $CMake --build $binary --config $cfg --target bbfx-studio bbfx bbfx-mcp bbfx-fake-claude bbfx-fake-codex test_runner -- -v:minimal -nologo
        if ($LASTEXITCODE -ne 0) { Write-Host "Compilation $cfg en échec."; exit 1 }
    }
}

$before = Get-UserState
Write-Host "Recette BBFx — $(Get-Date -Format 'dd/MM/yyyy HH:mm') — $OutDir"
foreach ($cfg in $Configs) {
    $bin = Get-BinDir $cfg
    $studio = Join-Path $bin "bbfx-studio.exe"
    if (-not (Test-Path $studio)) { Add-Result $cfg "studio.exe" $false "absent : $studio" @("compiler d'abord : .\bbfx-tests -Build"); continue }

    if (Test-Wanted "regression") {
        $runner = Get-ChildItem (Split-Path $bin) -Recurse -Filter "test_runner.exe" | Where-Object { $_.Directory.Name -eq $cfg } | Select-Object -First 1
        if ($runner) {
            $script = Join-Path $Project "tests\lua\test_regression.lua"
            Complete-Run (Start-Run $cfg "regression" $runner.FullName ('--headless "' + $script + '"')) 60
        }
        else { Add-Result $cfg "regression" $false "test_runner.exe absent" @("compiler la cible test_runner") }
    }

    if (Test-Wanted "engine") { Invoke-Engine $cfg (Join-Path $bin "bbfx.exe") }
    if (Test-Wanted "demos") { Invoke-Demos $cfg (Join-Path $bin "bbfx.exe") }

    # Les suites sont indépendantes : quelques-unes à la fois. Celles qui mesurent des durées passent seules, à la fin.
    # Une suite et sa reprise en français ne tournent jamais ensemble : elles se servent des mêmes ports (un seul BBFx mène un spectacle par PC).
    $waiting = New-Object System.Collections.Generic.List[object]
    if (Test-Wanted "autotest") { $waiting.Add(@("autotest", "lua/dbg_autotest.lua", @{})) }
    foreach ($suite in @(@($Suites) + $Suites36 + $Suites361 + $Suites362 + $Suites370 + $Suites380 | Where-Object { $Alone -notcontains $_ }) + $Alone) {
        if ($suite -in "speed", "rate" -and $cfg -eq "Debug") { continue }        # une version Debug est lente par nature
        $runner = if ($Suites380 -contains $suite) { "lua/tests/run_v380.lua" } elseif ($Suites370 -contains $suite) { "lua/tests/run_v370.lua" } elseif ($Suites362 -contains $suite) { "lua/tests/run_v362.lua" } elseif ($Suites361 -contains $suite) { "lua/tests/run_v361.lua" } elseif ($Suites36 -contains $suite) { "lua/tests/run_v360.lua" } else { "lua/tests/run_v353.lua" }
        if (Test-Wanted $suite) { $waiting.Add(@($suite, $runner, @{ BBFX_TESTS = $suite })) }
        if ($French -contains $suite -and (Test-Wanted "$suite-fr")) { $waiting.Add(@("$suite-fr", $runner, @{ BBFX_TESTS = $suite; BBFX_LANGUAGE = "fr" })) }
    }
    # La suite « answers » a de faux programmes et un faux service en ligne : un service par passage, chacun relit ce que le sien a reçu.
    $services = @()
    $port = Get-Random -Minimum 34000 -Maximum 34900
    $running = @()
    while ($waiting.Count -or $running.Count) {
        while ($true) {
            $busy = @($running | ForEach-Object { $_.Name -replace "-fr$", "" })
            $place = 0
            while ($place -lt $waiting.Count -and $busy -contains ($waiting[$place][0] -replace "-fr$", "")) { $place++ }
            if ($place -ge $waiting.Count -or $running.Count -ge $(if ($Alone -contains $waiting[$place][0]) { 1 } else { $Parallel })) { break }
            $next = $waiting[$place]
            $waiting.RemoveAt($place)
            if ($next[0] -like "answers*") {
                if (@("claude", "codex" | Where-Object { -not (Test-Path (Join-Path $bin "bbfx-fake-$_.exe")) }).Count) {
                    Add-Result $cfg $next[0] $false "faux programmes absents" @("compiler les cibles bbfx-fake-claude et bbfx-fake-codex, ou relancer avec -Build")
                    continue
                }
                $port++
                $play, $requests = "json", "requests.json" | ForEach-Object { Join-Path $OutDir "$cfg\$($next[0]).$_" }
                $services += Start-Process python -ArgumentList "-B", "`"$(Join-Path $Project 'tests\fake_service.py')`"", $port, "`"$requests`"" -PassThru -WindowStyle Hidden
                $next[2] += @{ BBFX_FAKE_FOLDER = $bin -replace "\\", "/"; BBFX_FAKE_SERVICE = "$port"; BBFX_FAKE_REQUESTS = $requests -replace "\\", "/"; BBFX_FAKE_AGENT = $play -replace "\\", "/" }
            }
            $running += Start-Run $cfg $next[0] $studio $next[1] $next[2]
        }
        Start-Sleep -Milliseconds 300
        $done = @($running | Where-Object { $_.Process.HasExited -or $_.Watch.Elapsed.TotalSeconds -gt $Limit })
        foreach ($run in $done) { Complete-Run $run $Limit }
        $running = @($running | Where-Object { $done -notcontains $_ })
    }
    foreach ($service in $services) { Stop-Process -Id $service.Id -ErrorAction SilentlyContinue }
    if (Test-Wanted "link") { Invoke-Link $cfg $studio }
    if (Test-Wanted "bridge") { Invoke-Bridge $cfg $studio }
    if ($cfg -eq "Release" -and (Test-Wanted "secondstart")) { Invoke-SecondStart $cfg (Split-Path $bin) }
    if (Test-Wanted "nomic") {
        $run = Start-Run $cfg "nomic" $studio "lua/tests/run_v353.lua" @{ BBFX_TESTS = "nomic"; SDL_AUDIO_DRIVER = "aucun" }
        Complete-Run $run $Limit
        $warnings = @(Select-String -LiteralPath $run.Log -Pattern "^\[Audio").Count
        Add-Result $cfg "nomic-log" ($warnings -eq 1) "$warnings avertissement(s) au journal" $(if ($warnings -ne 1) { "un seul avertissement attendu" })
    }
    if (Test-Wanted "startup") { Invoke-Startup $cfg $studio }
    if (Test-Wanted "port") { Invoke-Port $cfg $studio }
    if (Test-Wanted "package") { Invoke-Package $cfg (Split-Path $bin) }
}

if (Test-Wanted "texts") {
    $found = @(& python -B (Join-Path $Project "tools\lang\check.py") | ForEach-Object { "$_" })
    $ok = $LASTEXITCODE -eq 0
    Add-Result "—" "texts" $ok "textes de l'interface dans les deux langues" $(if (-not $ok) { $found })
}

if (Test-Wanted "intact") {
    $after = Get-UserState
    $changes = @(Compare-Object $before $after | ForEach-Object { ($_.InputObject -split "\|")[0] } | Sort-Object -Unique)
    $locks = @(foreach ($cfg in $Configs) { $bin = Get-BinDir $cfg; if (Test-Path $bin) { Get-ChildItem $bin -Recurse -Filter "*.bbfx_lock" | ForEach-Object FullName } })
    Add-Result "—" "intact" ($changes.Count + $locks.Count -eq 0) "dossiers personnels et association bbfx://" @($changes + $locks | ForEach-Object { "modifié : $_" })
}

# ── Rapport ──
$failed = @($Results | Where-Object { -not $_.Ok })
$verdict = if ($Results.Count -gt 0 -and $failed.Count -eq 0) { "RECETTE RÉUSSIE" } else { "RECETTE EN ÉCHEC ($($failed.Count) étape(s))" }
$report = @("# $verdict", "", "$(Get-Date -Format 'dd/MM/yyyy HH:mm') — $($Results.Count) étapes", "",
            "| Version | Étape | Verdict | Résultat | Durée |", "|---|---|---|---|---|")
$report += $Results | ForEach-Object { "| $($_.Config) | $($_.Stage) | $(if ($_.Ok) { 'réussie' } else { '**échec**' }) | $($_.Summary) | $($_.Seconds) s |" }
foreach ($result in $failed) { $report += @("", "## $($result.Config) — $($result.Stage)", "") + @($result.Failures | ForEach-Object { "- $_" }) }
$path = Join-Path $OutDir "rapport.md"
[IO.File]::WriteAllLines($path, [string[]]$report, (New-Object Text.UTF8Encoding $false))
Write-Host ""
Write-Host "$verdict — $path"
exit $(if ($Results.Count -gt 0 -and $failed.Count -eq 0) { 0 } else { 1 })
