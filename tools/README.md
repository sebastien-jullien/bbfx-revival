# BBFx tools/

Outils de développement et de production pour BBFx-Revival.

## `asset_pipeline.py`

Pipeline complet de production des packs d'assets externes (Lots E, J, N de
v3.5.2). Discover → Download → Process → Review → Hash → Upload (CDN) → Manifest.

Voir [`docs/asset_pipeline_guide.md`](../../docs/asset_pipeline_guide.md) pour
le guide d'utilisation détaillé.

```sh
pip install -r tools/requirements.txt
python tools/asset_pipeline.py --help
python tools/asset_pipeline.py run-all --lot E --skip upload,manifest
```

État de travail : `tools/.pipeline/` (gitignoré, recréé à chaque run).
Seeds curés    : `tools/seeds/lot_<E|J|N>.json`.

## `dbg_send.py`

Helper Python pour envoyer une commande au Studio Debugger par le port local 33195.
Utilisable depuis n'importe quel script externe pour piloter BBFx en marche.

## `theora_reverse.cpp` + `compile_reverse.bat`

Outil natif de génération d'un Theora reverse-clip à partir d'un .ogv source
(utilisé par `bbfx::ReversableClip`). DLLs ogg/theora/theoraenc/theoradec
fournies pour build standalone Windows.

```bat
compile_reverse.bat
theora_reverse.exe input.ogv output_reverse.ogv
```

## requirements.txt

Dépendances Python pour `asset_pipeline.py`. Pas requis pour `dbg_send.py`.

## Contenus de la 3.6.0

| Dossier | Ce qu'il produit | Commande |
|---|---|---|
| `music/` | Les huit morceaux du pack, leurs pistes séparées et leur partition exacte | `cmake -S tools/music -B <dossier>` puis `bbfx-music` |
| `loops/` | Les douze boucles vidéo, sans raccord | `cmake -S tools/loops -B <dossier> -DBBFX_LIBRARIES=<vcpkg x64-windows>` puis `loops` |
| `models/models.py` | Les modèles du pack, à partir des sources de l'annexe A et de formes calculées | `python tools/models/models.py` |
| `previews/` | Les aperçus animés de la galerie (`resources/pack/thumbs/`) | `tools\previews\previews.ps1 -Studio <bbfx-studio.exe>` |
| `films/films.py` | Un MP4 par show et la bande-annonce | `python tools/films/films.py --studio <bbfx-studio.exe> --out <dossier>` |
| `catalogue/` | Le catalogue illustré (`docs/catalogue/`) | `tools\catalogue\catalogue.ps1 -Studio <bbfx-studio.exe>` |

## `lint.ps1`

Analyse statique de `src/` par clang-tidy, réglée par `.clang-tidy`. Rend 1 s'il reste une alerte grave.

```powershell
.\tools\lint.ps1 -BuildDir build\windows-release
```
