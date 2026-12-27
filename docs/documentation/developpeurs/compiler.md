# Compiler

## Ce qu'il faut

- Windows 10 ou 11 avec Visual Studio 2019 et ses outils C++.
- [CMake](https://cmake.org) 3.25 ou plus. Celui de Visual Studio 2019 est trop ancien.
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

`find-cmake.ps1` rend le CMake qui convient, sur ton PC ou dans Visual Studio. Avec Visual Studio 2022, ajoute `-G "Visual Studio 17 2022"` à la deuxième commande.

La cible `bbfx` compile le moteur seul. Le programme arrive dans `build/windows-debug/Debug`.

Le raccourci, au même endroit. Il configure si besoin, compile, puis lance le Studio :

```powershell
.\bbfx-studio --build
```

## Les préréglages

| Nom | Usage |
|---|---|
| `windows-debug` | Travail de tous les jours. |
| `windows-release` | Version rapide, celle qu'on livre. |
| `windows-asan` | Recherche des erreurs de mémoire. Compile avec `--config Release`, et définis `ASAN_WIN_CONTINUE_ON_INTERCEPTION_FAILURE=1` avant de lancer. |
| `linux-debug`, `linux-release` | Point de départ pour Linux, avec CMake 3.25, Ninja et un compilateur C++20. Seule la version Windows est compilée et essayée. |

## Les bibliothèques

OGRE 14, SDL3, Lua 5.5, sol2, libtheora et libogg, nlohmann-json, RtMidi, curl, minizip-ng, asio, assimp, stb et dr_libs. La liste exacte est dans `vcpkg.json`.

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

## Refaire les contenus

Les outils sont dans `tools`, et leur `README.md` donne chaque commande.

| Dossier | Fabrique |
|---|---|
| `music` | Les huit morceaux et leur partition. |
| `loops` | Les boucles vidéo. |
| `models` | Les objets 3D du pack. |
| `previews` | Les aperçus animés de la galerie. |
| `films` | Un film MP4 par show. |
| `catalogue` | Le catalogue illustré, dans `docs/catalogue`. |

Après un changement visible dans un show, une scène ou un effet, refais son aperçu, puis le catalogue. Tout fichier ajouté au pack est nommé dans `resources/LICENSES.md`, avec sa licence.

## Changer de version

Le numéro est dans `src/core/Version.h`. Change `BBFX_VERSION_STRING`, les trois nombres écrits juste au-dessus et, juste au-dessous, le nom de la version. `CMakeLists.txt` lit le numéro tout seul.
