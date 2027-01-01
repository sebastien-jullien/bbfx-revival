# L'architecture

BBFx a trois étages : un moteur en C++, une couche de scripts en Lua, et le Studio, l'interface.

| Étage | Rôle | Programme |
|---|---|---|
| **Moteur** | Le graphe, la musique, le dessin 3D (OGRE 14), la vidéo, le réseau. | `bbfx` |
| **Lua** | Shows, scènes, effets, modèles, plugins, essais. Relié au C++ par sol2. | les deux |
| **Studio** | Les panneaux (ImGui), l'annulation, les projets. | `bbfx-studio` |

## Les dossiers

Les chemins partent de la racine du dépôt, `bbfx-revival`.

| Dossier | Contenu |
|---|---|
| `src/core` | Graphe, nœuds de base, réglages, temps (`Transport`), partition (`Score`), emplacements des fichiers. |
| `src/fx` | Déformations, shaders, textures, effets d'image. |
| `src/audio`, `src/video`, `src/media` | Morceau et micro, vidéo Theora, images et objets d'autres formats. |
| `src/input`, `src/midi`, `src/osc`, `src/network` | Manettes, MIDI, OSC, commandes à distance, deux BBFx ensemble. |
| `src/light` | La lumière de scène, sans rien dessiner : fiches d'appareils, canaux, univers, envoi et réception (Art-Net, sACN), pupitre. |
| `src/timing` | Tempo et horloge. |
| `src/mcp` | `bbfx-mcp`, le petit programme qui relie BBFx à un programme d'IA. |
| `src/record` | Prises enregistrées et export des images. |
| `src/procedural` | Bruits, formes, fractales. |
| `src/plugin` | Plugins et leur espace fermé. |
| `src/bindings` | Ce que Lua voit du C++. |
| `src/studio` | L'application : `panels`, `nodes`, `commands`, `project`, `viewport`, `dialogs`, `gallery`, `render` pour la lumière, les appareils, les matières et le halo, et `assistant`. |
| `src/studio/Studio*.cpp` | `StudioApp`, un sujet par fichier : `StudioApp.cpp` (démarrage, boucle, raccourcis), `StudioProject.cpp` (ouvrir, enregistrer, récupérer), `StudioNodeTypes.cpp` (les types de nœuds), `StudioDialogs.cpp` (les fenêtres), `StudioTests.cpp` (les essais d'interface). |
| `src/studio/Debugger.cpp`, `Autotest.cpp` | Les commandes `dbg`, et la suite interne `dbg.test()`. |
| `lua` | Les scripts. **C'est ici qu'on les modifie** : la compilation les copie à côté du programme. |
| `lua/tests` | Les essais du Studio. |
| `tests` | Les essais du moteur seul et de la commande locale, la recette de Linux, le contrôle du pont, et de faux partenaires : un programme d'IA, un service, un boîtier de lumière. |
| `resources` | Objets, matières, textures, shaders, particules, vidéos. `resources/fixtures` contient les fiches d'appareils. `resources/pack` contient les morceaux, les polices, les lieux, la scène et les aperçus ; `resources/LICENSES.md` nomme chaque fichier et sa licence. |
| `resources/lang` | Les traductions : un fichier par langue. |
| `tools` | Fabrication des musiques, des objets, des fiches, des aperçus et du catalogue ; contrôle des traductions. |
| `data` | Mappings MIDI et scène de secours. |

## Une image, pas à pas

La boucle est dans `StudioApp::run` :

1. les actions en attente, celles qui changent le graphe ;
2. le clavier, la souris, les manettes, le MIDI ;
3. l'horloge avance, sur le morceau s'il joue ; la partition lance ses scènes et ses tops, puis les pistes de la timeline donnent leurs valeurs ;
4. le graphe est calculé, chaque nœud une fois, dans l'ordre des liens. Les nœuds d'une scène endormie sont sautés.
   Les univers DMX sont vidés juste avant ce calcul. Juste après, le pupitre s'applique et les canaux partent vers les boîtiers, si l'envoi est ouvert ;
5. les scènes visibles sont dessinées, puis envoyées aux sorties et à l'export ;
6. le réseau, le tempo et les plugins ;
7. l'interface est dessinée.

Une erreur dans une image est notée dans le journal, et la boucle continue. Un nœud qui échoue garde son erreur, visible dans l'Inspecteur, sans arrêter les autres.

## Le graphe

| Classe | Rôle |
|---|---|
| `AnimationNode` | Un nœud : des entrées, des sorties, `update()`. |
| `AnimationPort` | Une valeur, et les liens qui l'atteignent. |
| `ParamSpec` | Les réglages affichés par l'Inspecteur. |
| `Animator` | Tous les nœuds, leurs liens, l'ordre de calcul. |
| `NodeTypeRegistry` | Les types que l'on peut créer. |

Tout nœud a une entrée `enabled`. À 0, il n'est plus calculé et retire son effet.

## Le temps, les scènes et l'image

| Classe | Rôle |
|---|---|
| `Transport` | La position dans le show : lecture, saut, boucle. |
| `Music` | Joue le morceau et donne l'heure. L'image suit le son entendu. |
| `Sound` | Ce qu'écoutent les nœuds qui bougent en musique : le morceau, sinon le micro. |
| `Score`, `ScoreRunner` | Les sections du show et ce qu'elles lancent. |
| `SceneNode`, `Stages` | Une scène a son propre décor OGRE. `Stages` décide lesquelles sont calculées et dessinées. |
| `HdrChain` | Le rendu des projets neufs : lumière, ombres, brume, flou, halo, couleurs. |
| `Preload`, `ClipOpening` | Lisent images et vidéos à côté, pour que l'image ne s'arrête pas. |
| `ShowExporter` | L'export, image par image. |

## La lumière de scène

Un `FixtureNode` porte un groupe d'appareils du même modèle. Une seule valeur, calculée une fois par image, va à la fois à l'image et au câble : ce que tu vois est ce que reçoit l'appareil.

```
fiche + entrées + couches  →  état de chaque appareil  →  image  (StageField, FixtureBodies)
                                                       →  canaux (FixtureSignal → DmxUniverses → DmxSender)
```

### Dans `src/light`

| Classe | Rôle |
|---|---|
| `FixtureProfile` | Une [fiche d'appareil](../reference/format-fiche.md) : son corps, son faisceau, ses cellules, ses modes. |
| `FixtureLibrary` | Les fiches de BBFx, les tiennes et celles du projet. La liste se lit dans un autre fil. |
| `FixtureImport`, `QlcImport`, `GdtfImport` | Lisent les fiches de l'Open Fixture Library, de QLC+ et des fabricants. `ZipBox` lit l'archive en mémoire. |
| `LampLayout` | La place des appareils : ligne, cercle, grille, arche, mur. |
| `LightLayer`, `LightBlend` | Une couche : ce qu'un motif, une image ou un groupe fait aux cellules. |
| `FixtureSignal` | Passe d'un état à des canaux, et de canaux à un état. |
| `DmxUniverses` | Les canaux de cette image. Sur un même canal d'intensité, la valeur la plus haute gagne. |
| `Desk` | Le pupitre : **Général**, **Noir**, **Figer**, **Plein feu**, limite d'éclats, envoi ouvert ou non. |
| `DmxSender` | Envoie, dans son propre fil, 40 fois par seconde au plus. |
| `DmxReceiver` | Écoute, retient chaque source, cherche les boîtiers. |
| `DmxTape`, `DmxRecorder` | Le show d'une console, enregistré et rejoué. |

### Dans `src/studio`

| Classe | Rôle |
|---|---|
| `StageField` | Dessine les appareils en nombre. La vue est coupée en 32 × 18 × 16 cases, et chaque point de l'image ne lit que les lampes de sa case. Il ajoute les faisceaux dans la brume, les ombres et les reflets. |
| `FixtureBodies` | Dessine les corps. Une pièce se dessine en une seule fois, quel que soit le nombre d'appareils. |
| `LitGroup` | Les groupes d'appareils reliés à une même couche, vus comme un seul ensemble : une vague les traverse tous. |
| `LightConsent` | L'accord d'envoi, par projet et par ordinateur. |
| `LightRig`, `LightLooks` | Les états lumineux, leur fondu, les gestes du pupitre, et la partie `rig` du projet. |
| `LightPatch` | Les adresses, les conflits, la feuille de patch. |
| `LightsPanel`, `LightDeskBar` | Le panneau **Lumières**, et le pupitre du mode Performance. |

### Les règles de la lumière

- Un mètre vaut 20 unités : `light::kMetre`.
- `StageField` demande le rendu à grande dynamique. Sans appareil dans la scène, aucun de ses programmes ne tourne.
- Les univers sont vides au début de chaque image : ce que plus personne n'écrit revient au repos.
- Un nœud n'envoie jamais lui-même. Il écrit dans `DmxUniverses`, et `Desk` décide.
- Rien ne lit l'horloge de l'ordinateur : deux exports de la même partie donnent les mêmes images.
- Un nœud qui éclaire des appareils hérite de `light::LightLayer` : voir [une couche de lumière](ecrire-noeud.md#une-couche-de-lumière).

## L'assistant

| Classe | Rôle |
|---|---|
| `Tools`, `Catalogue` | Les 52 outils : leur nom, leur aide, ce qu'ils acceptent. Un seul catalogue pour tous. |
| `Channel` | La liaison locale, fermée aux autres ordinateurs. Chaque outil s'exécute entre deux images. |
| `Bridge`, dans `src/mcp` | Le protocole MCP. Il ne sait rien de BBFx : il demande la liste des outils et transmet. |
| `Provider`, `Programs` | Lance Claude Code ou Codex, sans leurs propres outils, et lit leur réponse. |
| `Service` | Le service en ligne, avec une clé d'API. |
| `Assistant`, `Conversations` | Une question, sa réponse, ses limites ; les conversations gardées. |
| `Cards` | Les cartes d'accord. Leur texte est écrit par BBFx. |
| `Photographer` | Les photos et les mesures de l'image. |

L'assistant n'a pas de chemin à lui : ses gestes passent par les mêmes commandes que l'interface, donc par l'annulation.

## La langue

`Language` lit `resources/lang`. Dans le code, un texte s'écrit en anglais, entouré de `tr("…")`, ou de `trLabel("…")` pour un bouton : son identifiant reste le même dans toutes les langues. Un nom de nœud, d'entrée ou de choix se montre avec `nodeName`, `portName` et `choiceName`, jamais tel quel. `python tools/lang/check.py` relève ce qui manque.

## Les règles à respecter

Ces habitudes évitent la plupart des soucis :

1. **Le lien d'objet.** Un nœud qui agit sur un objet déclare une entrée `entity` marquée comme lien d'objet, et retrouve l'objet par `Animator::getSourceNodes`.
2. **Les sorties en texte.** Un nœud qui fabrique une matière ou une texture publie son nom dans un réglage en lecture seule : `material_out` ou `texture_out`. Les autres nœuds le lisent.
3. **Le dernier relié gagne.** Entre plusieurs textures ou matières sur un même objet, un compteur (`nextCascadeApplySeq`) retient l'ordre.
4. **Du temps, pas des images.** Une vitesse se multiplie par `dt`. À l'export, `dt` est exact : ne lis jamais l'horloge de l'ordinateur.
5. **Entre deux images.** Tout ce qui crée, supprime ou recharge des nœuds depuis l'interface passe par `StudioApp::mBetweenFrames`.
6. **Toujours annulable.** Un geste de l'utilisateur passe par `CommandManager`.
7. **Les bons dossiers.** `UserPaths` donne chaque emplacement. Rien ne s'écrit à côté du programme.
8. **Jamais d'attente.** Une image se demande à `Preload` avec `ready(…)`, et le nœud garde ce qu'il montre tant que la réponse est non.
9. **Le bon décor.** Un nœud demande son décor avec `getScene()` : il vit peut-être dans une scène.
10. **Deux langues.** Tout texte montré passe par `tr`, et sa traduction est ajoutée à `fr.json`.
11. **Deux rendus.** Ce qui touche l'image se vérifie avec le rendu neuf et avec celui des anciens projets.

Le détail de chaque partie, version par version, est dans `docs/architecture.md`.
