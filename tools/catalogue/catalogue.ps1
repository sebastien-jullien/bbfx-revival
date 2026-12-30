<#
Refait le catalogue illustré : shows, scènes, effets, modèles et matières, en une page.

    tools\catalogue\catalogue.ps1 -Studio <bbfx-studio.exe> [-Out <dossier>]

Les images animées viennent de resources/pack/thumbs (tools\previews\previews.ps1). Demande ffmpeg.
#>
param([Parameter(Mandatory)][string]$Studio, [string]$Out = '', [string]$Work = (Join-Path $env:TEMP 'bbfx_catalogue'),
      [string]$Resources = '')
$ErrorActionPreference = 'Stop'
if (-not $Out) { $Out = Join-Path $PSScriptRoot '..\..\docs\catalogue' }
if (-not $Resources) { $Resources = Join-Path $PSScriptRoot '..\..\resources' }
$pictures = Join-Path $Out 'images'
New-Item -ItemType Directory -Force $pictures, $Work | Out-Null
$ffmpeg = (Get-Command ffmpeg).Source

$env:BBFX_CATALOGUE = $Work -replace '\\', '/'
$env:BBFX_MODELS = (Get-ChildItem (Join-Path $Resources 'pack\models') -Filter *.mesh | ForEach-Object BaseName) -join ';'
$env:BBFX_MATTERS = (Get-ChildItem (Join-Path $Resources 'materials\scripts') -Filter *.material |
    Select-String -Pattern '^\s*material\s+"?(Matter/[^":{]+?)"?\s*(:.*)?$' | ForEach-Object { $_.Matches[0].Groups[1].Value } | Sort-Object -Unique) -join ';'
$env:SDL_AUDIO_DRIVER = 'dummy'
$env:BBFX_LANGUAGE = 'fr'      # la page est en français
if (-not $env:BBFX_USER_DIR) { $env:BBFX_USER_DIR = Join-Path $Work 'user' }
$script = (Resolve-Path (Join-Path $PSScriptRoot 'catalogue.lua')).Path -replace '\\', '/'
$run = Start-Process $Studio -ArgumentList "`"$script`"" -WorkingDirectory (Split-Path $Studio) -Wait -PassThru -NoNewWindow
if ($run.ExitCode -ne 0) { throw "Le Studio a rendu le code $($run.ExitCode)." }

$contents = Get-Content (Join-Path $Work 'contents.tsv') -Encoding UTF8 | ForEach-Object {
    $cell = $_ -split "`t"
    [pscustomobject]@{ kind = $cell[0]; key = $cell[1]; title = $cell[2]; family = $cell[3]; about = $cell[4]; facts = $cell[5] }
}
function ConvertTo-Html-Text($text) { [System.Net.WebUtility]::HtmlEncode($text) }

$missing = @()
$html = [System.Text.StringBuilder]::new()
$sections = @(@('show', 'Shows'), @('scene', 'Scènes'), @('effect', 'Effets'), @('model', 'Modèles'), @('matter', 'Matières'))
foreach ($section in $sections) {
    $kind, $title = $section
    $list = @($contents | Where-Object kind -eq $kind)
    [void]$html.AppendLine("<section id=`"$kind`"><h2>$title <small>$($list.Count)</small></h2>")
    foreach ($group in ($list | Group-Object { if ($kind -eq 'effect') { $_.family } else { '' } })) {
        if ($group.Name) { [void]$html.AppendLine("<h3>$(ConvertTo-Html-Text $group.Name)</h3>") }
        [void]$html.AppendLine('<div class="grid">')
        foreach ($one in $group.Group) {
            $picture = "$($one.kind)_$($one.key).jpg"
            $target = Join-Path $pictures $picture
            if ($kind -in 'model', 'matter') {
                & $ffmpeg -y -v error -i (Join-Path $Work "$($one.kind)_$($one.key).png") -vf 'scale=-2:240:flags=lanczos,crop=min(iw\,320):240' -q:v 4 $target
                $class = 'still'
            } else {
                $sheet = Join-Path $Resources "pack\thumbs\$($one.key).jpg"
                if (Test-Path $sheet) { Copy-Item $sheet $target -Force } else { $missing += $one.key }
                $class = 'film'
            }
            $facts = if ($one.facts) { "<span>$(ConvertTo-Html-Text $one.facts)</span>" } else { '' }
            $about = if ($one.about) { "<p>$(ConvertTo-Html-Text $one.about)</p>" } else { '' }
            [void]$html.AppendLine("<article><div class=`"$class`" role=`"img`" aria-label=`"$(ConvertTo-Html-Text $one.title)`" style=`"background-image:url('images/$picture')`"></div><h4>$(ConvertTo-Html-Text $one.title)</h4>$facts$about</article>")
        }
        [void]$html.AppendLine('</div>')
    }
    [void]$html.AppendLine('</section>')
}
$links = ($sections | ForEach-Object { "<a href=`"#$($_[0])`">$($_[1])</a>" }) -join ''
$page = (Get-Content (Join-Path $PSScriptRoot 'page.html') -Raw -Encoding UTF8).Replace('<!--links-->', $links).Replace('<!--contents-->', $html.ToString())
[System.IO.File]::WriteAllText((Join-Path $Out 'index.html'), $page, [System.Text.UTF8Encoding]::new($false))
if ($missing) { throw "Sans image animée (tools\previews\previews.ps1 les fait) : $($missing -join ', ')" }
Write-Host "$(@($contents).Count) contenus dans $((Resolve-Path $Out).Path)\index.html"
