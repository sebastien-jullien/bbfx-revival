# Constats

Relevés du 25 au 27 décembre 2026, en passant la documentation à BBFx 3.6.1. Le programme a été lancé et le code lu. La documentation n'a rien corrigé dans le programme.

**Le programme relu ici** est celui de l'archive `BBFx-Studio-3.6.1-win64.zip` du 26 décembre au soir (empreinte SHA-1 de `bbfx-studio.exe` : `1a94fc708e6b28832f518ac0134a4261b91ef26b`). Depuis, trois textes seulement y ont changé : la fenêtre des raccourcis et la description de deux modèles de projet, `beat_machine` et `full_performance` ; les démos par script ont été réparées.

**Où on en est**

| Constats | État dans la 3.6.1 livrée |
|---|---|
| 1 à 68 | Corrigés dans la 3.5.3. |
| 69 à 72, 74 à 83, 108, 124 | Corrigés dans la 3.6.0 ou au début de la 3.6.1. |
| 73, 84 à 107, 109 à 123, 125 à 132 | Corrigés dans la 3.6.1 livrée : voir [le tableau](#corrigés-dans-la-361-livrée). |

« Vu » : constaté à l'écran ou mesuré. « Lu » : constaté dans le code seulement. Les chemins sont ceux de `bbfx-revival/`.

## Constats ouverts

Aucun. Les constats 130 à 132, trouvés le 26 décembre dans le paquet du matin, sont corrigés dans celui du soir.

## Corrigés dans la 3.6.1 livrée

Contrôlés de deux façons : la suite `repaired`, relancée ici dans le programme livré, et la relecture ci-dessous pour tout ce que le guide en dit.

Tous les essais de `repaired` passent, REL-220 compris : les dix exemples enregistrés par la 3.5.2 s'ouvrent avec la même image que dans la 3.6.0.

| N° | Ce qui n'allait pas | Maintenant |
|---|---|---|
| 73 | BBFx se bloquait, de temps en temps, dans le pilote de la carte | Cause corrigée : les programmes de la carte se compilent dans le fil de l'image (`gl::compileInPlace`). Il ne se provoque pas à la demande ; aucun blocage pendant toute cette relecture |
| 84 | La palette effaçait un plugin sans demander | Fenêtre **Remove plugin** partout |
| 85 | `dependencies` sans effet | Suivi : ligne **Needs:**, message, arrêt en chaîne |
| 86 | Haut et bas inversés sur les coins, la grille et les bords fondus | Comptés depuis le haut ; **Counted from** pour les projets d'avant |
| 87 | La mire ne recevait ni clic ni Échap | Elle les reçoit |
| 88 | **Custom Camera** sans effet | La zone montre sa propre vue |
| 89 | **PANIC Warp**, **Reset Warp** et **Reset Grid** sans annulation | Ctrl+Z les annule |
| 90 | **Momentary** sans effet au clavier | Il tient tant que la touche est enfoncée |
| 91 | PANIC gardait un preset de la roue ; roue et fondu perdus | PANIC le retire ; ils sont gardés dans le projet |
| 92 | Pas de pad d'accord dans le menu ; preset de pad non relié | Ligne **Chord** ; il vise l'objet choisi |
| 93 | G, R et S suivaient l'outil de la barre ; cercle pris par le trait | Chacune fait son geste ; un cercle se prend par son cercle |
| 94 | Clics et dépôts décalés dans une vue étroite | Justes |
| 95 | L'attache d'un objet perdue à la réouverture | Gardée ; l'objet ne bouge plus quand on l'attache |
| 96 | Annuler la création d'un `RootTimeNode` fermait BBFx | L'horloge reste |
| 97 | Liens de valeur en double, lien resté en attente, **Enable** d'un seul nœud | Un seul lien dessiné, recherche refermée proprement, tout le choix |
| 98 | `mask_invert` n'inversait pas ; masque ignoré dans trois modes | Il inverse, et compte partout |
| 99 | `SpectrogramTextureNode` ignorait un analyseur | Il l'écoute |
| 100 | Les images de `MultiTextureBankNode` n'étaient lues par personne | Sorties `slot_0` à `slot_3`, réglage `texture_out` |
| 101 | `LFONode` calé sur le tempo : saut à chaque battement | Il continue |
| 102 | Nœud Lua relié à deux objets : deux fois trop vite | Un calcul par image |
| 103 | `gate` et `phase` ne suivaient pas leur nom | Ils le suivent |
| 104 | `texture_ready` à 1 pendant le passage | 1 quand l'image est prête |
| 105 | Entrée `time` d'un `ShaderFxNode` sans effet | Elle commande le temps |
| 106 | `emission_rate` : 0 n'arrêtait pas, -1 ne rendait rien | 0 arrête, -1 rend le débit du modèle ; **Rate 0** garde l'ancien sens dans un projet d'avant |
| 107 | Effet d'image décoché, impossible à rallumer autrement | Une seule case, partout |
| 109 | `timeDensity` est une lenteur | Inchangé, mais dit dans sa bulle |
| 110 | Une matière passait devant une image reliée après ; Heritage Pack vide | La dernière reliée l'emporte ; rubrique cachée |
| 111 | Bornes de `rotation` fausses ; `time_control` à 0 sans effet | Bornes en radians ; 0 = le début |
| 112 | Art-Net : canaux gardés à l'extinction ; LED coupée en RGBW | Remis à zéro ; 128 LED par univers |
| 113 | `color` et `vec3` d'un preset perdus ; preset personnel masqué | Arrivent au nœud ; « (mine) » |
| 114 | `created` changeait, `media` restait vide | `created` reste, `modified` est nouveau, `media` cite vidéos et shaders |
| 115 | Set sans enregistrer ; **Auto-map all** en double ; **Mapping preset** caché | BBFx propose d'enregistrer ; une commande par entrée ; montré avec toute manette |
| 116 | `bbfx://run` sans effet ; chemin complet refusé | Le nœud s'ajoute ; accepté |
| 117 | Ligne grise d'Undo History ; micro branché après coup | Elle s'arrête au bon endroit ; il s'entend |
| 118 | `MotionTrail` sans traînée | Vraie traînée |
| 119 | `ASCII` en points | Dix caractères |
| 120 | `DOF` selon la hauteur | Selon la distance |
| 121 | `WaveVertexShader` : tête d'ogre à la place de l'objet | Il déforme l'objet relié |
| 122 | Le réglage d'un `MathNode` mentait | Il suit l'entrée |
| 123 | Une image posée disparaissait à la réouverture | Elle revient |
| 125 | `BBFx/Chrome` et `BBFx/Reflective` en jaune et noir ; matières internes dans les listes | Elles reflètent une image ; listes triées |
| 126 | Visite guidée : mauvais geste | Texte juste |
| 127 | `.\bbfx-studio` ne connaissait pas `--show` ni `--render` | Toutes les options passent |
| 128 | `bbfx.ui.image` : « not found » | Elle charge l'image |
| 129 | `--install` fermait BBFx | Le plugin est noté, et démarre avec le Studio suivant |
| 130 | `datamosh`, `glitch_fx`, `motion_trail` et `pixel_sort` en jaune et noir | Leur objet a une matière ; sans image, un shader part d'un blanc |
| 131 | Particules éteintes dans deux exemples techniques, rares dans un troisième | Un `MapperNode` mène à un vrai débit |
| 132 | Changer la matière d'un objet retirait son shader | Le shader reste ; éteint ou supprimé, il montre ce qu'il couvrait |

## Corrigés depuis la 3.5.3

| N° | Ce qui n'allait pas | Depuis |
|---|---|---|
| 69 | Double-clic sur un curseur : une valeur de trop dans l'annulation | Un seul Ctrl+Z suffit |
| 70 | Surface Editor : textes coupés par le bord | Entiers |
| 71 | Le premier clic sur une zone la déplaçait | Elle ne bouge plus |
| 72 | `dbg.delete("time")` fermait BBFx | L'horloge ne se supprime plus |
| 74 | **Target Entity** restait vide | Il donne le nom des objets reliés |
| 75 | `--d3d11` empêchait le Studio de démarrer | L'option est sans effet, le Studio démarre |
| 76 | `dbg.test()`, puis un preset, fermait BBFx | BBFx continue |
| 77 à 79 | `CameraNode` : caméra dans l'objet, image à l'envers, `dolly_zoom` sans effet | Distances calculées d'après l'objet, image droite, angle de vue compensé |
| 80, 81 | Un `RootTimeNode` ou un `AccumulatorNode` créé par script finissait par disparaître | Ils restent |
| 82, 83 | Un plugin sans aucun droit lisait et écrivait hors de son dossier | Une liste écrite de fonctions, des chemins fermés |
| 84 | Le Community Browser ne montrait pas les droits et ne vérifiait pas toujours le fichier | Droits montrés, empreinte obligatoire |
| 86 | Zones comptées depuis le bas | Comptées depuis le haut |
| 89 | Surface Editor sans annulation | Déplacement, taille et nom s'annulent |
| 96 | **Delete group + all nodes** avec `time` fermait BBFx | L'horloge est gardée |
| 108 | **CameraNode** : vitesse affichée fausse, vue non rendue | Vitesse juste, **look_at** et vue rendue |
| 111 | **VideoLibraryNode** : `ping_pong` faisait comme `loop` | Il fait l'aller et le retour |
| 124 | Liens non dessinés en rouvrant un projet aux mêmes noms | Dessinés |

Les dix textes signalés dans `docs/user_manual.md`, `docs/premier_show.md`, `README.md` et `demo_network_sync.lua` ont été relus : ils sont corrigés.

## Relecture section par section

Comment lire le tableau :

- **rejoué** : `outils/relecture.lua` refait dans BBFx ce que dit la section, puis mesure le résultat ;
- **pas à pas** : un script suit les étapes écrites, jusqu'à l'image du manuel ;
- **gestes** : vrais clics et vraies touches ;
- **essais livrés** : une suite de `lua/tests` ;
- **exécuté** : la commande ou l'exemple a été lancé tel quel ;
- **comparé** : la page a été confrontée par un script à ce que dit le programme ;
- **vu** : regardé à l'écran ou sur une image prise pour ça ;
- **lu** : vérifié dans le code seulement ;
- **non vérifié** : n'a pas pu l'être, avec la raison.

<!-- registre -->
**698 sections dans 98 pages** : 385 essayées dans le programme, 287 comparées à ce qu'il dit ou regardées à l'écran, 25 vérifiées dans le code seulement, 1 non vérifiée. 892 vérifications rejouées par `relecture.lua`, aucune en échec.

### index.md

Toute la page : **comparé** : chaque lien mène à une page qui existe.


### demarrer/installer.md

| Section | Comment |
|---|---|
| Ce qu'il faut | **lu** : Windows seul a été essayé ; la configuration vient des fichiers du projet |
| Avec l'archive ZIP | **exécuté** : archive livrée décompressée puis lancée ; **non vérifié** : le bouton d'association des fichiers : il changerait les réglages de Windows |
| Avec l'installateur | **non vérifié** : décrit d'après sa configuration, `CMakeLists.txt` |
| Depuis le dépôt de développement | **lu** : `bbfx-studio.ps1` ; aucune compilation |
| Le premier lancement | **exécuté** : dossier utilisateur neuf : préparation du dessin, puis galerie |
| Où BBFx range tes fichiers | **rejoué** : 9 vérifications |
| Et ensuite | **comparé** : des liens |

### demarrer/linux.md

Toute la page : **exécuté** : archive livrée ouverte sous Debian 13 et Ubuntu 24.04, dans WSL ; recette complète sous Debian 13.

| Section | Comment |
|---|---|
| Ce qui change | **non vérifié** : un vrai PC Linux, un second écran, un contrôleur MIDI et une manette |
| Si ça ne démarre pas | **exécuté** : les bibliothèques ajoutées à un Debian réduit, jusqu'à l'ouverture |

### demarrer/galerie.md

Toute la page : **essais livrés** : `gallery`.

| Section | Comment |
|---|---|
| Les cinq pages | **rejoué** : 13 vérifications |
| Les onze shows | **rejoué** : 4 vérifications |
| Un show pour ta musique | **rejoué** : 2 vérifications |
| La visite guidée | **rejoué** : 6 vérifications |

### demarrer/premier-show.md

Toute la page : **rejoué** : la page entière, dans l'ordre, par `premier_show.lua`.

| Section | Comment |
|---|---|
| Et ensuite | **comparé** : des liens |

### demarrer/premier-visuel.md

En plus, pour toute la page : **pas à pas** : suivi à la souris et au clavier, images prises en chemin.

| Section | Comment |
|---|---|
| 1. Pars d'un projet vide | **rejoué** : 1 vérification |
| 2. Crée un objet | **rejoué** : 1 vérification |
| 3. Choisis sa forme | **rejoué** : 1 vérification |
| 4. Ajoute une lampe | **rejoué** : 2 vérifications |
| 5. Déforme-la | **rejoué** : 1 vérification |
| 6. Ajoute un effet d'image | **rejoué** : 2 vérifications |
| 7. Passe en mode concert | **rejoué** : 3 vérifications |
| 8. Enregistre | **rejoué** : 3 vérifications |
| Et ensuite | **comparé** : des liens |

### demarrer/tour-interface.md

Toute la page : **vu** : chaque panneau ouvert et photographié.

| Section | Comment |
|---|---|
| Choisir quelque chose | **rejoué** : 1 vérification |
| Afficher, déplacer, fermer un panneau | **rejoué** : 7 vérifications |
| Les autres panneaux | **rejoué** : 7 vérifications |
| La barre d'état | **vu** : texte par texte ; les témoins MIDI et CLK avec des appareils simulés |
| L'aide dans le programme | **rejoué** : 1 vérification |

### guide/graphe.md

Toute la page : **gestes** : menus, liens, copie, cadre, recherche rapide.

| Section | Comment |
|---|---|
| Lire un nœud | **rejoué** : 3 vérifications ; **vu** : bordure, [OFF] et [ERROR] |
| Créer un nœud | **rejoué** : 1 vérification |
| Relier | **rejoué** : 2 vérifications |
| Choisir et déplacer | **rejoué** : 5 vérifications |
| Le menu d'un nœud | **rejoué** : 7 vérifications |
| Régler un nœud | **rejoué** : 5 vérifications |
| L'horloge | **rejoué** : 2 vérifications |
| Un effet qui bouge tout seul | **rejoué** : 2 vérifications |

### guide/vue-3d.md

Toute la page : **gestes** : clic droit bref et maintenu, poignées, menus.

| Section | Comment |
|---|---|
| Se déplacer | **rejoué** : 6 vérifications |
| Choisir | **rejoué** : 2 vérifications |
| Déplacer, tourner, agrandir | **rejoué** : 8 vérifications |
| Les aides à l'écran | **vu** : absentes du mode Performance, des sorties et des exports |

### guide/objets-3d.md

| Section | Comment |
|---|---|
| Ajouter un objet | **rejoué** : 1 vérification |
| Ses réglages | **rejoué** : 2 vérifications |
| La liste des objets | **rejoué** : 9 vérifications |
| Éclairer | **rejoué** : 3 vérifications |
| Déformer | **rejoué** : 4 vérifications |
| Faire tourner un objet sur la musique | **rejoué** : 2 vérifications |
| Jouer une animation | **rejoué** : 6 vérifications |
| Le décor | **rejoué** : 4 vérifications ; **vu** : les trois sortes de fond |

### guide/matieres-textures.md

| Section | Comment |
|---|---|
| Poser une image sur un objet | **rejoué** : 4 vérifications |
| Poser une matière | **rejoué** : 2 vérifications |
| Quand plusieurs images visent le même objet | **rejoué** : 3 vérifications ; **essais livrés** : `repaired` |
| Mélanger, faire défiler, grouper | **rejoué** : 7 vérifications |
| Montrer une image fabriquée par un nœud | **rejoué** : 3 vérifications |
| Fabriquer une matière | **rejoué** : 3 vérifications ; **gestes** : Material Editor ; **pas à pas** : le plugin de la page, installé, puis sa matière posée et photographiée |

### guide/lumieres.md

En plus, pour toute la page : **essais livrés** : `light`.

| Section | Comment |
|---|---|
| Choisir sa lumière | **exécuté** : les trois nœuds côte à côte, dans le rendu des nouveaux projets et dans l'ancien |
| Une lampe | **rejoué** : 10 vérifications |
| Une rampe de projecteurs | **rejoué** : 8 vérifications |
| Quand c'est trop sombre | **lu** : conseils |

### guide/lumiere-scene.md

Toute la page : **rejoué** : chaque section, en français, dans le programme (`relecture_neuf.lua`).

| Section | Comment |
|---|---|
| Ton premier appareil | **rejoué** : 17 vérifications |
| Voir le faisceau | **rejoué** : 2 vérifications |
| Les faire bouger en musique | **rejoué** : 7 vérifications |
| Les sortes d'appareils | **rejoué** : 18 vérifications ; **vu** : chaque sorte photographiée allumée, et sa description relue sur l'image ; **gestes** : six lyres posées par de vrais clics |
| Les ranger | **rejoué** : 10 vérifications |
| Dessiner avec un motif | **rejoué** : 6 vérifications |
| Une image sur des lampes | **rejoué** : 4 vérifications |
| Régler plusieurs nœuds ensemble | **rejoué** : 4 vérifications |
| Garder un état lumineux | **rejoué** : 5 vérifications ; **gestes** : deux états enregistrés et rappelés par de vrais clics ; le menu du clic droit est lu dans le code |
| Le pupitre | **rejoué** : 5 vérifications |
| Aller plus vite | **rejoué** : 4 vérifications |
| Pour aller plus loin | **comparé** : des liens |

### guide/rendu.md

En plus, pour toute la page : **essais livrés** : `light`.

| Section | Comment |
|---|---|
| Choisir le rendu | **rejoué** : 2 vérifications |
| Donner un ton à l'image | **rejoué** : 14 vérifications |
| Éclairer avec un lieu | **rejoué** : 10 vérifications |
| La brume | **rejoué** : 2 vérifications |
| Des couleurs qui vont ensemble | **rejoué** : 2 vérifications |

### guide/essaims-formes.md

Toute la page : **essais livrés** : `many`.

| Section | Comment |
|---|---|
| Les faire suivre la musique | **rejoué** : 1 vérification |
| Un essaim | **rejoué** : 12 vérifications |
| Des particules par centaines de milliers | **rejoué** : 5 vérifications |
| Un titre en relief | **rejoué** : 4 vérifications |
| Des rubans | **rejoué** : 3 vérifications |
| Des formes sculptées | **rejoué** : 7 vérifications |
| Déformer un objet | **rejoué** : 7 vérifications |

### guide/tunnels.md

Toute la page : **essais livrés** : `tunnel`.

| Section | Comment |
|---|---|
| Un premier tunnel | **rejoué** : 5 vérifications |
| Sa forme et son chemin | **rejoué** : 18 vérifications |
| Ce que portent les parois | **rejoué** : 8 vérifications |
| Des dalles | **rejoué** : 5 vérifications |
| Des embranchements | **rejoué** : 2 vérifications |
| Le faire suivre la musique | **rejoué** : 2 vérifications |
| Mettre un objet ou une lampe dans le tunnel | **rejoué** : 5 vérifications |

### guide/mondes.md

Toute la page : **essais livrés** : `worlds`.

| Section | Comment |
|---|---|
| Choisir un monde | **rejoué** : 22 vérifications |
| Le régler | **rejoué** : 7 vérifications |
| Y mettre des objets | **rejoué** : 2 vérifications |

### guide/fluides.md

Toute la page : **essais livrés** : `fluid`.

| Section | Comment |
|---|---|
| Voir un premier fluide | **rejoué** : 10 vérifications |
| Les jets | **rejoué** : 3 vérifications |
| Le mouvement | **rejoué** : 3 vérifications |
| Faire fondre un mot ou une image | **rejoué** : 4 vérifications |
| Le pousser avec un film ou une caméra | **rejoué** : 3 vérifications |

### guide/nuages-points.md

Toute la page : **essais livrés** : `points`.

| Section | Comment |
|---|---|
| Montrer un lieu relevé | **rejoué** : 5 vérifications |
| Un film en relief | **rejoué** : 3 vérifications |
| Défaire et refaire | **rejoué** : 7 vérifications |
| Les laisser emporter par un fluide | **rejoué** : 3 vérifications |

### guide/formes-plates.md

Toute la page : **essais livrés** : `graphic`.

| Section | Comment |
|---|---|
| Un premier dessin | **rejoué** : 6 vérifications |
| Deux formes qui se croisent | **rejoué** : 5 vérifications |
| Le mouvement | **rejoué** : 5 vérifications |
| Un nouveau dessin à chaque mesure | **rejoué** : 5 vérifications |
| Un film en points d'imprimerie | **rejoué** : 3 vérifications |

### guide/shaders.md

| Section | Comment |
|---|---|
| Poser un shader sur un objet | **rejoué** : 4 vérifications |
| Le régler | **rejoué** : 11 vérifications |
| Piloter un shader avec un bouton MIDI | **pas à pas** : bouton simulé, plage de 0 à 6 |
| Lesquels choisir | **comparé** : des liens |

### guide/particules.md

| Section | Comment |
|---|---|
| Ajouter des particules | **rejoué** : 1 vérification |
| Les accrocher à un objet | **rejoué** : 1 vérification ; **pas à pas** : jusqu'à l'image |
| Les régler en direct | **rejoué** : 19 vérifications |

### guide/video.md

Toute la page : **essais livrés** : `video`, `clips`.

| Section | Comment |
|---|---|
| Poser une vidéo sur un objet | **rejoué** : 4 vérifications ; **pas à pas** : jusqu'à l'image |
| La caler sur la musique | **rejoué** : 6 vérifications |
| Rendre une partie transparente | **rejoué** : 1 vérification |
| À l'envers | **exécuté** : commande lancée, fichier inversé relu dans BBFx |
| Plusieurs vidéos | **rejoué** : 3 vérifications |

### guide/camera-direct.md

Toute la page : **essais livrés** : `camera`, avec une caméra d'essai.

| Section | Comment |
|---|---|
| Allumer la caméra | **rejoué** : 3 vérifications ; **non vérifié** : aucune vraie caméra n'a été allumée |
| La régler | **rejoué** : 6 vérifications |
| Découper une personne | **rejoué** : 4 vérifications |
| Jouer avec ses gestes | **rejoué** : 3 vérifications |

### guide/effets-image.md

| Section | Comment |
|---|---|
| Ajouter un effet | **rejoué** : 1 vérification |
| La chaîne d'effets | **rejoué** : 4 vérifications |
| Animer un effet | **rejoué** : 2 vérifications ; **pas à pas** : LFONode et MapperNode |

### guide/cameras.md

| Section | Comment |
|---|---|
| Les caméras | **vu** : la caméra de travail, un plan et un CameraNode, photographiés pour la page |
| Les plans | **rejoué** : 11 vérifications |
| Qui tient la caméra | **rejoué** : 4 vérifications |
| Le nœud Caméra | **rejoué** : 15 vérifications ; **pas à pas** : les deux caméras, photographiées sur la même scène |

### guide/musique.md

En plus, pour toute la page : **essais livrés** : `music`.

| Section | Comment |
|---|---|
| Choisir un morceau | **rejoué** : 5 vérifications |
| Corriger le tempo | **rejoué** : 1 vérification |
| Les parties du morceau | **rejoué** : 1 vérification |
| Relier la musique au graphe | **rejoué** : 12 vérifications |
| Jouer avec un micro | **rejoué** : 1 vérification |

### guide/scenes-partition.md

En plus, pour toute la page : **essais livrés** : `scene`, `score`.

| Section | Comment |
|---|---|
| Créer une scène | **rejoué** : 2 vérifications |
| Montrer une scène | **rejoué** : 15 vérifications |
| Écrire la partition | **rejoué** : 7 vérifications |
| Le séquenceur de pas | **rejoué** : 6 vérifications |

### guide/timeline.md

Toute la page : **gestes** : menus, pistes, accords, repères.

| Section | Comment |
|---|---|
| La lecture | **rejoué** : 4 vérifications |
| Les accords | **rejoué** : 7 vérifications |
| Les repères | **rejoué** : 4 vérifications |
| Dessiner un mouvement | **rejoué** : 2 vérifications |
| Enregistrer ses gestes | **rejoué** : 3 vérifications |

### guide/son-tempo.md

| Section | Comment |
|---|---|
| Choisir la source | **rejoué** : 1 vérification ; **non vérifié** : aucun micro réel : le son a été fabriqué par `dbg.audio_feed` |
| Un objet qui grossit avec la musique | **pas à pas** : avec un son grave fabriqué |
| Les bandes de fréquences | **rejoué** : 11 vérifications |
| Le tempo | **rejoué** : 1 vérification |
| Battre sans écouter | **rejoué** : 1 vérification |
| Voir le son | **rejoué** : 1 vérification |

### guide/presets-modeles.md

| Section | Comment |
|---|---|
| Les presets et les modèles | **vu** : les groupes du panneau Presets et les sous-menus de File, sur les photos |
| Ajouter un effet | **rejoué** : 3 vérifications |
| Partir d'un modèle | **rejoué** : 4 vérifications |
| Enregistrer un nœud réglé | **gestes** : le fichier est écrit, le preset revient dans My presets |
| La roue | **rejoué** : 1 vérification |

### guide/projets.md

| Section | Comment |
|---|---|
| Enregistrer et ouvrir | **rejoué** : 7 vérifications |
| La sauvegarde automatique | **essais livrés** : `startup` : deux arrêts brutaux, deux récupérations, fermeture normale, projet abîmé, projet disparu |
| Les fichiers liés | **rejoué** : 2 vérifications |
| Ce que le projet garde | **rejoué** : 6 vérifications ; **essais livrés** : `projects` et `repaired` |
| Un projet reçu de quelqu'un d'autre | **rejoué** : 4 vérifications ; **essais livrés** : `safety` |
| Les anciens projets | **rejoué** : 2 vérifications ; **essais livrés** : `projects` : les dix exemples écrits par la 3.5.2 |
| Annuler | **rejoué** : 1 vérification |

### guide/export.md

Toute la page : **essais livrés** : `export` et `repaired`.

| Section | Comment |
|---|---|
| Installer ffmpeg | **rejoué** : 1 vérification |
| Avec des images PNG | **rejoué** : 5 vérifications ; **exécuté** : les deux commandes, sur un export de 25 images |

### guide/vitesse.md

En plus, pour toute la page : **essais livrés** : `speed`, `rate` et `arrivals`.

| Section | Comment |
|---|---|
| Trouver ce qui ralentit | **rejoué** : 2 vérifications |
| Alléger | **lu** : conseils, d'après les mesures de `speed` |
| Ce qui ne coûte rien | **rejoué** : 1 vérification |

### guide/performance.md

Toute la page : **essais livrés** : `performance`, `show` et `repaired`.

| Section | Comment |
|---|---|
| Les pads | **rejoué** : 11 vérifications ; **gestes** : menu, macro, clavier |
| Les faders | **rejoué** : 1 vérification |
| Le fondu | **rejoué** : 2 vérifications |
| La roue et les témoins | **rejoué** : 3 vérifications ; **vu** : roue, cinq barres et **No Audio** |
| PANIC | **rejoué** : 2 vérifications |
| Avant de monter sur scène | **lu** : conseils |

### guide/prises.md

En plus, pour toute la page : **essais livrés** : `take`.

| Section | Comment |
|---|---|
| Enregistrer une prise | **rejoué** : 4 vérifications |

### guide/set-editor.md

Toute la page : **essais livrés** : `show` : fondus mesurés sur l'image.

| Section | Comment |
|---|---|
| Préparer un set | **rejoué** : 4 vérifications |
| Le jouer | **rejoué** : 27 vérifications |

### guide/sorties-mapping.md

Toute la page : **essais livrés** : `outputs`, `projection`, `rate` et `repaired` ; **non vérifié** : aucun projecteur : sorties en fenêtre, sur un seul écran.

| Section | Comment |
|---|---|
| Ouvrir une sortie | **rejoué** : 1 vérification |
| Redresser l'image | **rejoué** : 11 vérifications |
| Raccorder deux projecteurs | **rejoué** : 1 vérification |
| Projeter sur plusieurs surfaces | **rejoué** : 5 vérifications |
| Surveiller | **rejoué** : 2 vérifications |
| Envoyer l'image à un autre logiciel | **rejoué** : 3 vérifications ; **vu** : case grisée, message, témoins éteints |

### guide/volumes.md

Toute la page : **essais livrés** : `volumes`.

| Section | Comment |
|---|---|
| Partir d'un modèle | **rejoué** : 9 vérifications |
| Habiller un objet à la main | **rejoué** : 7 vérifications |
| Ouvrir une pièce derrière chaque face | **rejoué** : 2 vérifications |
| Préparer ton propre support | **essais livrés** : `volumes` : un fichier de l'utilisateur prend la place du support |

### guide/midi.md

En plus, pour toute la page : **non vérifié** : aucun contrôleur réel : appareils et messages simulés.

| Section | Comment |
|---|---|
| Brancher | **rejoué** : 1 vérification |
| Relier un bouton | **rejoué** : 2 vérifications |
| Ajuster une liaison | **rejoué** : 2 vérifications |
| Aller plus loin avec le panneau Liaisons | **rejoué** : 2 vérifications ; **vu** : panneau et cases |
| Dans le graphe | **rejoué** : 2 vérifications |

### guide/osc.md

En plus, pour toute la page : **essais livrés** : `controllers`, par le réseau local de l'ordinateur.

| Section | Comment |
|---|---|
| Recevoir | **rejoué** : 2 vérifications |
| Commander BBFx directement | **rejoué** : 6 vérifications |
| Envoyer | **rejoué** : 1 vérification |

### guide/manettes.md

En plus, pour toute la page : **non vérifié** : aucune manette réelle : manette simulée ; ni vibration, ni lumière, ni gyroscope.

| Section | Comment |
|---|---|
| Brancher | **rejoué** : 1 vérification |
| Jouer tout de suite | **rejoué** : 25 vérifications ; **comparé** : tableau relu contre les fichiers de `resources/mappings` |
| Relier une commande à une entrée | **rejoué** : 2 vérifications |
| Dans le graphe | **rejoué** : 2 vérifications |
| Allumer des nœuds avec un bouton | **rejoué** : 2 vérifications |

### guide/regie-lumiere.md

Toute la page : **rejoué** : le petit concert et des projets neufs, envoi vers un faux boîtier à 127.0.0.3.

| Section | Comment |
|---|---|
| La limite d'éclats | **exécuté** : 8 éclats demandés par seconde, 3,4 reçus ; deux groupes qui alternent : aucun frein |
| Jouer en Performance | **non vérifié** : le clic droit sur une vignette ou un pad : lu dans le code et couvert par l'essai `ui` |
| Avec plusieurs ordinateurs | **lu** : `SharedShow.cpp` ; couvert par l'essai de liaison, non rejoué ici |

### guide/dmx.md

Toute la page : **non vérifié** : aucun boîtier : canaux envoyés et reçus sur le même ordinateur ; **rejoué** : accord, noir, coupure, fermeture, réouverture, recherche et consoles, à 127.0.0.1 et 127.0.0.3.

| Section | Comment |
|---|---|
| Quand rien ne s'allume | **lu** : conseils de réseau : aucun vrai boîtier |
| Recevoir d'une console de lumière | **rejoué** : 3 vérifications |
| Envoyer un canal à la main | **rejoué** : 5 vérifications |
| Un mur de LED | **rejoué** : 1 vérification |
| Les projets d'avant | **rejoué** : 1 vérification |

### guide/panneaux-elidy.md

Toute la page : **comparé** : la notice publiée, V3.1 ; canaux relus un par un dans ce que reçoit le faux boîtier ; **non vérifié** : aucun panneau, aucune alimentation PSX9.


### guide/fiches-appareils.md

Toute la page : **rejoué** : GDTF, QLC+, Open Fixture Library, fiches de la page, installation MVR de dix appareils.


### guide/plusieurs-pc.md

Toute la page : **essais livrés** : `link`, `remote` et `clock` ; **non vérifié** : un seul ordinateur : les deux BBFx tournaient côte à côte.

| Section | Comment |
|---|---|
| Relier les ordinateurs | **rejoué** : 1 vérification |
| Commander BBFx depuis un autre programme | **rejoué** : 1 vérification |
| Suivre une horloge MIDI | **rejoué** : 2 vérifications |

### guide/assistant.md

| Section | Comment |
|---|---|
| L'assistant | **essais livrés** : `assistant` et `answers`, avec un faux programme et un faux service : rien ne sort du PC ; **exécuté** : 68 questions posées à Claude Code et 68 à Codex, réponses relues une par une |
| Ce qu'il te faut | **essais livrés** : `answers` : programme absent, non connecté, sans Internet (ANS-210, ANS-232) |
| Le mettre en route | **essais livrés** : `answers` : version, connexion et question d'essai (ANS-230) ; **non vérifié** : la connexion d'un vrai compte |
| Lui parler | **gestes** : `ui` : question tapée, lien suivi, avec de vraies touches et de vrais clics (U-370) ; **essais livrés** : `answers` : contexte joint, attente d'une seconde question, arrêt (ANS-011, 012, 020) |
| Revenir en arrière | **essais livrés** : `answers` : une réponse, une ligne d'historique ; les gestes de l'utilisateur restent (ANS-030 à 032) |
| Quand il demande ton accord | **essais livrés** : `assistant` : chaque carte du tableau, acceptée, refusée ou laissée passer (AST-144 à 149, AST-160 à 186) |
| Avec la lumière de scène | **essais livrés** : `tools` : chercher, poser, viser, adresses, motif, image, état et pupitre ; l'envoi, les boîtiers et la limite d'éclats hors de sa portée (LUM-700 à 799) |
| Ce qui sort de ton ordinateur | **essais livrés** : `answers` : outils du programme coupés, clés retirées de son environnement (ANS-201 à 204, ANS-212) |
| Les conversations | **essais livrés** : `answers` : reprise après une fermeture, renommer, épingler, enregistrer, supprimer (ANS-070 à 079) |
| Les limites | **essais livrés** : `answers` : durée, nombre d'outils, passage à l'autre programme (ANS-050, 051, 090, 091) |
| En concert | **essais livrés** : `answers` : panneau à côté de l'image (ANS-060) ; `rate` : même cadence pendant une réponse (CAD-040) |
| Aller plus loin | **comparé** : des liens |

### guide/assistant-cle.md

| Section | Comment |
|---|---|
| Le régler | **essais livrés** : `answers`, avec un faux service sur ce PC (ANS-300 à 315) ; **essais livrés** : `answers` : adresse, clé et modèle envoyés, adresse sans https refusée (ANS-302, 311) ; **non vérifié** : OpenAI, OpenRouter, LM Studio et Ollama : adresses lues dans leur documentation |
| Choisir un modèle | **essais livrés** : `answers` : un modèle sans outils ou sans image (ANS-307, 310) |
| Où va la clé | **essais livrés** : `answers` : jamais en clair sur le disque (ANS-314) |
| Ce que ça consomme | **essais livrés** : `answers` : jetons comptés, conversation redite (ANS-301, 303, 304) |

### guide/assistant-mcp.md

| Section | Comment |
|---|---|
| L'autoriser | **essais livrés** : `bridge` : un client MCP d'essai et un vrai BBFx ; **essais livrés** : `assistant` et `answers` : fermé d'office, configuration copiée (AST-001 à 003, ANS-121) ; **non vérifié** : le réglage de chaque programme d'IA |
| Ce qu'il peut faire | **essais livrés** : `bridge` : 45 outils, une carte acceptée et une refusée dans BBFx (BRG-004, BRG-113 à 118) |
| La sécurité | **essais livrés** : `bridge` : rien n'écoute sur le réseau, mauvaise clé refusée, fermeture (BRG-110 à 112, BRG-119) |

### guide/langue.md

Toute la page : **essais livrés** : `language`.

| Section | Comment |
|---|---|
| Ce qui change, et ce qui ne change pas | **essais livrés** : `language` : un projet enregistré en français, relu en anglais (LNG-050, 051) |
| Traduire BBFx dans une autre langue | **essais livrés** : `language` : un fichier ajouté apparaît, un texte absent reste en anglais (LNG-010 à 012) |

### guide/plugins.md

En plus, pour toute la page : **essais livrés** : `plugins`.

| Section | Comment |
|---|---|
| Gérer ses plugins | **rejoué** : 3 vérifications |
| Installer | **rejoué** : 1 vérification ; **exécuté** : un `.zip` installé, listé puis retiré par les options de lancement ; **non vérifié** : le Community Browser en ligne : vu sans connexion |
| Les droits d'un plugin | **essais livrés** : `safety` et `plugins` : accès refusés hors des droits demandés |
| En cas de souci | **rejoué** : 1 vérification ; **vu** : fenêtre ouverte |
| La palette | **rejoué** : 6 vérifications |

### guide/console.md

| Section | Comment |
|---|---|
| La console | **vu** : F2 l'ouvre |
| Les gestes | **rejoué** : 1 vérification |
| Premiers mots | **rejoué** : 4 vérifications |
| Fabriquer une scène | **rejoué** : 1 vérification ; **exécuté** : les exemples de la page, par `exemples.lua` |
| Lancer un script | **rejoué** : 1 vérification |

### reference/galerie.md

Toute la page : **comparé** : noms, familles, réglages et sections lus dans le code de chaque contenu ; **vu** : chaque show, scène et effet, sur les images du catalogue.


### reference/noeuds.md

Toute la page : **comparé** : noms et familles sortis du programme.


### reference/noeuds-scene.md

Toute la page : **comparé** : entrées, sorties, valeurs, plages et choix sortis du programme ; rôles relus dans le code.


### reference/noeuds-lumiere.md

Toute la page : **comparé** : entrées, sorties, valeurs, plages et choix sortis du programme ; rôles relus dans le code ; **essais livrés** : `fixture`, `layers`, `dmx` et `tape` : ce que fait chaque nœud, image et canaux.


### reference/noeuds-effets.md

Toute la page : **comparé** : entrées, sorties, valeurs, plages et choix sortis du programme ; rôles relus dans le code.


### reference/noeuds-image.md

Toute la page : **comparé** : entrées, sorties, valeurs, plages et choix sortis du programme ; rôles relus dans le code.


### reference/noeuds-couleurs.md

Toute la page : **comparé** : entrées, sorties, valeurs, plages et choix sortis du programme ; rôles relus dans le code.


### reference/noeuds-video.md

Toute la page : **comparé** : entrées, sorties, valeurs, plages et choix sortis du programme ; rôles relus dans le code.


### reference/noeuds-animation.md

Toute la page : **comparé** : entrées, sorties, valeurs, plages et choix sortis du programme ; rôles relus dans le code.


### reference/noeuds-environnement.md

Toute la page : **comparé** : entrées, sorties, valeurs, plages et choix sortis du programme ; rôles relus dans le code.


### reference/noeuds-audio.md

Toute la page : **comparé** : entrées, sorties, valeurs, plages et choix sortis du programme ; rôles relus dans le code.


### reference/noeuds-signal.md

Toute la page : **comparé** : entrées, sorties, valeurs, plages et choix sortis du programme ; rôles relus dans le code.


### reference/noeuds-calcul.md

Toute la page : **comparé** : entrées, sorties, valeurs, plages et choix sortis du programme ; rôles relus dans le code.


### reference/noeuds-logique.md

Toute la page : **comparé** : entrées, sorties, valeurs, plages et choix sortis du programme ; rôles relus dans le code.


### reference/noeuds-temps.md

Toute la page : **comparé** : entrées, sorties, valeurs, plages et choix sortis du programme ; rôles relus dans le code.


### reference/noeuds-entrees.md

Toute la page : **comparé** : entrées, sorties, valeurs, plages et choix sortis du programme ; rôles relus dans le code.


### reference/noeuds-envois.md

Toute la page : **comparé** : entrées, sorties, valeurs, plages et choix sortis du programme ; rôles relus dans le code ; **lu** : les envois Spout, NDI et de texture ne sont pas inclus : seul leur message a été vu.


### reference/noeuds-sorties.md

Toute la page : **comparé** : entrées, sorties, valeurs, plages et choix sortis du programme ; rôles relus dans le code.


### reference/presets.md

Toute la page : **comparé** : noms, réglages et catégories sortis du programme ; **vu** : chaque preset lancé, image relue une par une.


### reference/modeles.md

Toute la page : **comparé** : noms, descriptions et nœuds sortis du programme ; **vu** : chaque modèle ouvert, image relue une par une.


### reference/demos.md

Toute la page : **vu** : les dix exemples ouverts, images relues une par une.

| Section | Comment |
|---|---|
| demo_audio_reactive | **rejoué** : 3 vérifications |
| demo_particle_garden | **rejoué** : 7 vérifications |
| demo_studio_base | **rejoué** : 2 vérifications |
| demo_vj_full | **rejoué** : 2 vérifications |
| Les scripts de démonstration | **essais livrés** : `engine` et `demos` : les 22 démos lancées une par une, dix secondes chacune, aucun échec |

### reference/effets-image.md

Toute la page : **vu** : les 32 effets posés sur la même scène.


### reference/shaders.md

Toute la page : **vu** : chaque shader posé sur la même boule en pierre.


### reference/ressources.md

En plus, pour toute la page : **comparé** : listes sorties du programme et du dossier `resources`.

| Section | Comment |
|---|---|
| Les modèles de particules | **vu** : les 24 modèles, un par un ; détails comparés aux fichiers `.particle` |
| Les objets 3D | **vu** : chaque objet, un par un |
| Les matières | **vu** : toutes les matières posées une par une sur le même objet, les 11 ciels un par un ; mouvements et transparences comparés aux fichiers `.material` |

### reference/menus.md

Toute la page : **comparé** : chaque ligne de menu du code est dans la page ; **gestes** : chaque menu ouvert et photographié.


### reference/raccourcis.md

Toute la page : **comparé** : chaque touche du code est dans la page ; **essais livrés** : `shortcuts`.


### reference/reglages-fichiers.md

Toute la page : **vu** : fenêtre Settings.

| Section | Comment |
|---|---|
| Où sont mes fichiers | **rejoué** : dossiers de la page « Installer » |

### reference/format-projet.md

Toute la page : **exécuté** : le projet écrit à la main s'ouvre, par `exemples.lua`.

| Section | Comment |
|---|---|
| Un projet d'une version plus ancienne | **rejoué** : 4 vérifications ; **essais livrés** : `projects`, et `repaired` pour les dix anciens exemples |

### reference/format-fiche.md

Toute la page : **comparé** : clés, bornes, mots et messages relus un par un dans la lecture des fiches (`FixtureProfile.cpp`).

| Section | Comment |
|---|---|
| Une fiche complète | **exécuté** : les deux fiches de la page lues par le programme (`exemples.lua`) |
| Contrôler une fiche | **essais livrés** : `library` : chaque faute donne une phrase et sa place (LUM-222) |
| Les canaux | **essais livrés** : `library` : canaux fins, cellules, plages, alimentation commune (LUM-201, 221, 1040, 1043) |
| Quelle fiche est prise | **essais livrés** : `library` : la tienne, puis celle de BBFx si elle est abîmée (LUM-1051) |

### reference/osc.md

Toute la page : **pas à pas** : adresses reçues et envoyées sur le même ordinateur.


### reference/ligne-de-commande.md

Toute la page : **exécuté** : chaque option lancée, sauf `--build` et `--export-plugin` ; `--render` avec `--size`, `--fps`, `--seconds`, `--bars`, `--section` et `--loop`, durées mesurées.

| Section | Comment |
|---|---|
| Le raccourci bbfx-studio | **lu** : `bbfx-studio.ps1` ; il ne lance pas la copie d'essai |
| Le moteur seul | **exécuté** : `demo_geosphere`, avec le programme de l'archive |
| Les adresses bbfx:// | **exécuté** : `enable` jusqu'à la demande d'accord ; `run` jusqu'au nœud ajouté, après un vrai clic sur **Run** ; les autres lues dans le code |

### reference/dbg.md

Toute la page : **comparé** : les 515 noms sortis du programme, descriptions relues dans le code.


### reference/api-lua.md

Toute la page : **comparé** : les 375 noms sortis du programme, paramètres relus dans le code ; **lu** : `websocket`, `github` et les appels en ligne : jamais lancés.


### developpeurs/architecture.md

Toute la page : **lu** : sources de la version livrée.


### developpeurs/compiler.md

Toute la page : **lu** : aucune compilation n'a été lancée.


### developpeurs/essais.md

Toute la page : **exécuté** : l'essai donné en exemple et les suites livrées.

| Section | Comment |
|---|---|
| Les étapes | **comparé** : liste de `bbfx-tests.ps1` |

### developpeurs/ecrire-noeud.md

Toute la page : **lu** : sources de la version livrée.

| Section | Comment |
|---|---|
| Dans le Studio, en Lua | **exécuté** : par `exemples.lua` |

### developpeurs/ecrire-preset.md

Toute la page : **exécuté** : par `exemples.lua`.


### developpeurs/ecrire-shader.md

Toute la page : **exécuté** : l'exemple posé sur un objet ; `tex0` par les essais REL-240 à 254.


### developpeurs/ecrire-plugin.md

Toute la page : **exécuté** : l'exemple installé et allumé.

| Section | Comment |
|---|---|
| Vérifier et partager | **non vérifié** : la publication sur GitHub |

### developpeurs/securite.md

Toute la page : **essais livrés** : `safety`, `plugins` et `port`.


### developpeurs/documentation.md

Toute la page : **exécuté** : chaque outil, pour fabriquer cette version.


### annexes/depannage.md

Toute la page : **comparé** : chaque message cité existe dans le programme ; les remèdes sont ceux du guide.

| Section | Comment |
|---|---|
| L'image | **exécuté** : la matière d'un plugin privée de son image : objet jaune et noir, puis réparé par `Examples/Rockwall` |
| La lumière de scène | **exécuté** : pannes provoquées et mesurées : intensité à 0, rendu d'avant, matière sans lumière, vitesse des moteurs, stroboscope, modèle inconnu, plus de 500 appareils |

### annexes/glossaire.md

Toute la page : **lu** ; **comparé** : les mots de la lumière, avec ceux du programme.


### annexes/index.md

Toute la page : **comparé** : chaque lien mène à une page et à une partie qui existent.


<!-- fin du registre -->

## Ce qui n'a pas été vérifié pour de vrai

- **Les manettes** : essayées avec une manette simulée. Ni vibration, ni gyroscope, ni lumière.
- **Un contrôleur MIDI, une horloge MIDI et un boîtier Art-Net** : messages simulés, et canaux envoyés d'un programme à lui-même.
- **Un projecteur** : les sorties ont été ouvertes en fenêtre. Leur reprise par un autre logiciel n'a pas été essayée.
- **Un micro** : le son a été fabriqué.
- **Deux ordinateurs** : la synchronisation a été essayée par les essais livrés, entre deux BBFx du même ordinateur.
- **En ligne** : le Community Browser et la publication sur GitHub ont été vus sans connexion.
- **La compilation, l'installateur et Linux** : décrits d'après les fichiers du projet.
- **L'association des fichiers avec Windows** : elle aurait changé les réglages du poste.

## Choix faits en écrivant

- La documentation te tutoie, et garde en anglais les mots de l'écran.
- Les presets qui ont besoin d'un objet sont montrés sur une tête d'ogre éclairée, et les shaders sur une boule en pierre.
- Les images des shows, des scènes et des effets viennent du catalogue de `docs/catalogue`.
- Le dossier d'export est masqué sur la capture de la fenêtre d'export.
