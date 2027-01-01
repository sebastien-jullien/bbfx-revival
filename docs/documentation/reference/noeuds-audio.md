# Nœuds : le son

Catégorie **Son** du menu **Créer un nœud**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [Analyse du son](#analyse-du-son-audioanalyzernode), [Bandes de fréquences](#bandes-de-fréquences-bandsplitnode), [Détecteur de battements](#détecteur-de-battements-beatdetectornode), [Entrée du son](#entrée-du-son-audiocapturenode), [Musique](#musique-musicnode).

## Analyse du son (AudioAnalyzerNode)

Mesure le son : niveau général et huit bandes de fréquences. Un AudioCaptureNode est ajouté d'office s'il n'y en a pas.

> **Astuce.** Les huit bandes vont du grave à l'aigu, comme l'oreille les sépare. `band_1` suit la grosse caisse, `band_3` et `band_4` les voix, `band_6` les cymbales.

### Entrées du nœud Analyse du son

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Son | `audio` | relié tout seul à un AudioCaptureNode | lien | Lien vers le son : l'entrée reçoit celui à mesurer ; la sortie le donne à un BeatDetectorNode ou à un SpectrogramTextureNode. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Analyse du son

| Sortie | Nom technique | Rôle |
|---|---|---|
| Son | `audio` | Lien vers le son : l'entrée reçoit celui à mesurer ; la sortie le donne à un BeatDetectorNode ou à un SpectrogramTextureNode. |
| Bande 0 | `band_0` | Niveau de 20 à 60 Hz, de 0 à 1. |
| Bande 1 | `band_1` | Niveau de 60 à 150 Hz, de 0 à 1. |
| Bande 2 | `band_2` | Niveau de 150 à 400 Hz, de 0 à 1. |
| Bande 3 | `band_3` | Niveau de 400 à 1 000 Hz, de 0 à 1. |
| Bande 4 | `band_4` | Niveau de 1 000 à 2 400 Hz, de 0 à 1. |
| Bande 5 | `band_5` | Niveau de 2 400 à 6 000 Hz, de 0 à 1. |
| Bande 6 | `band_6` | Niveau de 6 000 à 12 000 Hz, de 0 à 1. |
| Bande 7 | `band_7` | Niveau de 12 000 à 22 050 Hz, de 0 à 1. |
| Crête | `peak` | Niveau le plus fort, de 0 à 1. |
| Niveau moyen | `rms` | Niveau moyen, de 0 à 1. |

## Bandes de fréquences (BandSplitNode)

Résume les huit bandes de l'analyseur en trois niveaux adoucis : graves, médiums, aigus. L'analyseur est ajouté et branché d'office.

### Entrées du nœud Bandes de fréquences

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Bande 0 | `band_0` | reliée d'office à l'analyse du son | libre | Bande 0 de l'analyseur. |
| Bande 1 | `band_1` | reliée d'office à l'analyse du son | libre | Bande 1 de l'analyseur. |
| Bande 2 | `band_2` | reliée d'office à l'analyse du son | libre | Bande 2 de l'analyseur. |
| Bande 3 | `band_3` | reliée d'office à l'analyse du son | libre | Bande 3 de l'analyseur. |
| Bande 4 | `band_4` | reliée d'office à l'analyse du son | libre | Bande 4 de l'analyseur. |
| Bande 5 | `band_5` | reliée d'office à l'analyse du son | libre | Bande 5 de l'analyseur. |
| Bande 6 | `band_6` | reliée d'office à l'analyse du son | libre | Bande 6 de l'analyseur. |
| Bande 7 | `band_7` | reliée d'office à l'analyse du son | libre | Bande 7 de l'analyseur. |
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Objet | `entity` | aucun lien | lien | Sans effet sur ce nœud : laisse-la libre. |
| Lissage | `smoothing` | `0.3` | `0` à `1` | Adoucissement, de 0 (immédiat) à 0,99 (très lent). |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Bandes de fréquences

| Sortie | Nom technique | Rôle |
|---|---|---|
| Aigus | `high` | Moyenne des bandes 6 et 7, au-delà de 6 000 Hz : cymbales et souffle. |
| Graves | `low` | Moyenne des bandes 0 à 2, de 20 à 400 Hz : grosse caisse et basse. |
| Médiums | `mid` | Moyenne des bandes 3 à 5, de 400 à 6 000 Hz : voix et instruments. |

## Détecteur de battements (BeatDetectorNode)

Repère les battements dans le son et mesure le tempo. Un analyseur et une capture sont ajoutés d'office.

### Entrées du nœud Détecteur de battements

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Son | `audio` | relié tout seul à un AudioAnalyzerNode | lien | Lien vers un AudioAnalyzerNode. |
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Sensibilité | `sensitivity` | `0.5` | `0` à `1` | De 0 à 1. Bas : seuls les coups francs comptent. Haut : les coups légers aussi. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Détecteur de battements

| Sortie | Nom technique | Rôle |
|---|---|---|
| Battement | `beat` | Vaut 1 sur l'image d'un battement. |
| Tempo (BPM) | `bpm` | Tempo mesuré, entre 40 et 300. Reste à 0 tant que deux temps n'ont pas été trouvés. |

## Entrée du son (AudioCaptureNode)

Écoute l'entrée son choisie dans le système, ou le morceau du projet, et la donne aux autres nœuds audio.

### Entrées du nœud Entrée du son

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Entrée du son

| Sortie | Nom technique | Rôle |
|---|---|---|
| Son | `audio` | Le son, à relier à l'entrée `audio` d'un autre nœud. |
| Son reçu | `samples_ready` | Vaut 1 quand du son vient d'arriver. |

### Réglages du nœud Entrée du son

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Source | `source` | choix : Micro (`microphone`), Musique (`music`) | Micro | microphone (ce que l'ordinateur entend) ou music (le morceau du projet, tel qu'il joue). |

## Musique (MusicNode)

Le morceau du projet, en nombres : ses coups, ses niveaux, ses sections. Quand aucun morceau ne joue, les coups et les niveaux viennent du micro, s'il est ouvert. Voir [relier la musique au graphe](../guide/musique.md#relier-la-musique-au-graphe).

> **Astuce.** Relie `kick` à un MapperNode, puis à une taille ou à une lumière.

### Entrées du nœud Musique

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Boucle | `loop` | `0` | `0` à `1` | Le passage à 1 allume la boucle de la Timeline, le passage à 0 l'éteint. |
| Lecture | `play` | `1` | `0` à `2` | Le passage à 1 lance la lecture, le passage à 0 la met en pause. |
| Aller à | `seek` | `0` | `0` à `1` | Quand cette valeur change, la lecture va à ce battement. |
| Volume | `volume` | `1` | `0` à `2` | Volume du morceau, appliqué quand la valeur change. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Musique

| Sortie | Nom technique | Rôle |
|---|---|---|
| Énergie | `energy` | À quel point le morceau est plein à cet instant, de 0 à 1. |
| Charley | `hat` | Saute à chaque charleston, puis retombe. |
| Aigus | `high` | Niveau des aigus, de 0 à 1. |
| Kick | `kick` | Saute à chaque grosse caisse, puis retombe. |
| Graves | `low` | Niveau des graves, de 0 à 1. |
| Médiums | `mid` | Niveau des médiums, de 0 à 1. |
| En lecture | `playing` | Vaut 1 quand le morceau s'entend. |
| Position | `position` | Position dans le morceau, en secondes. |
| Section | `section` | Numéro de la section en cours, à partir de 1. 0 = hors de toute section. |
| Avancée de la section | `section_progress` | Avancement dans cette section, de 0 à 1. |
| Snare | `snare` | Saute à chaque caisse claire, puis retombe. |

### Réglages du nœud Musique

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Morceau | `track` | texte | *(lecture seule)* | Le morceau chargé. |
| Retombée du kick | `kick_fall` | nombre de `0.02` à `2` | `0.18` | Durée de la retombée de `kick`, en secondes. |
| Retombée du snare | `snare_fall` | nombre de `0.02` à `2` | `0.16` | Durée de la retombée de `snare`, en secondes. |
| Retombée du charley | `hat_fall` | nombre de `0.02` à `2` | `0.06` | Durée de la retombée de `hat`, en secondes. |
