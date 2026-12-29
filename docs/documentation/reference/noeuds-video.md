# Nœuds : la vidéo

Catégorie **Vidéo** du menu **Créer un nœud**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [Découpe de vidéo](#découpe-de-vidéo-videoslicernode), [Fondu entre vidéos](#fondu-entre-vidéos-videocrossfadenode), [Vidéo](#vidéo-theoraclipnode), [Vidéothèque](#vidéothèque-videolibrarynode).

## Découpe de vidéo (VideoSlicerNode)

Ne joue qu'un morceau d'une vidéo, ou suit une position donnée par une manette ou un curseur (scratch).

### Entrées du nœud Découpe de vidéo

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Vidéo | `clip` | aucun lien | lien | Lien vers le TheoraClipNode à découper. |
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Position (s) | `playhead` | `-1` | `-1` à `2` | Position dans le morceau, de 0 (début) à 1 (fin). Ne compte que si cette entrée est reliée. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Découpe de vidéo

| Sortie | Nom technique | Rôle |
|---|---|---|
| Matière prête | `material_ready` | Vaut 1 quand la matière est prête. |
| Position (0 à 1) | `playhead_normalized` | Position courante dans le morceau, de 0 à 1. |

### Réglages du nœud Découpe de vidéo

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Début | `in_point` | nombre de `0` à `1` | `0` | Début du morceau, de 0 à 1. |
| Fin | `out_point` | nombre de `0` à `1` | `1` | Fin du morceau, de 0 à 1. |
| Lecture automatique | `auto_play` | case | coché | Avance tout seul quand `playhead` n'est pas relié. |
| Vitesse de lecture | `playback_speed` | nombre de `-4` à `4` | `1` | Vitesse : 1 = normale, négative = à l'envers. |
| Matière produite | `material_out` | texte | *(lecture seule)* | Nom de la matière produite, affiché pour information. MaterialBridgeNode la lit tout seul. |
| Texture produite | `texture_out` | texte | *(lecture seule)* | Nom de la texture produite, affiché pour information. MaterialBridgeNode la lit tout seul. |

## Fondu entre vidéos (VideoCrossfadeNode)

Passe en fondu d'une vidéo à une autre. Avec une seule vidéo reliée, elle sert des deux côtés.

### Entrées du nœud Fondu entre vidéos

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Fondu au tempo | `auto_crossfade_bpm` | `0` | `0` à `1` | Aller-retour automatique tous les N battements ; 0 = à la main. |
| Dosage | `beta` | `0` | `0` à `1` | Dosage : 0 = A, 1 = B. |
| Vidéo A | `clip_a` | aucun lien | lien | Lien vers la vidéo A (un TheoraClipNode). |
| Vidéo B | `clip_b` | aucun lien | lien | Lien vers la vidéo B. |
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Fondu entre vidéos

| Sortie | Nom technique | Rôle |
|---|---|---|
| Matière prête | `material_ready` | Vaut 1 quand la matière est prête. |

### Réglages du nœud Fondu entre vidéos

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Matière produite | `material_out` | texte | *(lecture seule)* | Nom de la matière produite, affiché pour information. MaterialBridgeNode la lit tout seul. |
| Texture produite | `texture_out` | texte | *(lecture seule)* | Nom de la texture produite, affiché pour information. MaterialBridgeNode la lit tout seul. |

## Vidéo (TheoraClipNode)

Lit une vidéo (.ogv ou .ogg) et en fait une matière. Voir [la vidéo](../guide/video.md).

> **Astuce.** Relie-le à `material_source` d'un objet, d'un texte, d'un essaim ou d'un FullscreenOverlayNode (plein écran).

### Entrées du nœud Vidéo

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Battements | `beats` | `0` | `0` à `64` | La vidéo dure ce nombre de battements, quel que soit le tempo. 0 = sa propre durée. |
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Sauter | `jump` | `0` | `0` à `1` | Chaque montée saute à l'endroit donné par `jump_to`. |
| Saut jusqu'à | `jump_to` | `0` | `0` à `1` | Endroit dans la vidéo, de son début (0) à sa fin (1). |
| Couleur à retirer : bleu | `key_color.b` | `0` | `0` à `1` | Bleu de la couleur à enlever, de 0 à 1. |
| Couleur à retirer : vert | `key_color.g` | `1` | `0` à `1` | Vert de la couleur à enlever, de 0 à 1. |
| Couleur à retirer : rouge | `key_color.r` | `0` | `0` à `1` | Rouge de la couleur à enlever, de 0 à 1. |
| Portée du retrait | `key_reach` | `0.25` | `0` à `1` | Étendue de ce qui est enlevé. |
| Douceur du retrait | `key_soft` | `0.1` | `0` à `0.5` | Douceur des bords. |
| Boucle | `loop` | `1` | `0` à `2` | 1 = recommence à la fin. |
| Lecture | `play` | `1` | `0` à `2` | 1 = lecture, 0 = pause. |
| Répéter | `repeat` | `0` | `0` à `1` | À 0,5 ou plus, le même morceau de vidéo se répète. |
| Durée répétée | `repeat_beats` | `0.5` | `0.0625` à `8` | Durée de ce morceau, en battements. |
| Marche arrière | `reverse` | `0` | `0` à `1` | 1 = lecture à l'envers, depuis l'image affichée. |
| Lignes de l'écran | `screen_lines` | `120` | `16` à `1080` | Nombre de lignes de cet écran. |
| Force de l'écran | `screen_strength` | `1` | `0` à `1` | Force de cet effet. |
| Vitesse | `speed` | `1` | `0` à `2` | Vitesse : 1 = normale, 2 = double. |
| Temps conduit | `time_control` | `0` | `0` à `1` | À chaque changement, la vidéo saute à cette position, en secondes. 0 = le début. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Vidéo

| Sortie | Nom technique | Rôle |
|---|---|---|
| Luminosité | `brightness` | Clarté moyenne de l'image, de 0 à 1. |
| Couleur : bleu | `color.b` | Bleu moyen de l'image, de 0 à 1. |
| Couleur : vert | `color.g` | Vert moyen de l'image, de 0 à 1. |
| Couleur : rouge | `color.r` | Rouge moyen de l'image, de 0 à 1. À relier à une lampe. |
| Image prête | `frame_ready` | Vaut 1 quand une nouvelle image vient d'être affichée. |
| Matière prête | `material_ready` | Vaut 1 quand la matière est prête. |
| En lecture | `playing` | Vaut 1 pendant la lecture. |

### Réglages du nœud Vidéo

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Matière produite | `material_out` | texte | *(lecture seule)* | Nom de la matière produite, affiché pour information. MaterialBridgeNode la lit tout seul. |
| Texture produite | `texture_out` | texte | *(lecture seule)* | Nom de la texture produite, affiché pour information. MaterialBridgeNode la lit tout seul. |
| Fichier | `filename` | texte | `resources/video/bombe_reverse.ogg` | Fichier vidéo à lire. Une vidéo d'un autre format se convertit en la déposant sur la fenêtre. |
| Battements | `beats` | nombre de `0` à `64` | `0` | La vidéo dure ce nombre de battements, quel que soit le tempo. 0 = sa propre durée. |
| Calage | `quantize` | choix : Rien (`none`), `1/4`, `1/2`, `1`, `2`, `4`, `8` | 1 | `jump`, `repeat` et `reverse` attendent ce moment : 1 = le prochain battement, 1/2 = le demi-battement, 4 = la mesure. none = tout de suite. |
| Saut jusqu'à | `jump_to` | nombre de `0` à `1` | `0` | Endroit dans la vidéo, de son début (0) à sa fin (1). |
| Durée répétée | `repeat_beats` | nombre de `0.0625` à `8` | `0.5` | Durée de ce morceau, en battements. |
| Retirer | `key` | choix : Rien (`none`), Une couleur (`color`), Le sombre (`dark`), Le clair (`light`) | Rien | Rend transparent : color (une couleur), dark (les parties sombres) ou light (les parties claires). |
| Couleur à retirer | `key_color` | couleur | `0 1 0 1` | Couleur à enlever. |
| Portée du retrait | `key_reach` | nombre de `0` à `1` | `0.25` | Étendue de ce qui est enlevé. |
| Douceur du retrait | `key_soft` | nombre de `0` à `0.5` | `0.1` | Douceur des bords. |
| Écran | `screen` | choix : Rien (`none`), Tube cathodique (`tube`), Mur de LED (`diodes`) | Rien | Imite un écran : tube (vieille télévision) ou diodes (mur de lumières). |
| Lignes de l'écran | `screen_lines` | nombre de `16` à `1080` | `120` | Nombre de lignes de cet écran. |
| Force de l'écran | `screen_strength` | nombre de `0` à `1` | `1` | Force de cet effet. |
| Fichier à l'envers | `reverse_filename` | texte | (vide) | Facultatif : la même vidéo, images dans l'ordre inverse. Avec elle, la lecture à l'envers est plus légère. |

## Vidéothèque (VideoLibraryNode)

Une liste de vidéos dont on change en direct.

### Entrées du nœud Vidéothèque

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Aller au numéro | `goto_index` | `-1` | `-1` à `2` | Va à ce numéro de vidéo ; -1 = sans effet. |
| Numéro | `index` | `0` | `0` à `1` | Numéro de la vidéo choisie, à partir de 0. |
| Suivant | `next` | `0` | `0` à `1` | Le passage de 0 à 1 lance la vidéo suivante. |
| Pause | `pause` | `0` | `0` à `1` | Le passage de 0 à 1 met en pause. |
| Lecture | `play` | `0` | `0` à `1` | Le passage de 0 à 1 lance la lecture. |
| Précédent | `prev` | `0` | `0` à `1` | Le passage de 0 à 1 lance la vidéo précédente. |
| Aller à | `seek` | `-1` | `-1` à `2` | Va à cette position, en secondes ; -1 = sans effet. |
| Arrêt | `stop` | `0` | `0` à `1` | Le passage de 0 à 1 arrête et revient au début. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Vidéothèque

| Sortie | Nom technique | Rôle |
|---|---|---|
| Numéro en cours | `current_index` | Numéro de la vidéo en cours. |
| Durée | `duration` | Durée de la vidéo, en secondes. |
| En lecture | `is_playing` | Vaut 1 pendant la lecture. |
| Matière prête | `material_ready` | Vaut 1 quand la matière est prête. |
| Avancée | `progress` | Avancement, de 0 à 1. |
| Temps | `time` | Position, en secondes. |

### Réglages du nœud Vidéothèque

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Vidéos | `clips` | texte | (vide) | Fichiers vidéo, séparés par des points-virgules. |
| Mode de lecture | `play_mode` | choix : Boucle (`loop`), Une fois (`once`), Aller-retour (`ping_pong`) | Boucle | À la fin d'une vidéo : loop (recommence), once (s'arrête) ou ping_pong (repart à l'envers, puis à l'endroit). |
| Calée sur le tempo | `bpm_sync` | case | décoché | Passe à la vidéo suivante tous les deux battements. |
| Vidéo en cours | `current_name` | texte | (vide) | Nom de la vidéo en cours. |
| Matière produite | `material_out` | texte | *(lecture seule)* | Nom de la matière produite, affiché pour information. MaterialBridgeNode la lit tout seul. |
| Texture produite | `texture_out` | texte | *(lecture seule)* | Nom de la texture produite, affiché pour information. MaterialBridgeNode la lit tout seul. |
