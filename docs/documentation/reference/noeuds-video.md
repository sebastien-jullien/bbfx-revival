# Nœuds : la vidéo

Catégorie **Video** du menu **Create Node**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [TheoraClipNode](#theoraclipnode), [VideoCrossfadeNode](#videocrossfadenode), [VideoLibraryNode](#videolibrarynode), [VideoSlicerNode](#videoslicernode).

## TheoraClipNode

Lit une vidéo (.ogv ou .ogg) et en fait une matière. Voir [la vidéo](../guide/video.md).

> **Astuce.** Relie-le à `material_source` d'un objet, d'un texte, d'un essaim ou d'un FullscreenOverlayNode (plein écran).

### Entrées de TheoraClipNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `beats` | `0` | `0` à `64` | La vidéo dure ce nombre de battements, quel que soit le tempo. 0 = sa propre durée. |
| `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| `jump` | `0` | `0` à `1` | Chaque montée saute à l'endroit donné par `jump_to`. |
| `jump_to` | `0` | `0` à `1` | Endroit dans la vidéo, de son début (0) à sa fin (1). |
| `key_color.b` | `0` | `0` à `1` | Bleu de la couleur à enlever, de 0 à 1. |
| `key_color.g` | `1` | `0` à `1` | Vert de la couleur à enlever, de 0 à 1. |
| `key_color.r` | `0` | `0` à `1` | Rouge de la couleur à enlever, de 0 à 1. |
| `key_reach` | `0.25` | `0` à `1` | Étendue de ce qui est enlevé. |
| `key_soft` | `0.1` | `0` à `0.5` | Douceur des bords. |
| `loop` | `1` | `0` à `2` | 1 = recommence à la fin. |
| `play` | `1` | `0` à `2` | 1 = lecture, 0 = pause. |
| `repeat` | `0` | `0` à `1` | À 0,5 ou plus, le même morceau de vidéo se répète. |
| `repeat_beats` | `0.5` | `0.0625` à `8` | Durée de ce morceau, en battements. |
| `reverse` | `0` | `0` à `1` | 1 = lecture à l'envers, depuis l'image affichée. |
| `screen_lines` | `120` | `16` à `1080` | Nombre de lignes de cet écran. |
| `screen_strength` | `1` | `0` à `1` | Force de cet effet. |
| `speed` | `1` | `0` à `2` | Vitesse : 1 = normale, 2 = double. |
| `time_control` | `0` | `0` à `1` | À chaque changement, la vidéo saute à cette position, en secondes. 0 = le début. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de TheoraClipNode

| Sortie | Rôle |
|---|---|
| `brightness` | Clarté moyenne de l'image, de 0 à 1. |
| `color.b` | Bleu moyen de l'image, de 0 à 1. |
| `color.g` | Vert moyen de l'image, de 0 à 1. |
| `color.r` | Rouge moyen de l'image, de 0 à 1. À relier à une lampe. |
| `frame_ready` | Vaut 1 quand une nouvelle image vient d'être affichée. |
| `material_ready` | Vaut 1 quand la matière est prête. |
| `playing` | Vaut 1 pendant la lecture. |

### Réglages de TheoraClipNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `material_out` | Material (out) | texte | *(lecture seule)* | Nom de la matière produite, affiché pour information. MaterialBridgeNode la lit tout seul. |
| `texture_out` | Texture (out) | texte | *(lecture seule)* | Nom de la texture produite, affiché pour information. MaterialBridgeNode la lit tout seul. |
| `filename` | Video file | texte | `resources/video/bombe_reverse.ogg` | Fichier vidéo à lire. Une vidéo d'un autre format se convertit en la déposant sur la fenêtre. |
| `beats` | Length in beats | nombre de `0` à `64` | `0` | La vidéo dure ce nombre de battements, quel que soit le tempo. 0 = sa propre durée. |
| `quantize` | Gestures wait for | choix : `none`, `1/4`, `1/2`, `1`, `2`, `4`, `8` | `1` | `jump`, `repeat` et `reverse` attendent ce moment : 1 = le prochain battement, 1/2 = le demi-battement, 4 = la mesure. none = tout de suite. |
| `jump_to` | Jump to | nombre de `0` à `1` | `0` | Endroit dans la vidéo, de son début (0) à sa fin (1). |
| `repeat_beats` | Repeat length | nombre de `0.0625` à `8` | `0.5` | Durée de ce morceau, en battements. |
| `key` | Make transparent | choix : `none`, `color`, `dark`, `light` | `none` | Rend transparent : color (une couleur), dark (les parties sombres) ou light (les parties claires). |
| `key_color` | Color to remove | couleur | `0 1 0 1` | Couleur à enlever. |
| `key_reach` | Reach | nombre de `0` à `1` | `0.25` | Étendue de ce qui est enlevé. |
| `key_soft` | Softness | nombre de `0` à `0.5` | `0.1` | Douceur des bords. |
| `screen` | Screen | choix : `none`, `tube`, `diodes` | `none` | Imite un écran : tube (vieille télévision) ou diodes (mur de lumières). |
| `screen_lines` | Screen lines | nombre de `16` à `1080` | `120` | Nombre de lignes de cet écran. |
| `screen_strength` | Screen strength | nombre de `0` à `1` | `1` | Force de cet effet. |
| `reverse_filename` | Reverse file | texte | (vide) | Facultatif : la même vidéo, images dans l'ordre inverse. Avec elle, la lecture à l'envers est plus légère. |

## VideoCrossfadeNode

Passe en fondu d'une vidéo à une autre. Avec une seule vidéo reliée, elle sert des deux côtés.

### Entrées de VideoCrossfadeNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `auto_crossfade_bpm` | `0` | `0` à `1` | Aller-retour automatique tous les N battements ; 0 = à la main. |
| `beta` | `0` | `0` à `1` | Dosage : 0 = A, 1 = B. |
| `clip_a` | aucun lien | lien | Lien vers la vidéo A (un TheoraClipNode). |
| `clip_b` | aucun lien | lien | Lien vers la vidéo B. |
| `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de VideoCrossfadeNode

| Sortie | Rôle |
|---|---|
| `material_ready` | Vaut 1 quand la matière est prête. |

### Réglages de VideoCrossfadeNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `material_out` | Material (out) | texte | *(lecture seule)* | Nom de la matière produite, affiché pour information. MaterialBridgeNode la lit tout seul. |
| `texture_out` | Texture (out) | texte | *(lecture seule)* | Nom de la texture produite, affiché pour information. MaterialBridgeNode la lit tout seul. |

## VideoLibraryNode

Une liste de vidéos dont on change en direct.

### Entrées de VideoLibraryNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| `goto_index` | `-1` | `-1` à `2` | Va à ce numéro de vidéo ; -1 = sans effet. |
| `index` | `0` | `0` à `1` | Numéro de la vidéo choisie, à partir de 0. |
| `next` | `0` | `0` à `1` | Le passage de 0 à 1 lance la vidéo suivante. |
| `pause` | `0` | `0` à `1` | Le passage de 0 à 1 met en pause. |
| `play` | `0` | `0` à `1` | Le passage de 0 à 1 lance la lecture. |
| `prev` | `0` | `0` à `1` | Le passage de 0 à 1 lance la vidéo précédente. |
| `seek` | `-1` | `-1` à `2` | Va à cette position, en secondes ; -1 = sans effet. |
| `stop` | `0` | `0` à `1` | Le passage de 0 à 1 arrête et revient au début. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de VideoLibraryNode

| Sortie | Rôle |
|---|---|
| `current_index` | Numéro de la vidéo en cours. |
| `duration` | Durée de la vidéo, en secondes. |
| `is_playing` | Vaut 1 pendant la lecture. |
| `material_ready` | Vaut 1 quand la matière est prête. |
| `progress` | Avancement, de 0 à 1. |
| `time` | Position, en secondes. |

### Réglages de VideoLibraryNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `clips` | Clips (CSV) | texte | (vide) | Fichiers vidéo, séparés par des points-virgules. |
| `play_mode` | Play Mode | choix : `loop`, `once`, `ping_pong` | `loop` | À la fin d'une vidéo : loop (recommence), once (s'arrête) ou ping_pong (repart à l'envers, puis à l'endroit). |
| `bpm_sync` | BPM Sync | case | décoché | Passe à la vidéo suivante tous les deux battements. |
| `current_name` | Current | texte | (vide) | Nom de la vidéo en cours. |
| `material_out` | Material (out) | texte | *(lecture seule)* | Nom de la matière produite, affiché pour information. MaterialBridgeNode la lit tout seul. |
| `texture_out` | Texture (out) | texte | *(lecture seule)* | Nom de la texture produite, affiché pour information. MaterialBridgeNode la lit tout seul. |

