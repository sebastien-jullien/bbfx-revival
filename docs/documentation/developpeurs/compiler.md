# Compiler

BBFx se compile sous Windows et [sous Linux](#sous-linux).

## Ce qu'il faut

- Windows 10 ou 11 avec Visual Studio 2019 ou 2022 et ses outils C++.
- [CMake](https://cmake.org) 3.26 ou plus. Celui de Visual Studio 2019 est trop ancien.
- Git et une connexion à Internet, pour la première configuration.
- [vcpkg](https://vcpkg.io), avec la variable `VCPKG_ROOT` sur son dossier (`C:/vcpkg` d'habitude).

La première configuration compile les bibliothèques : compte de longues minutes.

## Les commandes

Depuis la racine du dépôt, le dossier `bbfx-revival` :

```powershell
$cmake = .\tools\find-cmake.ps1
```

```powershell
& $cmake --preset windows-debug
```

```powershell
& $cmake --build build/windows-debug --config Debug --target bbfx-studio
```

`find-cmake.ps1` rend le CMake qui convient, sur ton PC ou dans Visual Studio. La deuxième commande prend le Visual Studio le plus récent de ton PC.

La cible `bbfx` compile le moteur seul. Le programme arrive dans `build/windows-debug/Debug`.

Le raccourci, au même endroit. Il configure si besoin, compile, puis lance le Studio :

```powershell
.\bbfx-studio --build
```

Une configuration interrompue bloque parfois la suivante. Reprends-la à neuf, sans perdre les bibliothèques déjà compilées :

```powershell
& $cmake --fresh --preset windows-debug
```

## Les préréglages

| Nom | Usage |
|---|---|
| `windows-debug` | Travail de tous les jours. |
| `windows-release` | Version rapide, celle qu'on livre. |
| `windows-asan` | Recherche des erreurs de mémoire. Compile avec `--config Release`, et définis `ASAN_WIN_CONTINUE_ON_INTERCEPTION_FAILURE=1` avant de lancer. |
| `linux-debug`, `linux-release` | Les mêmes, [sous Linux](#sous-linux). |

## Sous Linux

Debian 13 et Ubuntu 24.04 ont tout ce qu'il faut dans leurs paquets : CMake, Ninja et GCC 14. Dans le dossier `bbfx-revival` :

1. Installe les outils et les en-têtes du système. La liste est dans `tools/linux-packages.txt`.

```sh
sudo apt install $(sed -e 's/#.*//' tools/linux-packages.txt)
```

2. Installe vcpkg, une fois :

```sh
git clone https://github.com/microsoft/vcpkg ~/vcpkg && ~/vcpkg/bootstrap-vcpkg.sh
```

3. Sous Ubuntu 24.04, choisis GCC 14, dans le terminal où tu vas compiler. Il prend sinon GCC 13. Debian 13 n'en a pas besoin.

```sh
export CC=gcc-14 CXX=g++-14
```

4. Configure, puis compile :

```sh
VCPKG_ROOT=~/vcpkg cmake --preset linux-release
```

```sh
cmake --build build/linux-release
```

Les programmes arrivent dans `build/linux-release`. Le raccourci fait tout cela, puis lance le Studio ; il cherche vcpkg dans `~/vcpkg` si `VCPKG_ROOT` n'est pas définie :

```sh
bash bbfx-studio --release --build
```

La première configuration compile les bibliothèques. Compte 15 Go de disque, et 2 Go de mémoire par fichier compilé en même temps ; le plus gros, `bbfx_bindings.cpp`, en prend 4 à lui seul. Sur un petit ordinateur, ajoute `-j 2` à la commande de compilation.

Le paquet à donner :

```sh
cmake --build build/linux-release --target package
```

`BBFx-Studio-<version>-Linux.tar.gz` contient BBFx et ses bibliothèques. Il marche sur un Linux aussi récent que celui qui l'a fabriqué, ou plus récent : fabrique-le sur le plus ancien que tu veux servir.

## Les bibliothèques

OGRE 14, SDL3, Lua 5.5, sol2, libtheora et libogg, nlohmann-json, pugixml, RtMidi, curl, minizip-ng, assimp, stb et dr_libs. La liste exacte est dans `vcpkg.json`.

## Fabriquer le paquet

La première fois, configure d'abord cette version :

```powershell
& $cmake --preset windows-release
```

Puis :

```powershell
& $cmake --build build/windows-release --config Release --target package
```

Le ZIP arrive dans `build/windows-release`. Il contient tout ce qu'il faut pour un autre ordinateur, sans les essais. Un installateur est aussi fabriqué si NSIS est présent.

Avec Visual Studio 2019, un avertissement du compilateur arrête la compilation. Pour un essai local seulement, ajoute `-DBBFX_WARNINGS_AS_ERRORS=OFF` à la configuration. Un compilateur plus récent a d'autres avertissements : il les montre et continue.

Les en-têtes d'OGRE, de sol2 et de json sont lus une seule fois pour tout le programme. Cela prend environ un demi-gigaoctet par programme et par version. Chaque fichier garde pourtant ses propres `#include` : `-DBBFX_PRECOMPILED_HEADERS=OFF` le vérifie, en compilant presque deux fois plus lentement.

## Refaire les contenus

Les outils sont dans `tools`, et leur `README.md` donne chaque commande.

| Dossier | Fabrique |
|---|---|
| `music` | Les onze morceaux et leur partition. |
| `loops` | Les boucles vidéo. |
| `models` | Les objets 3D du pack ; `stage.py` fait le matériel de scène. |
| `fixtures` | Le catalogue des appareils de lumière, `resources/fixtures/catalogue.zip`. |
| `previews` | Les aperçus animés de la galerie. |
| `films` | Un film MP4 par show. |
| `catalogue` | Le catalogue illustré, dans `docs/catalogue`. |

Après un changement visible dans un show, une scène ou un effet, refais son aperçu, puis le catalogue. Tout fichier ajouté au pack est nommé dans `resources/LICENSES.md`, avec sa licence.

## Changer de version

Le numéro est dans `src/core/Version.h`. Change `BBFX_VERSION_STRING`, les trois nombres écrits juste au-dessus et, juste au-dessous, le nom de la version. `CMakeLists.txt` lit le numéro tout seul.
