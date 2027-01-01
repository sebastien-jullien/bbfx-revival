<#
Refait les aperçus animés de la galerie : une planche de 25 images par contenu, dans resources/pack/thumbs.

    tools\previews\previews.ps1 -Studio <bbfx-studio.exe> [-Only nom,nom] [-Shows <dossier des films des shows>] [-Out <dossier>]

Les scènes, les effets et les modèles qui ont leurs consignes sont filmés par le Studio. Un show est résumé par cinq moments pris dans son film
(<nom>.mp4), s'il est là. Demande ffmpeg.
#>
param([Parameter(Mandatory)][string]$Studio, [string[]]$Only = @(), [string]$Shows = '', [string]$Work = (Join-Path $env:TEMP 'bbfx_previews'),
      [string]$Out = '')
$ErrorActionPreference = 'Stop'
if (-not $Out) { $Out = Join-Path $PSScriptRoot '..\..\resources\pack\thumbs' }
$Only = @($Only | ForEach-Object { $_ -split ',' } | Where-Object { $_ })      # une liste donnée par « -File » arrive d'un seul tenant
$thumbs = $Out
$Work = Join-Path $Work (Get-Date -Format 'yyyyMMdd_HHmmss')     # un export n'écrase jamais un film : chaque passage a son dossier
New-Item -ItemType Directory -Force $thumbs, $Work | Out-Null
$ffmpeg = (Get-Command ffmpeg).Source

# Un show se résume depuis son film ; le Studio filme le reste.
$films = @(if ($Shows) { Get-ChildItem $Shows -Filter *.mp4 | Where-Object { Test-Path (Join-Path $PSScriptRoot "..\..\lua\shows\$($_.BaseName).lua") } })
$toFilm = @($Only | Where-Object { $films.BaseName -notcontains $_ })

$env:BBFX_PREVIEWS = $Work -replace '\\', '/'
$env:BBFX_LIST = $toFilm -join ','
$env:SDL_AUDIO_DRIVER = 'dummy'
if (-not $env:BBFX_USER_DIR) { $env:BBFX_USER_DIR = Join-Path $Work 'user' }
$script = (Resolve-Path (Join-Path $PSScriptRoot 'previews.lua')).Path -replace '\\', '/'
if (-not $Only -or $toFilm) {
    $run = Start-Process $Studio -ArgumentList "`"$script`"" -WorkingDirectory (Split-Path $Studio) -Wait -PassThru -NoNewWindow
    if ($run.ExitCode -ne 0) { throw "Le Studio a rendu le code $($run.ExitCode)." }
}

foreach ($film in Get-ChildItem $Work -Filter *.mp4) {
    if ($Only -and $Only -notcontains $film.BaseName) { continue }
    & $ffmpeg -y -v error -i $film.FullName -vf 'fps=10,scale=256:144:flags=lanczos,tile=5x5' -frames:v 1 -q:v 4 (Join-Path $thumbs "$($film.BaseName).jpg")
}
foreach ($film in $films) {
    if ($Only -and $Only -notcontains $film.BaseName) { continue }
    $length = [double]::Parse((& (Join-Path (Split-Path $ffmpeg) 'ffprobe') -v error -show_entries format=duration -of csv=p=0 $film.FullName), [cultureinfo]::InvariantCulture)
    # Cinq moments de cinq images, répartis sur tout le show ; comptés en images, il n'en manque jamais une.
    $picks = foreach ($i in 0..4) { $first = [int][math]::Floor(10 * $length * (0.1 + 0.18 * $i)); "between(n,$first,$($first + 4))" }
    & $ffmpeg -y -v error -i $film.FullName -vf "fps=10,select='$($picks -join '+')',scale=256:144:flags=lanczos,tile=5x5" -frames:v 1 -fps_mode passthrough -q:v 4 (Join-Path $thumbs "$($film.BaseName).jpg")
}
Write-Host "$((Get-ChildItem $thumbs -Filter *.jpg).Count) aperçus dans $((Resolve-Path $thumbs).Path)"
