# Analyse des dépendances — BBFx

> Les bibliothèques de BBFx : celles d'aujourd'hui d'abord, puis l'inventaire de 2006 — version d'origine, statut en 2026 et stratégie retenue pour la remise en fonctionnement — et ce que chaque version a changé.

---

## Les dépendances d'aujourd'hui (3.9.0)

Ce chapitre donne la liste exacte. Les suivants racontent comment elle a changé depuis 2006 ; leurs versions sont celles de leur époque.

### Installées par vcpkg

`vcpkg.json` les demande, et sa ligne `builtin-baseline` fige leur version. La première configuration les compile.

Deux recettes viennent du dépôt, dans `vcpkg-ports`, que `vcpkg-configuration.json` indique :

- `kubazip`, dont assimp a besoin : son auteur a réécrit l'historique de son dépôt, et l'empreinte connue de vcpkg ne correspond plus à l'archive en ligne. Les fichiers sont les mêmes. À retirer quand `builtin-baseline` passe à une version de vcpkg plus récente.
- `sol2`, avec une correction pour Linux (`one-name-per-lambda.diff`). Avec g++, sol2 donnait le même nom à toutes les fonctions anonymes de même signature : Lua rendait les données de l'une avec la méthode de l'autre, et BBFx s'arrêtait. À retirer quand sol2 porte cette correction.

| Bibliothèque | Version | Emploi |
|---|---|---|
| OGRE (avec `overlay`) | 14.5.2 | Rendu 3D, par OpenGL |
| SDL3 | 3.4.2 | Fenêtre, clavier, souris, manettes, son |
| Lua | 5.5.0 | Scripts |
| sol2 | 3.5.0 | Lien entre Lua et le C++ |
| nlohmann-json | 3.12.0 | Projets, réglages, manifestes |
| libtheora, libogg | 1.2.0, 1.3.6 | Vidéo |
| dr_libs | `dr_wav` 0.14.5 | Morceaux WAV, FLAC et MP3 |
| stb | 2024-07-29 | Images, Ogg Vorbis, polices |
| rtmidi | 6.0.0 | MIDI |
| assimp | 6.0.4 | Modèles 3D d'autres formats |
| libcurl | 8.19.0 | Internet, limité à `http` et `https` |
| minizip-ng | 4.1.0 | Archives des plugins et des fiches d'appareils |
| pugixml | 1.15 | Fiches d'appareils en XML : GDTF, MVR, QLC+ |

Elles amènent les leurs : FreeType, zlib, libpng, Brotli et d'autres. Toutes les licences partent avec le programme, dans son dossier `licenses`.

### Prises par CMake

Chacune est figée à une révision dans `CMakeLists.txt`.

