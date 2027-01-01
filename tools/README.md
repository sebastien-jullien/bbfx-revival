# Les outils de BBFx (v3.9.0)

Ce dossier fabrique les contenus livrés et sert au développement. Rien n'en est nécessaire pour utiliser BBFx.

## Les contenus livrés

| Dossier | Ce qu'il produit | Commande |
|---|---|---|
| `music/` | Les onze morceaux du pack, leurs pistes séparées et leur partition exacte | `cmake -S tools/music -B <dossier>`, puis `cmake --build <dossier> --config Release`, puis `bbfx-music <dossier> [nom…]`. `revival`, demandé par son nom, est la version longue d'« Ignition » pour la bande-annonce |
| `loops/` | Les quatorze boucles vidéo, sans raccord | `cmake -S tools/loops -B <dossier> -DBBFX_LIBRARIES=<vcpkg x64-windows>`, puis la même compilation, puis `loops <dossier> [nom]`. `loops --write <fichier.ogg> <largeur> <hauteur> <images par seconde>` écrit en Theora les images reçues d'un autre programme (plans `yuv420p`) |
| `models/models.py` | Les modèles calculés du pack, en `.obj`, avec la liste de leurs matières (`models.lua`) | `python tools/models/models.py <dossier>`. Le Studio les ouvre par `bbfx.models.import(fichier)` et les écrit en `.mesh` par `dbg.mesh_save(maillage, fichier, taille, matières)` ; ceux de Poly Haven passent par le même chemin |
| `previews/` | Les aperçus animés de la galerie (`resources/pack/thumbs/`) | `tools\previews\previews.ps1 -Studio <bbfx-studio.exe>` |
| `catalogue/` | Le catalogue illustré (`docs/catalogue/`) | `tools\catalogue\catalogue.ps1 -Studio <bbfx-studio.exe>` |
| `models/clouds.py` | Les deux nuages de points du pack, en `.ply` : une nef et une rue montées avec les modèles de `models.py`, puis relevées comme par un scanner 3D | `python tools/models/clouds.py resources/pack/clouds` (demande numpy, une minute) |
| `models/stage.py` | Le matériel de scène du pack (`resources/pack/stage/`) : appareils en trois pièces, structures, instruments, musiciens, danseuse et public, en `.obj`, avec leurs matières (`stage.lua`), les images des lentilles et les cotes (`cotes.json`) | `python tools/models/stage.py <dossier> [nom…]`, puis le Studio les écrit en `.mesh` comme ceux de `models.py` |
| `fixtures/build.py` | Le catalogue d'appareils (`resources/fixtures/catalogue.zip`), à partir des fiches d'Open Fixture Library et de QLC+ | voir l'en-tête du fichier |
| `films/films.py` | Un MP4 par show et la bande-annonce : `annonce.py` pour le montage et les textes, `annonce.lua` pour les plans, `ecrans.py` pour les vidéos du mur d'écrans, `partition.lua` pour la carte du morceau | `python tools/films/films.py --studio <bbfx-studio.exe> --out <dossier>`. `--only trailer --music <bbfx-music.exe> --loops <loops.exe>` : la bande-annonce seule ; `--draft` : une épreuve |

Après un changement visible d'un effet, d'une scène ou d'un show : refaire l'aperçu, puis le catalogue. Chaque fichier
ajouté au pack est nommé dans [resources/LICENSES.md](../resources/LICENSES.md) ; l'étape `pack` de la recette le vérifie.

## La documentation

Ses pages, ses références et ses captures ont leurs propres outils, dans `docs/documentation/outils` : voir
[refaire la documentation](../docs/documentation/developpeurs/documentation.md). Le contrôle des liens, des noms et des
libellés ne demande que Python :

```powershell
python -B docs\documentation\outils\verifier.py .
```

## Les listes d'images et de vidéos à télécharger : `asset_pipeline.py`

BBFx lit au démarrage deux listes de fichiers libres, reconnus par leur empreinte SHA-256 :
`lua/assets/heritage_pack.lua` (712 images) et `lua/assets/video_library.lua` (146 vidéos). Les fichiers eux-mêmes ne
sont pas livrés. `asset_pipeline.py` écrit ces listes, en plusieurs étapes :

| Étape | Effet |
|---|---|
| `discover` | Cherche des fichiers sur ambientCG, Poly Haven, Pexels et Pixabay |
| `download` | Les télécharge |
| `process` | Les met à la bonne taille |
| `review` | Ouvre une page web pour les accepter ou les refuser |
| `hash` | Calcule leur empreinte |
| `upload` | Les envoie sur un stockage compatible S3 |
| `manifest` | Écrit la liste Lua |
| `run-all` | Enchaîne les cinq premières. `upload` et `manifest` se lancent à part |

```powershell
pip install -r tools\requirements.txt
python tools\asset_pipeline.py --help
python tools\asset_pipeline.py run-all --lot E       # n'envoie rien et n'écrit pas de liste
```

- Le lot (`--lot`) dit quoi chercher : `E`, une trentaine d'images ; `N`, le même lot étendu à 200 ; `J`, des vidéos.
- Les vidéos et l'envoi demandent des clés : copier `.env.example` en `.env` à la racine du dépôt et le remplir. `.env`
  n'est jamais versionné.
- Les étapes se suivent dans `tools/.pipeline/`, qui n'est pas versionné non plus.
- Les listes de départ sont dans [`seeds/`](seeds/README.md).
- `manifest` **remplace** la liste livrée du même nom.

## Les langues : `lang/`

Les textes sont dans `resources/lang/fr.json`, un fichier par langue ; `glossary.txt` dit le mot retenu pour chaque terme.

| Fichier | Effet |
|---|---|
| `check.py` | Compare les textes du programme à leurs traductions : textes sans traduction, traductions inutiles, emplacements `%` et `{}` différents, mots contraires au glossaire. Rend 1 s'il reste quelque chose. `--missing` écrit les textes à traduire |
| `glossary.txt` | Le glossaire : le terme anglais, le mot français, les mots à ne pas employer |
| `helps.py` | Reprend dans `fr.json` les aides des nœuds écrites dans la documentation ; à relancer quand une aide change |
| `contents.lua`, `read_contents.lua`, `contents.json` | Relèvent les textes des effets, des scènes et des shows livrés, pour que `check.py` les contrôle aussi |

```powershell
python -B tools\lang\check.py
```

Ajouter une langue : [traduire BBFx](../docs/documentation/guide/langue.md#traduire-bbfx-dans-une-autre-langue).

## Les petits outils

| Fichier | Effet |
|---|---|
| `dbg_send.py` | Envoie une commande au BBFx ouvert sur ce PC, par le port 33195 : `python tools/dbg_send.py dbg.list()`. Sans rien d'autre que Python |
| `theora_reverse.cpp` | Fabrique la version à l'envers d'une vidéo Theora, pour `bbfx.ReversableClip` : `theora_reverse.exe entree.ogv sortie.ogv`. `compile_reverse.bat` le compile et pose à côté les bibliothèques dont il a besoin |
| `launch.sh`, `linux-packages.txt` | Le corps des lanceurs `bbfx-studio` et `bbfx` sous Linux et dans Git Bash ; les paquets que Debian et Ubuntu doivent avoir pour compiler BBFx |
| `lint.ps1` | Analyse `src/` avec clang-tidy, réglé par `.clang-tidy`. Rend 1 s'il reste une alerte grave : `.\tools\lint.ps1 -BuildDir build\windows-release` |
