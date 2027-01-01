# Documentation de BBFx

BBFx fabrique des shows d'images en 3D sur ta musique. Donne-lui un morceau : il en trouve le tempo et les parties, et peut écrire un show complet pour lui. Ou construis le tien, scène par scène, puis joue-le en direct ou fais-en une vidéo.

Cette documentation décrit la version **3.9.0**. Le dossier du programme en contient une copie sans les images, que lit l'assistant.

![BBFx Studio, avec l'exemple demo_vj_full ouvert.](images/interface_complete.webp)
*BBFx Studio, avec l'exemple demo_vj_full ouvert.*

## Par où commencer

| Tu veux… | Va voir |
|---|---|
| installer et lancer le programme | [Installer et lancer BBFx](demarrer/installer.md), ou [BBFx sous Linux](demarrer/linux.md) |
| voir ce que BBFx sait faire, ou lui donner ta musique | [La galerie et ta musique](demarrer/galerie.md) |
| monter un show en vingt minutes | [Ton premier show](demarrer/premier-show.md) |
| comprendre les nœuds en quelques minutes | [Ton premier visuel](demarrer/premier-visuel.md) |
| savoir à quoi sert chaque partie de la fenêtre | [Le tour de l'interface](demarrer/tour-interface.md) |
| préparer un concert | [Jouer en concert](guide/performance.md) |
| demander de l'aide, ou faire faire | [L'assistant](guide/assistant.md) |
| résoudre un problème | [Dépannage](annexes/depannage.md) |

## Le guide, tâche par tâche

- **Construire l'image** : [le graphe de nœuds](guide/graphe.md), [la vue 3D](guide/vue-3d.md), [les objets 3D](guide/objets-3d.md), [les matières et les textures](guide/matieres-textures.md), [les lumières](guide/lumieres.md), [la lumière de scène](guide/lumiere-scene.md), [l'image](guide/rendu.md), [les essaims, textes et formes](guide/essaims-formes.md), [les tunnels](guide/tunnels.md), [les mondes sans fin](guide/mondes.md), [les fluides](guide/fluides.md), [les nuages de points](guide/nuages-points.md), [les formes à plat](guide/formes-plates.md), [les shaders](guide/shaders.md), [les particules](guide/particules.md), [la vidéo](guide/video.md), [la caméra en direct](guide/camera-direct.md), [les effets d'image](guide/effets-image.md), [les caméras](guide/cameras.md).
- **La faire bouger** : [la musique](guide/musique.md), [les scènes et la partition](guide/scenes-partition.md), [la timeline](guide/timeline.md), [écouter une entrée son](guide/son-tempo.md), [les presets et les modèles](guide/presets-modeles.md).
- **La garder** : [les projets](guide/projets.md), [l'export en vidéo](guide/export.md), [garder une image fluide](guide/vitesse.md).
- **La jouer** : [le mode Performance](guide/performance.md), [les prises](guide/prises.md), [le panneau Set](guide/set-editor.md), [les sorties et le mapping](guide/sorties-mapping.md), [projeter sur un volume](guide/volumes.md).
- **La piloter** : [le MIDI](guide/midi.md), [l'OSC](guide/osc.md), [les manettes](guide/manettes.md), [la régie lumière](guide/regie-lumiere.md), [le DMX](guide/dmx.md), [les panneaux ELIDY](guide/panneaux-elidy.md), [les fiches d'appareils](guide/fiches-appareils.md), [plusieurs ordinateurs](guide/plusieurs-pc.md).
- **Se faire aider** : [l'assistant](guide/assistant.md), [sa clé d'API](guide/assistant-cle.md), [un autre programme d'IA](guide/assistant-mcp.md).
- **Aller plus loin** : [la langue](guide/langue.md), [les plugins](guide/plugins.md), [la console](guide/console.md).

## Les références

Tout ce que contient le programme, sans exception : [les shows, les scènes et les effets](reference/galerie.md), [les nœuds](reference/noeuds.md), [les presets](reference/presets.md), [les modèles](reference/modeles.md), [les exemples techniques](reference/demos.md), [les effets d'image](reference/effets-image.md), [les shaders](reference/shaders.md), [les objets et les matières](reference/ressources.md), [les menus](reference/menus.md), [les raccourcis](reference/raccourcis.md), [les réglages et les fichiers](reference/reglages-fichiers.md), [le format des projets](reference/format-projet.md), [le format d'une fiche d'appareil](reference/format-fiche.md), [les messages OSC](reference/osc.md), [les options de lancement](reference/ligne-de-commande.md), [les commandes dbg](reference/dbg.md), [l'API Lua](reference/api-lua.md).

## Pour les développeurs

[L'architecture](developpeurs/architecture.md), [compiler](developpeurs/compiler.md), [les essais](developpeurs/essais.md), [écrire un nœud](developpeurs/ecrire-noeud.md), [un preset](developpeurs/ecrire-preset.md), [un shader](developpeurs/ecrire-shader.md), [un plugin](developpeurs/ecrire-plugin.md), [la sécurité des plugins](developpeurs/securite.md), [mettre cette documentation à jour](developpeurs/documentation.md).

## Les annexes

[Dépannage](annexes/depannage.md), [glossaire](annexes/glossaire.md), [index](annexes/index.md).

## Comment lire ces pages

- Les mots **en gras** sont ceux de l'écran, tels quels, quand le programme est en français. Pour le passer d'une langue à l'autre : [la langue](guide/langue.md).
- `Ce style` désigne un nom exact : un nœud, une entrée, un fichier, une commande.
- **Fichier > Ouvrir...** veut dire : ouvre le menu **Fichier**, puis choisis **Ouvrir...**.

Auteur : Sébastien JULLIEN.
