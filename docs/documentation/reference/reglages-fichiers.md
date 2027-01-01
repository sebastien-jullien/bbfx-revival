# Les réglages et les fichiers

## La fenêtre Réglages

**Fichier > Réglages...** (Ctrl+,). Elle a deux onglets, **Général** et **Assistant**. Tes choix s'appliquent quand tu cliques sur **Enregistrer** ; **Annuler** les abandonne.

![La fenêtre Réglages.](../images/p_settings.webp)
*La fenêtre Réglages.*

### Général

| Réglage | Plage | D'office | Effet |
|---|---|---|---|
| **Langue** | Celle de ce PC, Français, English | Celle de ce PC | La langue de l'interface. Voir [la langue](../guide/langue.md). |
| **Enregistrement automatique (s)** | 30 à 600 | 120 | Temps entre deux copies de secours. |
| **Taille du texte** | 10 à 24 | 14 | Taille du texte. |
| **Échelle du rendu** | 0,25 à 2 | 1 | Finesse de l'image, dans la vue 3D comme sur les sorties. Plus bas : plus fluide, mais plus flou. Sans effet sur une [taille choisie](../guide/sorties-mapping.md#la-taille-de-limage) dans la fenêtre Sorties. |
| **La baisser quand la carte graphique ne suit plus** | oui ou non | non | Baisse la finesse toute seule quand la carte ne suit plus. L'export garde toujours sa taille. |
| **Éclairage des textures d'office** | Sans lumière, Éclairée par la scène, Lumineuse | Éclairée par la scène | Éclairage des nouvelles textures. |
| **BPM d'office** | 60 à 240 | 120 | Tempo des nouveaux projets. |
| **Sortie** | liste | Celle de Windows, ou celle du système sous Linux | La sortie son du morceau. |
| **Muet sur ce PC** | oui ou non | non | Coupe le son du morceau ; le show continue de le suivre. |
| **Port de commandes local (33195)** | oui ou non | oui | Laisse les outils de ce même ordinateur commander BBFx. |
| **Autres PC...** | bouton | | Ouvre le panneau [Réseau](../guide/plusieurs-pc.md). |
| **Garder la liste en ligne (min)** | 0 à 1440 | 60 | Âge maximal de la liste des plugins en ligne. |
| **Les ouvrir avec ce BBFx** | bouton | | Associe les fichiers `.bbfx-project` et les liens `bbfx://` à ce programme. |

### Assistant