| Bibliothèque | Révision | Emploi |
|---|---|---|
| Dear ImGui | `v1.92.7-docking` | Interface |
| imgui-node-editor | `b302971` (22/07/2024), avec deux retouches automatiques | Éditeur de nœuds |
| imgui_test_engine | `d1ef307` (29/05/2026) | Essais de l'interface : vrais clics, vraies touches |
| [ogre-lua](https://github.com/sebastien-jullien/ogre-lua) | `v0.1.0-alpha` | OGRE en Lua |

`kiss_fft` (analyse du son) et le bruit de Perlin sont dans les sources.

### Le système et les autres programmes

- **Compilation** : sous Windows 10 ou 11, outils C++ de Visual Studio 2019 ou 2022 ; sous Linux (Debian 13, Ubuntu 24.04), GCC 14 et les paquets de `tools/linux-packages.txt`. CMake 3.26 ou plus.
- **Windows** : DPAPI (`crypt32`) pour le jeton GitHub, `dbghelp` pour l'état gardé après un arrêt brutal.
- **Linux** : X11 et GLX pour les fenêtres et le dessin (XWayland sous Wayland), ALSA pour le MIDI. Facultatifs : `libsecret` et un trousseau de bureau pour le jeton GitHub et les ordinateurs associés, `zenity` ou un portail de bureau pour choisir un fichier. Le triplet de vcpkg est `x64-linux-bbfx`, dans `vcpkg-triplets`.
- **ffmpeg**, dans le PATH, facultatif : export MP4, import de vidéos, `bbfx.media`. Sans lui, un export laisse ses images et son fichier son.
- **Python 3** : pour la recette, et pour refaire des contenus ou le site de la documentation (`tools`, `docs/documentation/outils`).

### Facultatives, absentes de la version livrée

| Définition du compilateur | Bibliothèque | Effet |
|---|---|---|
| `BBFX_HAS_SPOUT`, option de CMake | SDK Spout | Aucun pour l'instant : le partage de l'image avec un autre programme, sous Windows, est préparé mais pas écrit |
| `BBFX_HAS_NDI`, à définir soi-même | SDK NDI, à relier soi-même | Vidéo par le réseau |
| `BBFX_HAS_DMABUF`, option de CMake | EGL et GBM | Aucun pour l'instant : le même partage sous Linux, préparé mais pas écrit |

Les nœuds existent dans tous les cas. Celui du partage d'image, toujours, et celui de NDI, sans son SDK, écrivent dans l'Inspecteur que rien n'est envoyé.

---

## Résumé exécutif du projet de 2006

| Dépendance | Version 2006 | Statut 2026 | Criticité | Action requise |
|---|---|---|---|---|
| **OGRE 3D** | 1.2.x (Dagon) | Ancien, sources disponibles | **Critique** | Builder 1.4.9 depuis sources |
| **OgreLua** | Interne (SWIG) | Abandonné | **Critique** | Régénérer avec SWIG 4.x |
| **Lua** | 5.1 | Stable, encore disponible | Faible | Utiliser la version embarquée ou apt |
| **SWIG** | 1.3.29 | Obsolète, 4.4.1 disponible | Moyen | Migrer vers SWIG 4.x |
| **OIS** | ~0.9 | **Activement maintenu** (v1.6.0) | Faible | Utiliser OIS 1.6.0 |
| **Boost.Graph** | ~1.33 | Stable, inclus dans Boost | Faible | Boost 1.80+ compatible |
| **libjsw** | ~2.x | Abandonné, Linux-only | Élevé | Remplacer par SDL2 |
| **pthread** | POSIX | Linux natif / winpthreads | Faible | Natif WSL2 / winpthreads MSYS2 |
| **SCons** | ~0.96 | 4.8.x (Python 3) | Faible | Migrer ou fixer print statements |
| **g++** | ~4.0 | GCC 11-13 | Moyen | Utiliser `-std=c++14` |
| **X11/OpenGL** | Linux natif | WSLg (Win10) / natif Linux | Moyen | WSL2 + WSLg recommandé |

---

## 1. OGRE 3D

### Contexte

OGRE (Object-Oriented Graphics Rendering Engine) est le moteur 3D central de BBFx. Toute la gestion de la scène, du rendu, des animations de maillage, des matériaux et des effets repose sur OGRE. Il est impossible de faire fonctionner BBFx sans une version compatible d'OGRE.

### Version utilisée en 2006

**OGRE 1.2.x « Dagon »** — Le code source de BBFx (SConstruct, config.lua) et le nom de répertoire `2006.06.10` indiquent clairement que le projet a été développé sur la base d'OGRE 1.2.x. OGRE 1.2.0 a été publié le 7 mai 2006, soit environ un mois avant le snapshot du projet. Le fichier `TODO` du projet contient une section intitulée `DAGON` qui référence des API OGRE spécifiques à cette version.

### Statut en 2026

OGRE est toujours activement développé. La version actuelle est **OGRE-Next 14.x** (anciennement OGRE 2.x), avec des changements d'API majeurs et incompatibles avec OGRE 1.x.

La branche **OGRE 1.x (OGRECave/ogre, branche v1-13)** est maintenue séparément sur GitHub mais reçoit peu de mises à jour. Elle préserve l'API 1.x mais introduit des changements C++ modernes incompatibles avec le code de 2006.

**Versions recommandées pour la compatibilité :**

| Version | Date | Notes |
|---|---|---|
| **1.4.9** | Juin 2008 | Dernière de la série 1.4 « Eihort ». API superset de 1.2. **Recommandée.** |
| 1.2.5 | Janvier 2007 | Plus proche de l'original, mais moins de bugfixes |
| 1.9.0 | 2013 | Beaucoup de bugfixes modernes mais plus de changements API |

### Disponibilité des sources

- **OGRE 1.4.9 source** : `https://sourceforge.net/projects/ogre/files/ogre/1.4.9/`
  - `ogre-v1-4-9.tar.bz2` (29,6 Mo) — Linux/source
  - `OgreSDKSetup1.4.9_VC90.exe` — SDK précompilé Visual C++ 2008

- **OGRE 1.2.5 source** : `https://sourceforge.net/projects/ogre/files/ogre/1.2.x/`

### Compatibilité Windows 10

OGRE 1.4.x peut être compilé sur Windows 10 avec :
- **MSYS2/MinGW-w64 + GCC** : nécessite de compiler depuis les sources avec `-std=c++14` pour gérer les dépréciations C++
- **Visual Studio 2019** (avec SDK VC90 précompilé) : plus complexe à mettre en place, runtime C++ différent
- **WSL2** : compilation native Linux sans changements — **chemin le plus simple**

**Problèmes connus :**
- `std::auto_ptr` : utilisé massivement dans OGRE 1.x, supprimé en C++17. Compiler avec `-std=c++14` obligatoire.
- Intel GPU sous Windows : support OpenGL médiocre via les drivers Intel. Préférer le renderer Direct3D si GPU NVIDIA/AMD.
- GCC 13 génère des warnings/erreurs sur code C++03. Flag `-std=c++14` ou `-std=gnu++14` nécessaire.

### Action recommandée

1. Télécharger OGRE 1.4.9 source depuis SourceForge
2. Compiler sous WSL2 Ubuntu 22.04 avec `cmake -DCMAKE_CXX_STANDARD=14`
3. Installer dans `/usr/local/` pour que les SConstruct existants trouvent les headers

---

## 2. OgreLua (Bindings SWIG OGRE → Lua)

### Contexte

OgreLua est le composant **le plus problématique** de la migration. Il s'agit du projet qui expose l'API OGRE complète à Lua via des bindings SWIG. Le projet contient plus de 200 fichiers `.i` SWIG couvrant l'intégralité de l'API OGRE.

### Version utilisée en 2006

Projet interne développé spécifiquement pour BBFx, présent dans `workspace/ogrelua/`. Pas de version publique — les bindings ont été écrits manuellement pour OGRE 1.2.x avec SWIG 1.3.29.

### Statut en 2026

- Le projet OgreLua interne est **abandonné** et non maintenu.
- Un dépôt GitHub `alextrevisan/ogrelua` existe mais est également abandonné (2014, 27 commits, aucune release).
- OGRE officiel (OGRECave) expose des bindings SWIG pour Python, C# et Java, mais **pas pour Lua**.
- Il n'existe **aucun binding Lua maintenu pour OGRE 1.x en 2026**.

### Chemins de migration

#### Option A — Régénérer avec SWIG 4.x (Recommandée)

Les fichiers `.i` existants dans `ogrelua/swig/` sont compatibles avec SWIG 4.x avec des modifications mineures :

**Changements breaking connus SWIG 1.3 → 4.x pour Lua :**
1. Espaces de noms C++ : maintenant mappés à des tables Lua (déjà gérés dans les .i existants)
2. Variables immutables : SWIG 4.x génère une erreur si on tente de modifier une constante. Compiler avec `-DSWIGLUA_IGNORE_SET_IMMUTABLE` pour restaurer l'ancien comportement.
3. `%module` avec options : syntaxe étendue dans SWIG 4.x, rétrocompatible.
4. `lua_isfunction` dans typemaps : API Lua inchangée entre 5.1 et 5.4.

**Procédure :**
```bash
swig -4.4.1 -c++ -lua -v -I/path/to/ogre/include \
     -DSWIGLUA_IGNORE_SET_IMMUTABLE \
     ogrelua/swig/Ogre.i
# Corriger les warnings générés
# Compiler le wrapper résultant
```

#### Option B — Réécrire avec sol2 (Effort important)

[sol2](https://github.com/ThePhD/sol2) est la bibliothèque C++/Lua la plus moderne et la plus utilisée. Elle permettrait de réécrire les bindings en C++17 moderne sans SWIG. Avantages : meilleure performance, API plus intuitive. Inconvénient : réécriture complète des 200+ bindings.

#### Option C — Utiliser LuaBridge3 (Effort modéré)

[LuaBridge3](https://github.com/kunitoki/LuaBridge3) est une alternative légère à sol2 compatible avec Lua 5.1-5.4. Moins de travail que sol2 pour des bindings simples.

### Action recommandée

**Option A** pour une remise en fonctionnement rapide. Si le projet doit être maintenu à long terme, envisager une migration vers **sol2 (Option B)** dans une seconde phase.

---

## 3. Lua

### Version utilisée en 2006

**Lua 5.1** — Runtime embarqué dans `prog/lua/5.1/` (headers + libray compilée Linux).

### Statut en 2026

Lua 5.1 est **toujours disponible** et largement distribuée. La version courante de Lua est 5.4.7 (2024). Lua 5.1 est maintenu pour compatibilité dans de nombreux systèmes embarqués et jeux vidéo.

**Compatibilité ascendante :** Lua 5.2 a introduit des changements incompatibles (suppression de `setfenv`/`getfenv`, changement de `module()`) mais le code de BBFx utilise Lua 5.1 sans fonctionnalités dépréciées problématiques. Le code est compatible avec Lua 5.1 natif sans modification.

### Disponibilité

```bash
# Ubuntu/WSL2
sudo apt install liblua5.1-dev lua5.1

# MSYS2
pacman -S mingw-w64-x86_64-lua51
```

Source : `https://www.lua.org/ftp/lua-5.1.5.tar.gz`

### Action recommandée

Utiliser **Lua 5.1.5** (dernière version de la série 5.1). Les binaires Linux disponibles dans le snapshot peuvent être réutilisés dans WSL2 si l'ABI est compatible. Sinon, utiliser le package `liblua5.1-dev` de la distribution.

---

## 4. SWIG

### Version utilisée en 2006

**SWIG 1.3.29** — Compilateur embarqué dans `prog/swig-1.3.29/` (sources C + binaire Linux `swig`).

### Statut en 2026

SWIG est **activement maintenu**. Version courante : **SWIG 4.4.1** (2025), disponible sur `https://www.swig.org/download.html`.

**Chronologie des versions importantes :**
- 1.3.40 (2010) : dernière de la série 1.3
- 2.0.0 (2010) : première version avec changement de licence (GPL → un choix entre GPL et LGPL)
- 3.0.0 (2014) : support C++11
- 4.0.0 (2019) : support C++17, refonte de la documentation
- 4.4.1 (2025) : version courante

**Compatibilité des fichiers .i existants :** Les fichiers `bbfx.i` et les fichiers `ogrelua/swig/*.i` sont écrits pour SWIG 1.3.29. Ils génèrent des **warnings** avec SWIG 4.x mais compilent généralement sans erreurs bloquantes. Les principaux ajustements nécessaires :
- Remplacer `%import` par `%include` si nécessaire
- Vérifier les directives `%exception` (syntaxe inchangée)
- Ajouter `-DSWIGLUA_IGNORE_SET_IMMUTABLE` si besoin

### Disponibilité Windows

```bash
# WSL2/Ubuntu
sudo apt install swig

# MSYS2
pacman -S mingw-w64-x86_64-swig

# Windows natif (exécutable précompilé)
# https://sourceforge.net/projects/swig/files/swig/swig-4.4.1/swigwin-4.4.1.zip
```

### Action recommandée

Utiliser **SWIG 4.4.1**. Le binaire SWIG 1.3.29 embarqué dans le snapshot est un binaire Linux ELF 32-bit — il peut fonctionner sous WSL2 si les bibliothèques 32-bit sont installées, mais il est préférable d'utiliser SWIG 4.x.

---

## 5. OIS (Open Input System)

### Version utilisée en 2006

**OIS ~0.9** — Sources présentes dans `workspace/ois/` (selon la configuration du SConstruct). Origine : SourceForge, projet `wgois`.

### Statut en 2026

OIS est **activement maintenu**. Migré de SourceForge vers **GitHub** (`https://github.com/wgois/OIS`).

**Dernière version : v1.6.0 (27 février 2025)**

Changements majeurs depuis 2006 :
- Build system migré de autotools → **CMake**
- Support XInput (Windows, vibrations)
- Améliorations des joysticks Linux
- API de base (création de InputManager, Keyboard, Mouse, Joystick) **inchangée et compatible avec BBFx**

### Installation

```bash
# Ubuntu/WSL2 (peut ne pas être dans les dépôts officiels)
git clone https://github.com/wgois/OIS
cd OIS && mkdir build && cd build
cmake .. -DCMAKE_INSTALL_PREFIX=/usr/local
make && sudo make install

# MSYS2
pacman -S mingw-w64-x86_64-OIS  # si disponible
# Sinon : compiler depuis les sources avec cmake
```

### Considérations Windows

Sur Windows natif, OIS utilise **DirectInput** pour clavier/souris et **XInput** pour manettes. Le passage de `HWND` (handle de fenêtre Windows) à la place du `Window handle` X11 est nécessaire — OGRE 1.4.x gère cela automatiquement via `getRenderWindow()->getCustomAttribute("HWND", &hwnd)`.

### Action recommandée

Utiliser **OIS v1.6.0** depuis GitHub. L'API est rétrocompatible avec la version 2006. Compiler depuis les sources avec CMake sous WSL2 ou MSYS2.

---

## 6. libjsw (Linux Joystick Wrapper)

### Contexte

libjsw est utilisé dans `Joystick.h/cpp` pour la lecture des joysticks Linux via `/dev/js*`. C'est la **seule dépendance strictement Linux-only** de BBFx.

### Version utilisée en 2006

libjsw ~2.x. La bibliothèque est référencée via `-ljsw` dans le SConstruct. Les fichiers de calibration `joystick.044f_b303` et `joystick.045e_0028` présents dans le snapshot attestent d'une utilisation avec deux manettes physiques (044f = Thrustmaster, 045e = Microsoft/Xbox).

### Statut en 2026

libjsw est **abandonné**. Pas de développement actif depuis les années 2000. Dépôt GitHub miroir : `https://github.com/herrsergio/libjsw`. Dernière modification : 2003.

**Portabilité :** Strictement Linux. Utilise directement `/dev/js*` via `<linux/joystick.h>` qui n'existe pas sur Windows (même via WSL2 — la prise en charge des joysticks USB en WSL2 nécessite `usbipd-win`).

### Alternatives

| Alternative | Plateforme | Notes |
|---|---|---|
| **SDL2** (`SDL_Joystick`) | Linux, Windows, macOS | Cross-platform, mature, API simple |
| **libenjoy** | Linux, Windows | Petit wrapper minimaliste, proche de libjsw conceptuellement |
| **Windows Multimedia API** (`joyGetPosEx`) | Windows uniquement | Disponible dans `winmm`, zéro dépendance |
| **XInput** | Windows uniquement | Microsoft, manettes Xbox et compatibles |
| **Linux kernel joystick** directement | Linux uniquement | Sans libjsw, utiliser `<linux/joystick.h>` directement |

**API libjsw utilisée dans BBFx (surface minimale à remplacer) :**
```c
JSGetAttributesList()           // détection des joysticks disponibles
JSOpen(device, calibFile)       // ouverture avec calibration
JSClose()                       // fermeture
JSUpdate(js)                    // lecture non-bloquante de l'état
js->axis[i]                     // valeur d'axe normalisée (-1.0 à 1.0)
js->button[i]                   // état bouton (0/1)
```

Cette surface est très réduite → remplacement par SDL2 estimé à **200-300 lignes** de C++.

### Action recommandée

**WSL2** : libjsw peut fonctionner si le joystick USB est passé à la VM via `usbipd-win`. Alternative : remplacer par SDL2 pour une solution plus robuste.

**Windows natif** : remplacer par **SDL2** (cross-platform) ou Windows Multimedia API (plus simple si support Xbox non requis).

```bash
# Dépendance SDL2
# Ubuntu/WSL2
sudo apt install libsdl2-dev

# MSYS2
pacman -S mingw-w64-x86_64-SDL2
```

---

## 7. Boost Graph Library

### Version utilisée en 2006

**Boost ~1.33** — Utilisé via `<boost/graph/adjacency_list.hpp>` et `<boost/graph/graph_traits.hpp>`.

### Statut en 2026

Boost est **activement maintenu**. Version courante : Boost 1.87 (2025). La Boost Graph Library (BGL) est une composante stable de Boost dont l'API n'a pas changé de façon incompatible depuis 2006.

**Compatibilité :** Le code `Animator.h` utilise des features BGL basiques (`adjacency_list`, `graph_traits`, `property_map`) qui sont inchangées entre Boost 1.33 et 1.87.

### Disponibilité

```bash
# Ubuntu/WSL2
sudo apt install libboost-graph-dev

# MSYS2
pacman -S mingw-w64-x86_64-boost
```

### Action recommandée

Utiliser la version de Boost disponible dans le gestionnaire de paquets. Aucune modification du code BBFx n'est requise.

---

## 8. POSIX Threads (pthread)

### Version utilisée en 2006

`pthread` natif Linux — utilisé dans `core/Mutex.h/cpp` pour les mutex récursifs (`PTHREAD_MUTEX_RECURSIVE_NP`).

### Statut en 2026

POSIX pthreads est inchangé. La constante `PTHREAD_MUTEX_RECURSIVE_NP` est la version **non-portable** (NP = Non Portable) de `PTHREAD_MUTEX_RECURSIVE`. Elle fonctionne sur Linux mais pas nécessairement sur d'autres systèmes.

### Portabilité Windows

| Environnement | Solution pthread |
|---|---|
| **WSL2** | Native glibc pthreads — aucun changement requis |
| **MSYS2/MinGW** | `winpthreads` (inclus par défaut, flag `-pthread`) |
| **MSVC** | `pthreads4w` (`https://sourceforge.net/projects/pthreads4w/`) ou migration vers `std::mutex` |

**Modification mineure requise :**
```cpp
// Avant (Linux-only)
PTHREAD_MUTEX_RECURSIVE_NP

// Après (portable POSIX)
PTHREAD_MUTEX_RECURSIVE
```

### Action recommandée

Sous WSL2 : aucun changement requis. Remplacer `PTHREAD_MUTEX_RECURSIVE_NP` par `PTHREAD_MUTEX_RECURSIVE` pour la portabilité.

---

## 9. SCons

### Version utilisée en 2006

**SCons ~0.96** — Python 2, scripts en `prog/workspace/bbfx/src/SConstruct` et `ogrelua/SConstruct`.

### Statut en 2026

SCons est **activement maintenu**. Version courante : **SCons 4.8.x** (Python 3.7+).

**Problèmes de compatibilité Python 2 → Python 3 :**

Les SConstruct de BBFx utilisent des constructions Python 2 qui doivent être corrigées :

| Construction Python 2 | Correction Python 3 |
|---|---|
| `print "string"` | `print("string")` |
| `dict.has_key(k)` | `k in dict` |
| `dict.iteritems()` | `dict.items()` |
| `string` type → `unicode` | aucun changement dans les SConstruct BBFx |

**Les SConstruct de BBFx sont simples** et ne devraient nécessiter que 2-3 corrections.

**Alternative : Python 2 + SCons 2.x**
```bash
# Ubuntu : python2.7 encore disponible en 22.04
sudo apt install python2
pip2 install scons==2.5.1
python2 -m SCons
```

### Action recommandée

Corriger les 2-3 `print` statements dans les SConstruct pour les rendre compatibles Python 3, puis utiliser SCons 4.x.

---

## 10. g++ / GCC

### Version utilisée en 2006

**GCC ~4.0** sur Linux x86 — Flags: `-O2 -march=athlon` (processeur AMD Athlon).

### Statut en 2026

GCC courant : **GCC 13.x** (Ubuntu 22.04 fournit GCC 11.x). Nombreuses évolutions du compilateur qui affectent le code de 2006 :

| Problème | Impact | Solution |
|---|---|---|
| `std::auto_ptr` supprimé en C++17 | Bloquant | Compiler avec `-std=c++14` |
| Conversions implicites C++ plus strictes | Warnings/Erreurs | Corriger au cas par cas |
| `-march=athlon` obsolète sur x86_64 | Warning | Remplacer par `-march=native` ou supprimer |
| Headers dépréciés (`<ext/hash_map>` etc.) | Potentiel | Vérifier dans OGRE 1.4.9 |
| `register` keyword interdit en C++17 | Erreur | Compilation en C++14 |

**Flag de compilation recommandé pour OGRE 1.4.9 + BBFx :**
```bash
CXXFLAGS="-std=c++14 -O2 -march=native -w"
# -w : supprime les warnings (code ancien génère beaucoup de bruit)
# Enlever -w pour voir les problèmes réels
```

---

## 11. X11 / OpenGL / Système de fenêtrage

### Contexte

BBFx dans sa configuration d'origine utilise :
- X11 pour la gestion de fenêtre (paramètre `WINDOW` passé à OIS via `getCustomAttribute("WINDOW")`)
- OpenGL comme renderer OGRE (configuré dans `config.lua` : `"RenderSystem" = "OpenGL Rendering Subsystem"`)
- Plugin OGRE `RenderSystem_GL`

### Sur Windows 10 en 2026

Trois approches :

#### WSL2 + WSLg (Recommandée)
WSLg (Windows Subsystem for Linux GUI) est intégré dans Windows 10 (21H2+). Il fournit :
- Serveur XWayland automatiquement démarré
- Accélération OpenGL via la couche de traduction **Mesa D3D12** (OpenGL → DirectX 12)
- Pas de configuration X11 supplémentaire nécessaire

**Limites :** Performance OpenGL légèrement réduite par la couche de traduction. Pour des effets complexes, peut ne pas être suffisant.

#### X410 ou VcXsrv (Serveur X11 Windows)
Serveurs X11 natifs Windows pour WSL2 sans WSLg :
- **VcXsrv** : `https://vcxsrv.com/` — gratuit, mature
- **X410** : payant (Windows Store), meilleures performances
- Configurer `DISPLAY=:0` dans WSL2

#### OGRE avec Windows DirectX
En remplaçant X11 par Win32, OGRE peut utiliser DirectX nativement. Nécessite de modifier le `config.lua` pour utiliser `"Direct3D9 Rendering Subsystem"` ou `"Direct3D11 Rendering Subsystem"` et de compiler sous MSYS2 ou MSVC.

---

## 12. Dépendances médias et ressources

### Assets OGRE (`prog/bbfx.media/`)

| Répertoire | Contenu |
|---|---|
| `Bootstrap/` | Ressources OGRE core (fonts, overlays système) — fichiers ZIP |
| `General/` | Assets de la démo : `ogrehead.mesh`, matériaux, textures, particules |
| `gui/` | Overlays GUI personnalisés |

**Statut :** Ces assets sont présents dans le snapshot et sont dans des formats OGRE 1.x standard (`.mesh`, `.material`, `.compositor`, `.particle`). Ils sont **directement réutilisables** avec OGRE 1.4.9 sans modification.

### Ressources manquantes identifiées

Certaines références dans les scripts Lua pointent vers des ressources qui pourraient ne pas être dans le snapshot :
- `geosphere8000.mesh` (référencé dans `test-perlin.lua`)
- `robot.mesh` (exemple dans `scenespec.lua`)
- Certains matériaux GLSL (shaders Perlin)

Ces ressources sont disponibles dans les packs de démo d'OGRE 1.x.

---

## 13. Theora (Plugin vidéo)

### Contexte

Le plugin Theora est référencé dans `bbfx.lua` (`require "plugins.theora"`) et `test-theora/` dans le workspace. Il n'est pas compilé dans la version archivée du projet.

### Dépendances Theora

- `libtheora` : décodeur vidéo libre (codecs Ogg/Theora)
- `libogg` : container Ogg
- Plugin OGRE Theora : `workspace/test-theora/`

### Statut 2026

libtheora est disponible (`sudo apt install libtheora-dev`). Le plugin OGRE Theora devra probablement être recompilé depuis les sources. Recommandé de le **mettre en commentaire** lors de la phase initiale de remise en fonctionnement et de l'activer dans une seconde phase.

---

## Récapitulatif des actions par priorité

### Priorité haute (bloquant)
1. **OGRE 1.4.9** : télécharger les sources, compiler sous WSL2
2. **OgreLua** : régénérer les bindings avec SWIG 4.x

### Priorité moyenne (nécessaire)
3. **libjsw** : remplacer par SDL2 (200-300 lignes de C++)
4. **SConstruct** : adapter les chemins et corriger la syntaxe Python 3
5. **SWIG** : installer 4.4.1 et régénérer

### Priorité faible (mineure)
6. **OIS** : compiler OIS 1.6.0 depuis GitHub
7. **pthread** : remplacer `PTHREAD_MUTEX_RECURSIVE_NP` par `PTHREAD_MUTEX_RECURSIVE`
8. **Flags GCC** : remplacer `-march=athlon` par `-march=native`

### Non bloquant pour la phase initiale
9. **Theora** : désactiver dans `bbfx.lua` pour les tests initiaux
10. **Plugin FX** : `fx/` n'est pas compilé dans la version archivée (commenté dans SConstruct)

---

---

## Etat des dependances v3.2.1 (Avril 2026)

Ce document analyse les dependances du projet **original 2006**. Le revival BBFx (v2.0+) utilise un stack entierement different, gere par **vcpkg** :

| Dependance | Version | Usage |
|---|---|---|
| **OGRE** | 14.5.2 | Rendu 3D (D3D11/Vulkan/GL) |
| **SDL3** | 3.x | Fenetre, input, capture audio |
| **sol2** | 3.x | Bindings C++/Lua (remplace SWIG) |
| **Lua** | 5.4+ | Runtime scripting |
| **Boost.Graph** | 1.90+ | DAG animation (seule dependance preservee de 2006) |
| **libtheora** | 1.2.0 | Decodage video Theora |
| **libogg** | 1.3.6 | Container Ogg |
| **Dear ImGui** | 1.91+ | Interface Studio (node editor, inspector, panels) |
| **imgui-node-editor** | — | Editeur de graphe visuel |

Build system : **CMake 3.20+** (remplace SCons). Compilateur : **MSVC 2022 (C++20)** ou GCC 11+. Voir `bbfx-revival/README.md` pour les instructions de build actuelles.

*Document original etabli en mars 2026. Note v3.2.1 ajoutee en avril 2026. Sebastien Jullien.*

---

## Etat des dependances v3.2.2 (Avril 2026)

Aucune nouvelle dependance ajoutee en v3.2.2. Stack inchangee depuis v3.2.0 :

| Dependance | Version | Usage |
|-----------|---------|-------|
| OGRE | 14.5.2 | Rendu 3D, scene graph, materials |
| SDL3 | 3.x | Input (clavier, souris, joystick), audio capture |
| sol2 | 3.x | Bindings Lua↔C++ |
| Lua | 5.4+ | Scripting, presets, REPL |
| Boost.Graph | 1.84+ | DAG Animator |
| Dear ImGui | docking | GUI Studio |
| imgui-node-editor | 0.9+ | Node editor visuel |
| nlohmann/json | 3.x | Serialisation projet |
| libtheora/libogg | 1.x | Video Theora |

## Etat des dependances v3.2.3 (Avril 2026)

Aucune nouvelle dependance ajoutee en v3.2.3. Stack inchangee. Le systeme d'automation (AutomationData, AutomationEngine, AutomationCommands) utilise exclusivement nlohmann/json pour la serialisation et les structures STL standard (vector, map, set, lower_bound). Le port multiLink dans le DAG est implemente avec les memes structures Boost.Graph existantes.

## Etat des dependances v3.2.4 (Avril 2026)

Aucune nouvelle dependance ajoutee en v3.2.4. Stack inchangee. Les nouveaux modules (TextureThumbnailCache, CompositorStackPanel, TextureNode, MaterialNode) utilisent exclusivement les APIs OGRE 14 existantes (TextureManager, MaterialManager, CompositorManager, RenderTexture) et ImGui (Image, DragDropSource/Target). Le renderer passe en GL3Plus par defaut avec option runtime --d3d11 via le plugin RenderSystem_GL3Plus deja present dans la stack.

## Etat des dependances v3.2.5 (Avril 2026)

Changements majeurs dans les dependances :

| Dependance | Avant | Apres | Raison |
|-----------|-------|-------|--------|
| **Dear ImGui** | v1.91.6-docking | **v1.92.7-docking** | Derniere version, meilleur support fonts dynamiques |
| **imgui_test_engine** | (absent) | **main (FetchContent)** | Automatisation tests UI, 25 tests enregistres |
| **imgui-node-editor** | thedmd/develop | thedmd/develop **(avec 2 patches CMake)** | Compat v1.92 : operator*(float,ImVec2) guard + ImRect::Floor inline |

### Nouvelles dependances

**imgui_test_engine** (ocornut/imgui_test_engine, branche main) :
- Integration via FetchContent dans CMakeLists.txt
- 8 fichiers source compiles dans imgui_studio lib
- Defines requis : IMGUI_ENABLE_TEST_ENGINE=1, IMGUI_TEST_ENGINE_ENABLE_COROUTINE_STDTHREAD_IMPL=1, IMGUI_TEST_ENGINE_ENABLE_STD_FUNCTION
- Licence : gratuit pour individus/petits projets/open-source

### Patches CMake automatiques

imgui-node-editor (thedmd/develop) necessite 2 patches automatiques pour ImGui v1.92 :
1. `imgui_extra_math.inl` : guard `#if IMGUI_VERSION_NUM < 19200` autour de `operator*(float, ImVec2)` (deja defini nativement en v1.92)
2. `imgui_node_editor.cpp` : 6 occurrences de `.Floor()` remplacees par `ImFloor()` inline sur Min/Max (methode supprimee en v1.92)

### Stack complete v3.2.5

| Dependance | Version | Source |
|-----------|---------|--------|
| OGRE 14 | 14.5.2 | vcpkg |
| Dear ImGui | v1.92.7-docking | FetchContent |
| imgui-node-editor | develop | FetchContent (thedmd, patche) |
| imgui_test_engine | main | FetchContent (ocornut) |
| SDL3 | latest | vcpkg |
| sol2 | 3.3.0+ | vcpkg |
| Lua | 5.5.0 | vcpkg |
| Boost.Graph | latest | vcpkg |
| nlohmann-json | 3.12+ | vcpkg |
| libtheora/libogg | latest | vcpkg |

## Etat des dependances v3.3 (Avril 2026)

Deux nouvelles dependances ajoutees en v3.3 :

| Dependance | Version | Source | Raison |
|-----------|---------|--------|--------|
| **rtmidi** | latest | vcpkg | Backend MIDI multi-device (MidiDeviceManager, MidiInputNode, MidiOutputNode) |
| **oscpack** | latest | vcpkg | Protocole OSC : parsing/serialisation messages (OscInputNode, OscOutputNode, UdpServer) |

### Stack complete v3.3

| Dependance | Version | Source |
|-----------|---------|--------|
| OGRE 14 | 14.5.2 | vcpkg |
| Dear ImGui | v1.92.7-docking | FetchContent |
| imgui-node-editor | develop | FetchContent (thedmd, patche) |
| imgui_test_engine | main | FetchContent (ocornut) |
| SDL3 | latest | vcpkg |
| sol2 | 3.3.0+ | vcpkg |
| Lua | 5.5.0 | vcpkg |
| Boost.Graph | latest | vcpkg |
| nlohmann-json | 3.12+ | vcpkg |
| libtheora/libogg | latest | vcpkg |
| **rtmidi** | latest | vcpkg |
| **oscpack** | latest | vcpkg |
| NDI SDK | optional | externe (ifdef BBFX_HAS_NDI) |

## Etat des dependances v3.4 (Avril 2026)

Aucune nouvelle dependance vcpkg ajoutee en v3.4. Les nouvelles fonctionnalites (Spout, NDI, Artnet, DMA-BUF) sont toutes **optionnelles** avec compilation conditionnelle :

| Dependance | Type | CMake option | Usage |
|-----------|------|-------------|-------|
| **Spout SDK** | Optionnel, OFF par defaut | `BBFX_HAS_SPOUT` | Texture sharing Windows (SpoutTextureSender) |
| **NDI SDK** | Optionnel, OFF par defaut | `BBFX_HAS_NDI` | Video over IP (NdiTextureSender, NdiOutputNode) |
| **EGL/GBM** | Optionnel, Linux only | `BBFX_HAS_DMABUF` | DMA-BUF texture sharing Linux (DmaBufTextureSender) |
| **stb_image.h** | Header-only, deja present | — | Chargement images background SurfaceEditorPanel |

### Architecture texture sharing

v3.4 introduit `TextureShareSender` (interface abstraite + factory) avec 3 backends :
- `SpoutTextureSender` (Windows, Spout SDK)
- `DmaBufTextureSender` (Linux, EGL/GBM)
- `NullTextureSender` (fallback quand aucun backend disponible)

Le protocole Art-Net/DMX utilise des sockets UDP bruts (winsock2.h / POSIX) sans dependance externe.

### Stack complete v3.4

| Dependance | Version | Source |
|-----------|---------|--------|
| OGRE 14 | 14.5.2 | vcpkg |
| Dear ImGui | v1.92.7-docking | FetchContent |
| imgui-node-editor | develop | FetchContent (thedmd, patche) |
| imgui_test_engine | main | FetchContent (ocornut) |
| SDL3 | latest | vcpkg |
| sol2 | 3.3.0+ | vcpkg |
| Lua | 5.5.0 | vcpkg |
| Boost.Graph | latest | vcpkg |
| nlohmann-json | 3.12+ | vcpkg |
| libtheora/libogg | latest | vcpkg |
| rtmidi | latest | vcpkg |
| oscpack | latest | vcpkg |
| NDI SDK | optional | externe (ifdef BBFX_HAS_NDI) |
| Spout SDK | optional | externe (ifdef BBFX_HAS_SPOUT) |
| EGL/GBM | optional | systeme Linux (ifdef BBFX_HAS_DMABUF) |

## Etat des dependances v3.5 (Avril 2026)

Six nouvelles dependances vcpkg ajoutees en v3.5 pour le systeme de plugins, le community browser, le media pipeline et la generation procedurale :

| Dependance | Version | Source | Raison |
|-----------|---------|--------|--------|
| **libcurl** | latest | vcpkg | HTTP client async : community browser fetch, plugin download, GitHub API |
| **minizip-ng** | latest | vcpkg | Extraction ZIP securisee pour pipeline install plugins (path traversal + zip bomb protection) |
| **asio** | latest | vcpkg | I/O async pour HttpClient thread worker et WebSocketClient (stub) |
| **assimp** | latest | vcpkg | Import modeles 3D multi-format (OBJ, FBX, glTF) via MeshImporter |
| **stb** | latest | vcpkg | stb_image pour decodage GIF + PNG sequences (SequencePlayer) |
| **FastNoiseLite** | header-only | embarque | Generation bruit procedural (Simplex/Worley/Curl/FBM) pour NoiseGenerator |

### Architecture plugin — isolation et securite

v3.5 utilise **sol::environment** (sol2) pour isoler chaque plugin dans un sandbox Lua separe. Chaque plugin recoit une copie shadow de la table `bbfx` avec uniquement ses propres bindings `bbfx.plugin.*`. Les permissions (11 types) sont declarees dans manifest.json et verifiees a runtime. Aucune dependance externe pour le sandbox — repose entierement sur sol2 + std::filesystem canonical path checking.

### Architecture community — publish flow

Le publish flow utilise l'API GitHub REST v3 via HttpClient (libcurl). L'authentification passe par le **device flow OAuth** (pas de client-secret, affiche code+URL a l'utilisateur). Le token est stocke via XOR + base64 scramble dans SettingsManager JSON. Le pipeline : fork repo communautaire → create branch → commit fichiers plugin → create PR. Un GitHub Action CI dans le repo communautaire valide automatiquement chaque PR (schema manifest, tests).

### Architecture media

Le media pipeline v3.5 est modulaire :
- **FFmpegBridge** : lance `ffmpeg` en subprocess avec pipe stdin/stdout pour lecture frames. Pas de linkage direct a ffmpeg — invocation CLI. Requis : ffmpeg.exe dans le PATH.
- **ImageLoader** : wrapper OGRE TextureManager avec resource groups dynamiques
- **SequencePlayer** : decodage via stb_image (GIF) ou lecture fichiers sequentiels (PNG)
- **MeshImporter** : linkage statique assimp, conversion Assimp → Ogre::MeshPtr

### Stack complete v3.5

| Dependance | Version | Source |
|-----------|---------|--------|
| OGRE 14 | 14.5.2 | vcpkg |
| Dear ImGui | v1.92.7-docking | FetchContent |
| imgui-node-editor | develop | FetchContent (thedmd, patche) |
| imgui_test_engine | main | FetchContent (ocornut) |
| SDL3 | latest | vcpkg |
| sol2 | 3.3.0+ | vcpkg |
| Lua | 5.5.0 | vcpkg |
| Boost.Graph | latest | vcpkg |
| nlohmann-json | 3.12+ | vcpkg |
| libtheora/libogg | latest | vcpkg |
| rtmidi | latest | vcpkg |
| oscpack | latest | vcpkg |
| **libcurl** | latest | vcpkg |
| **minizip-ng** | latest | vcpkg |
| **asio** | latest | vcpkg |
| **assimp** | latest | vcpkg |
| **stb** | latest | vcpkg |
| NDI SDK | optional | externe (ifdef BBFX_HAS_NDI) |
| Spout SDK | optional | externe (ifdef BBFX_HAS_SPOUT) |
| EGL/GBM | optional | systeme Linux (ifdef BBFX_HAS_DMABUF) |
| FastNoiseLite | header-only | embarque (src/plugin/procedural/) |

## Etat des dependances v3.5.1 (Avril 2026)

**Aucune nouvelle dependance vcpkg ajoutee en v3.5.1.** La version 3.5.1 "Asset Library & Polish" est un release de contenu et de polish UI : tout est implemente avec les dependances deja en place depuis v3.5.

### Modules nouveaux livres avec dependances existantes

| Module v3.5.1 | Dependances utilisees | Source |
|--------------|----------------------|--------|
| **PostProcessStack** | OGRE 14 (RTT, Rectangle2D, _render direct) | deja vcpkg |
| **PostProcessNode + PostProcessEffect** | OGRE 14, ImGui | deja vcpkg / FetchContent |
| **AssetBrowserPanel** | ImGui (drag&drop payloads, ClipperHelper virtualisation) | FetchContent |
| **EffectRackPanel** | ImGui, MidiLearnManager (rtmidi) | deja en place |
| **CameraNode 6 modes** | OGRE math (Vector3/Quaternion/Matrix3) | OGRE 14 |
| **GeometryGenerator (mobius/lissajous/helix/diamond/star3d)** | OGRE Mesh API | OGRE 14 |
| **MeshGenerator::registerDefaults()** | OGRE MeshManager | OGRE 14 |
| **Materials BBFx VJ (Chrome/Neon/GlassVJ/Wireframe/...)** | OGRE Material scripts (.material) | OGRE 14 |
| **Skybox materials fonctionnels** | OGRE cubic_texture | OGRE 14 |
| **TextureNode lighting modes** | OGRE pass setAmbient/setSelfIllumination | OGRE 14 |
| **OrbitState persistence** | nlohmann-json (extraJson) | deja vcpkg |
| **Docking layout persistence** | ImGui SaveIniSettingsToDisk | FetchContent |
| **ShaderFxNode vec2/3/4 support** | sol2 + OGRE setNamedConstant | deja en place |
| **ShaderFxNode BPM fallback** | BeatDetector + Animator::getSourceNodes | deja en place |

### Architecture PostProcessStack — choix technique majeur

Le pipeline PostProcessStack contourne completement `Ogre::CompositorManager` car celui-ci corrompt le FBO de Dear ImGui en mode Studio (le compositor OGRE prend le controle du framebuffer, ImGui ne peut plus dessiner). Solution v3.5.1 :
- Ping-pong RTT custom (`_PostProcess_Ping`, `_PostProcess_Pong`)
- 3e RTT `_PostProcess_PrevFrame` pour effets feedback (FeedbackZoom, MotionTrailFB)
- Rectangle2D fullscreen quad + `_setRenderTarget` + `_setViewport` + `_setPass` + `_render()` direct
- Les materiaux .material existants sont reutilises tels quels (compatibilite shaders BBFx)

Cela permet de faire fonctionner les 29 effets post-process en Studio sans necessiter une refonte complete d'OGRE.

### Stack complete v3.5.1

Identique a v3.5 (voir tableau ci-dessus). Aucun ajout, aucun retrait.

---

## Stack v3.5.3

- **Retirée** : Boost.Graph. Le graphe est écrit dans `src/core/Animator`.
- **Figées** : `imgui`, `imgui_test_engine` et `imgui-node-editor` à une révision précise dans `CMakeLists.txt`.
- **ogre-lua** : révision `v0.1.0-alpha`, prise sur GitHub à la première configuration.
- **Système** : DPAPI de Windows (`crypt32`) pour le jeton GitHub.
- **Programme externe** : `ffmpeg.exe` dans le PATH, seulement pour `bbfx.media` et pour assembler un export. BBFx fonctionne sans.

---

## Stack v3.6.0

- **Ajoutée** : `drlibs` (domaine public ou MIT-0), pour lire les WAV, FLAC et MP3. Seule bibliothèque ajoutée.
- **Plus employées par le Studio** : `glBlitFramebuffer` et la vidéo convertie par le processeur ; la carte s'en charge.
- **Contenus** : polices, éclairages et modèles repris d'ailleurs sont tous nommés, avec leur licence, dans `resources/LICENSES.md`.
- **Programme externe** : `ffmpeg.exe`, pour l'export MP4 et l'import de vidéos. Sans lui, l'export laisse les images et le son.
- **Outils de contenu** (`tools/`) : Python 3 sans bibliothèque, CMake, et `ffmpeg` pour les aperçus.

---

## Stack v3.6.1

- **Aucune bibliothèque ajoutée ni retirée.**
- **Système** : `dbghelp` écrit l'état du programme après un arrêt brutal.
- **Livraison** : les licences de toutes les bibliothèques sont copiées dans `licenses`, à côté du programme.
- **CMake** : `tools/find-cmake.ps1` prend celui du PC s'il convient ; le lanceur et la recette l'emploient.

---

## Stack v3.9.0

- **pugixml** ajoutée : elle lit les fiches d'appareils de lumière. OGRE l'amenait déjà ; BBFx l'emploie maintenant lui-même, donc `vcpkg.json` la nomme.
- **Art-Net et sACN** sont écrits dans `src/light`, sans bibliothèque.
- **Fiches d'appareils** : le catalogue vient de l'Open Fixture Library et de QLC+. Ses sources et leurs licences sont nommées dans `resources/LICENSES.md`.

---

## Stack v3.8.0

- **Aucune bibliothèque ajoutée ni retirée.** La caméra se lit avec SDL3, déjà là : Media Foundation sous Windows, V4L2 ou PipeWire sous Linux.
- **Aucun fichier téléchargé.** Les deux nuages de points, les deux vidéos, les deux morceaux et les sept modèles sont créés par les programmes de `tools`.
- **Séparer une personne** se fait par comparaison avec la scène vide, sur la carte graphique : aucun modèle d'IA.

---

## Stack v3.7.0

- **Aucune bibliothèque ajoutée ni retirée.** L'assistant, le pont et le service en ligne se servent de `nlohmann-json` et de `libcurl`, déjà là. Le protocole MCP est écrit dans `src/mcp`, sans bibliothèque.
- **Programmes extérieurs, facultatifs** : Claude Code ou Codex, installés par l'utilisateur. BBFx les cherche, ne les installe pas et ne les livre pas.
- **Police de l'interface** : les lettres absentes de celle d'ImGui (œ, Œ, Ÿ) viennent de Space Grotesk, déjà dans le pack.

---

## Stack v3.6.2

- **Aucune bibliothèque ajoutée ni retirée.** Sous Linux, SDL3 est compilé avec ALSA et D-Bus, et rtmidi avec ALSA.
- **sol2** : corrigé pour g++ dans `vcpkg-ports/sol2` (`one-name-per-lambda.diff`). À garder tant que sol2 ne l'a pas.
- **Linux** : GCC 14, les paquets de `tools/linux-packages.txt` et le triplet `x64-linux-bbfx`. Les bibliothèques sont partagées et partent avec le programme, dans `lib`.
- **Système, sous Linux** : `libsecret`, chargée au moment de s'en servir ; `xdg-mime`, pour ouvrir les projets et les liens ; `zenity` ou un portail de bureau, pour choisir un fichier.
