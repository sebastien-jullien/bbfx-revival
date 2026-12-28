# Les réglages et les fichiers

## La fenêtre Settings

**File > Settings...** (Ctrl+,). Tes choix s'appliquent quand tu cliques sur **Save** ; **Cancel** les abandonne.

![La fenêtre Settings.](../images/p_settings.webp)
*La fenêtre Settings.*

| Réglage | Plage | D'office | Effet |
|---|---|---|---|
| **Auto-save interval** | 30 à 600 s | 120 | Temps entre deux copies de secours. |
| **Font size** | 10 à 24 | 14 | Taille du texte. |
| **Render scale** | 0,25 à 2 | 1 | Finesse de l'image, dans la vue 3D comme sur les sorties. Plus bas : plus fluide, mais plus flou. Sans effet sur une [taille choisie](../guide/sorties-mapping.md#la-taille-de-limage) dans l'Output Manager. |
| **Lower it when the graphics card falls behind** | oui ou non | non | Baisse la finesse toute seule quand la carte ne suit plus. L'export garde toujours sa taille. |
| **Default texture lighting** | unlit, lit, emissive | lit | Éclairage des nouvelles textures. |
| **Default BPM** | 60 à 240 | 120 | Tempo des nouveaux projets. |
| **Output** | liste | Windows default, ou System default sous Linux | La sortie son du morceau. |
| **Muted on this PC** | oui ou non | non | Coupe le son du morceau ; le show continue de le suivre. |
| **Local command port (33195)** | oui ou non | oui | Laisse les outils de ce même ordinateur commander BBFx. |
| **Other PCs...** | bouton | | Ouvre le panneau [Network](../guide/plusieurs-pc.md). |
| **Community list cache (min)** | 0 à 1440 | 60 | Âge maximal de la liste des plugins en ligne. |
| **Open them with this BBFx** | bouton | | Associe les fichiers `.bbfx-project` et les liens `bbfx://` à ce programme. |

## Où sont mes fichiers

Tes fichiers sont dans `Documents\BBFx`. Sous Linux, dans le dossier `BBFx` de tes documents :

| Dossier | Contenu |
|---|---|
| `projects` | Tes projets. |
| `presets` | Tes presets. |
| `scenes` | Tes scènes. |
| `videos` | Tes vidéos, une fois converties. |
| `mappings` | Tes liaisons MIDI. |
| `sets` | Tes sets. |
| `exports` | Les vidéos et les images exportées. |
| `recordings` | Tes [prises](../guide/prises.md). |
| `screenshots` | Les captures d'écran. |
| `plugins` | Les plugins installés. |
| `autosave` | La copie de secours d'un projet jamais enregistré. Celle des autres est à côté du projet, avec la fin `.autosave`. |

Les réglages du programme sont dans `%APPDATA%\BBFx`. Sous Linux, dans `~/.config/BBFx` :

| Fichier | Contenu |
|---|---|
| `settings.json` | Les réglages. |
| `imgui.ini` | La place des panneaux. |
| `session.json` | Ce qu'il faut pour reprendre après une coupure. |
| `set.json` | Le set en cours. |
| `bbfx.log` | Le journal du moteur 3D, à joindre à un rapport de souci. Ajoutes-y le texte du terminal, la fenêtre noire ouverte avec BBFx : les erreurs des scripts s'y écrivent. |
| `known_code.txt` | Les codes Lua que tu as [autorisés](../guide/projets.md#un-projet-reçu-de-quelquun-dautre). |
| `music` | Le tempo et les parties trouvés dans tes morceaux, pour ne pas les chercher deux fois. |
| `crashes` | L'état du programme après un arrêt brutal, les cinq derniers. À joindre aussi à un rapport de souci. Ni tes projets ni tes réglages n'y sont. |

Le dossier `.bbfx` de ton dossier personnel garde l'historique de la console et les fichiers de [`bbfx.assets`](api-lua.md#assets). Le dossier `Documents\BBFx\.community-cache` garde la liste des plugins en ligne et leurs images. Les effacer est sans danger.

Rien n'est écrit dans le dossier du programme.

## Séparer les fichiers

La variable `BBFX_USER_DIR` range tout ailleurs, par exemple pour un essai :

```powershell
$env:BBFX_USER_DIR = "D:\essai-bbfx"; .\bbfx-studio
```

Sous Linux :

```sh
BBFX_USER_DIR=~/essai-bbfx bash bbfx-studio
```

BBFx y crée `documents`, `settings` et `cache`. Sous Windows, la variable vaut jusqu'à la fermeture de cette fenêtre PowerShell : ferme-la pour retrouver tes fichiers.

D'autres variables servent aux essais et à la recherche d'un défaut :

| Variable | Effet |
|---|---|
| `SDL_AUDIO_DRIVER=dummy` | Aucun son, ni joué ni écouté. Un show continue de suivre son morceau. |
| `BBFX_MIDI=off` | Coupe le MIDI. |
| `BBFX_COMMAND_PORT=33196` | Change le port des commandes, pour lancer deux BBFx à la fois. |
| `BBFX_NO_GPU_SIM=1` | Calcule les particules du `GpuParticleNode` avec le processeur, pour comparer. |
| `BBFX_GL_DEBUG=1` | Écrit dans le journal ce que le pilote graphique refuse. |
| `BBFX_DEBUG_LOG=1` | Écrit plus de détails dans le terminal où BBFx a été lancé. |
| `BBFX_DEV=1` | Ajoute **Test Engine UI** au menu View : la fenêtre des essais automatiques. |

## Les sortes de fichiers

| Fin du nom | Contenu |
|---|---|
| `.bbfx-project` | Un [projet](format-projet.md). |
| `.bbfx-scene` | Une [scène](../guide/scenes-partition.md). |
| `.bbfx-set` | Un set. |
| `.bbfx-mapping` | Des liaisons MIDI. |
| `.bbfx-gamepad-mapping` | Des liaisons de manette. |
| `.bbfx-session` | Une prise enregistrée. |
| `.lua` | Un script, un preset ou un modèle. |
