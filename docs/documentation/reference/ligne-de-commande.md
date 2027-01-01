# Les options de lancement

## Le raccourci bbfx-studio

Ce raccourci n'existe que dans le dépôt de développement, `bbfx-revival`. Avec l'archive, lance `bbfx-studio.exe` (sous Linux, `bbfx-studio`) avec [les options du Studio](#les-options-du-studio). À la racine du dépôt :

```powershell
.\bbfx-studio
```

| Écriture | Effet |
|---|---|
| `.\bbfx-studio` | Lance la version de travail (Debug). |
| `.\bbfx-studio -Release` | Lance la version rapide. |
| `.\bbfx-studio --build` | Compile, puis lance. |
| `.\bbfx-studio D:\shows\mon.bbfx-project` | Ouvre un projet. Son chemin peut être complet, ou partir du dossier où tu es, ou de la racine du dépôt. |
| `.\bbfx-studio --show ignition` | Joue un show livré. [Toutes les options du Studio](#les-options-du-studio) s'écrivent de la même façon. |
| `.\bbfx-studio lua\demos\ma_scene.lua` | Lance un script, puis ouvre ton dernier projet : les nœuds créés par `dbg.create` s'y ajoutent. |

Sous Linux, et dans Git Bash, écris `bash bbfx-studio` à la place de `.\bbfx-studio`, avec les mêmes options : `bash bbfx-studio --release --build`.

## Les options du Studio

Elles se placent après `bbfx-studio.exe` (sous Linux, `./bbfx-studio`), ou après le raccourci.

| Option | Effet |
|---|---|
| `--default` ou `--reset` | Démarre à neuf : pas de dernier projet, panneaux à leur place d'origine (celle que tu avais choisie est oubliée). Tes réglages ne changent pas. |
| `--clear` | Efface pour de bon les réglages, la place des panneaux, la liste des projets récents et le compte GitHub, et éteint les plugins. Tes projets restent. |
| `--show <nom>` | Ouvre un [show](../demarrer/galerie.md) et le joue, par exemple `--show ignition`. |
| `--showcase` | Joue tous les shows l'un après l'autre, sans personne : vitrine, salle d'attente. |
| `--demo <nom>` | Ouvre un [exemple technique](demos.md). |
| `--fullscreen` ou `-f` | Démarre en plein écran. |
| `--silent` | Aucun son, quels que soient les réglages. |
| `--render <projet> <fichier.mp4>` | Fait une vidéo, puis quitte : voir [plus bas](#faire-une-vidéo-sans-louvrir). |
| `--d3d11` | Sans effet ici : le Studio dessine toujours avec OpenGL. |
| `--install <zip ou dossier>` | Installe un plugin, sans te montrer les droits qu'il demande, puis quitte. Le plugin démarre avec le Studio suivant. |
| `--uninstall <id>` | Retire un plugin, puis quitte. |
| `--validate-plugin <dossier>` | Contrôle un plugin, puis quitte. |
| `--list-plugins` | Liste les plugins, puis quitte. |
| `--export-plugin <dossier>` | Ne fait rien. Pour faire un plugin, ouvre BBFx et prends **Fichier > Exporter en plugin**. |
| `--deep-link <adresse>` | Suit une adresse `bbfx://`. |
| `--build` | Avec le raccourci seulement : compile, puis lance la nouvelle version. |

Les commandes de plugin rendent 0 si tout va bien, 1 sinon.

## Faire une vidéo sans l'ouvrir

```powershell
.\bbfx-studio.exe --render mon.bbfx-project sortie.mp4 --size 1920x1080 --fps 60
```

Sous Linux, la même ligne commence par `./bbfx-studio`.

À la place du projet, tu peux donner le nom d'un show livré. Pour une vidéo, le nom doit finir par `.mp4`, et il faut [ffmpeg](../guide/export.md#installer-ffmpeg). Tout autre nom devient un dossier : BBFx y écrit les images PNG et le son. Ces options se placent après `--render` :

| Option | Effet |
|---|---|
| `--size 1920x1080` | Taille de l'image. |
| `--fps 60` | Images par seconde. |
| `--section Final` | Une seule section de la partition. |
| `--bars 1-8` | De la mesure 1 à la mesure 8. |
| `--seconds 10` | Les dix premières secondes. |
| `--loop` | Une boucle sans coupure. |

## Le moteur seul

`bbfx.exe` joue un script sans l'interface. Il est à côté de `bbfx-studio.exe` ; dans le dépôt, c'est le dossier `build\windows-debug\Debug`, ou `build/linux-debug` sous Linux. Depuis ce dossier :

```powershell
.\bbfx.exe lua\demos\demo_geosphere.lua
```

Sous Linux : `./bbfx lua/demos/demo_geosphere.lua`.

Les autres [scripts de démonstration](demos.md#les-scripts-de-démonstration) se lancent de la même façon.

## Le pont vers un programme d'IA

`bbfx-mcp` est à côté de `bbfx-studio`. Un programme d'IA le lance lui-même : tu n'as pas à le faire. **Copier la configuration MCP**, dans les réglages, écrit la bonne ligne. Voir [se servir de BBFx depuis un autre programme d'IA](../guide/assistant-mcp.md).

| Option | Effet |
|---|---|
| `--channel <canal.json>` | Où trouver BBFx, quand il est ouvert. |
| `--docs <dossier>` | La documentation, lisible même quand BBFx est fermé. |

Il faut les deux.

## Les adresses bbfx://

Une page web peut demander à BBFx d'agir :

| Adresse | Effet |
|---|---|
| `bbfx://install/<id>` | Montre un plugin dans la fenêtre Plugins en ligne. |
| `bbfx://enable/<id>` | Allume un plugin, après ton accord. |
| `bbfx://disable/<id>` | L'éteint. |
| `bbfx://run/<id>/<nœud>` | Allume le plugin, après ton accord, et ajoute ce nœud à la scène. |