## VideoSlicerNode

Ne joue qu'un morceau d'une vidéo, ou suit une position donnée par une manette ou un curseur (scratch).

### Entrées de VideoSlicerNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `clip` | aucun lien | lien | Lien vers le TheoraClipNode à découper. |
| `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| `playhead` | `-1` | `-1` à `2` | Position dans le morceau, de 0 (début) à 1 (fin). Ne compte que si cette entrée est reliée. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de VideoSlicerNode

| Sortie | Rôle |
|---|---|
| `material_ready` | Vaut 1 quand la matière est prête. |
| `playhead_normalized` | Position courante dans le morceau, de 0 à 1. |

### Réglages de VideoSlicerNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `in_point` | In Point | nombre de `0` à `1` | `0` | Début du morceau, de 0 à 1. |
| `out_point` | Out Point | nombre de `0` à `1` | `1` | Fin du morceau, de 0 à 1. |
| `auto_play` | Auto Play | case | coché | Avance tout seul quand `playhead` n'est pas relié. |
| `playback_speed` | Playback Speed | nombre de `-4` à `4` | `1` | Vitesse : 1 = normale, négative = à l'envers. |
| `material_out` | Material (out) | texte | *(lecture seule)* | Nom de la matière produite, affiché pour information. MaterialBridgeNode la lit tout seul. |
| `texture_out` | Texture (out) | texte | *(lecture seule)* | Nom de la texture produite, affiché pour information. MaterialBridgeNode la lit tout seul. |