| Réglage | Plage | D'office | Effet |
|---|---|---|---|
| **Utiliser l'assistant** | oui ou non | non | Allume [l'assistant](../guide/assistant.md). Il faut d'abord réussir **Vérifier**. |
| **Qui répond** | Codex, Claude Code, Service en ligne | celui qui est installé | Le programme ou le service qui répond. |
| **Modèle**, **Effort de réflexion** | liste | Celui d'office | Ce que propose ce programme. |
| **Programme** | fichier | trouvé sur ce PC | Où il se trouve, si BBFx ne le trouve pas. |
| **Adresse**, **Clé d'API**, **Modèle** | texte | | Pour un [service en ligne](../guide/assistant-cle.md). |
| **Vérifier** | bouton | | Cherche le programme, vérifie sa connexion et lui pose une question. |
| **Durée maximale d'une réponse (min)** | 1 à 60 | 10 | Au-delà, la réponse s'arrête. |
| **Outils par réponse** | 5 à 200 | 60 | Combien de fois il peut regarder, chercher ou modifier. |
| **En mode Performance, me demander avant de changer l'image** | oui ou non | oui | Une carte pour chaque geste qui se voit. |
| **Autoriser les programmes d'IA de ce PC à se servir de BBFx** | oui ou non | non | [Un autre programme d'IA](../guide/assistant-mcp.md) reçoit les mêmes outils. |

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
| `fixtures` | Tes [fiches d'appareils de lumière](format-fiche.md), une par fichier, dans un dossier par marque. Celles que tu importes y arrivent, et leurs objets 3D dans `fixtures\bodies`. |
| `exports` | Les vidéos et les images exportées. |
| `recordings` | Tes [prises](../guide/prises.md), et les enregistrements d'une console de lumière. |
| `screenshots` | Les captures d'écran. |
| `plugins` | Les plugins installés. |
| `Assistant` | Les conversations enregistrées en texte. |
| `autosave` | La copie de secours d'un projet jamais enregistré. Celle des autres est à côté du projet, avec la fin `.autosave`. |

Les réglages du programme sont dans `%APPDATA%\BBFx`. Sous Linux, dans `~/.config/BBFx` :

| Fichier | Contenu |
|---|---|
| `settings.json` | Les réglages. S'y trouvent aussi l'adresse de tes boîtiers DMX et l'empreinte des projets autorisés à envoyer de la lumière. |
| `imgui.ini` | La place des panneaux. |
| `session.json` | Ce qu'il faut pour reprendre après une coupure. |
| `set.json` | Le set en cours. |
| `bbfx.log` | Le journal du moteur 3D, à joindre à un rapport de souci. Ajoutes-y le texte du terminal, la fenêtre noire ouverte avec BBFx : les erreurs des scripts s'y écrivent. |
| `known_code.txt` | Les codes Lua que tu as [autorisés](../guide/projets.md#un-projet-reçu-de-quelquun-dautre). |
| `assistant` | Tes [conversations](../guide/assistant.md#les-conversations) avec l'assistant, et ses fichiers de travail. |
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
| `BBFX_CAMERA=off` | Aucune caméra : un film joue à la place. |
| `BBFX_DMX=off` | Aucun paquet Art-Net ni sACN, ni envoyé ni reçu. Aucun appareil ne s'allume. |
| `BBFX_DMX=local` | Les paquets ne quittent pas ce PC, pour essayer avec un simulateur. |
| `BBFX_DMX_PORT=47600` | Change le port d'Art-Net ; sACN prend le suivant, ici 47601. D'office : 6454 et 5568. |
| `BBFX_LANGUAGE=en` | Ouvre BBFx dans cette langue, sans changer ton réglage. |
| `BBFX_COMMAND_PORT=33196` | Change le port des commandes, pour lancer deux BBFx à la fois. |
| `BBFX_GITHUB_API=http://127.0.0.1:38600` | Avec `BBFX_USER_DIR` : la publication des plugins et les avis du catalogue vont à ce site d'essai, jamais à GitHub. |
| `BBFX_NO_GPU_SIM=1` | Calcule les particules du nœud Grains avec le processeur, pour comparer. |
| `BBFX_GL_DEBUG=1` | Écrit dans le journal ce que le pilote graphique refuse. |
| `BBFX_DEBUG_LOG=1` | Écrit plus de détails dans le terminal où BBFx a été lancé. |
| `BBFX_DEV=1` | Ajoute **Test Engine UI** au menu Affichage : la fenêtre des essais automatiques. |

## Les sortes de fichiers

| Fin du nom | Contenu |
|---|---|
| `.bbfx-project` | Un [projet](format-projet.md). |
| `.bbfx-scene` | Une [scène](../guide/scenes-partition.md). |
| `.bbfx-set` | Un set. |
| `.bbfx-mapping` | Des liaisons MIDI. |
| `.bbfx-gamepad-mapping` | Des liaisons de manette. |
| `.bbfx-session` | Une prise enregistrée. |
| `.bbfx-dmx` | Le show d'une console de lumière, enregistré par le réseau. |
| `.json` | Une [fiche d'appareil](format-fiche.md), dans `fixtures`. |
| `.qxf`, `.gdtf` | La fiche d'un appareil, faite pour QLC+ ou par son fabricant. Dépose le fichier sur BBFx pour l'ajouter. |
| `.mvr` | Une installation entière, dessinée dans un autre logiciel. |
| `.lua` | Un script, un preset ou un modèle. |
