# Nœuds : le son

Catégorie **Audio** du menu **Create Node**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [AudioAnalyzerNode](#audioanalyzernode), [AudioCaptureNode](#audiocapturenode), [BandSplitNode](#bandsplitnode), [BeatDetectorNode](#beatdetectornode), [MusicNode](#musicnode).

## AudioAnalyzerNode

Mesure le son : niveau général et huit bandes de fréquences. Un AudioCaptureNode est ajouté d'office s'il n'y en a pas.

> **Astuce.** Les huit bandes vont du grave à l'aigu, comme l'oreille les sépare. `band_1` suit la grosse caisse, `band_3` et `band_4` les voix, `band_6` les cymbales.

### Entrées de AudioAnalyzerNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `audio` | aucun lien | lien | Lien vers le son à mesurer. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de AudioAnalyzerNode

| Sortie | Rôle |
|---|---|
| `audio` | Lien vers le son à mesurer. |
| `band_0` | Niveau de 20 à 60 Hz, de 0 à 1. |
| `band_1` | Niveau de 60 à 150 Hz, de 0 à 1. |
| `band_2` | Niveau de 150 à 400 Hz, de 0 à 1. |
| `band_3` | Niveau de 400 à 1 000 Hz, de 0 à 1. |
| `band_4` | Niveau de 1 000 à 2 400 Hz, de 0 à 1. |
| `band_5` | Niveau de 2 400 à 6 000 Hz, de 0 à 1. |
| `band_6` | Niveau de 6 000 à 12 000 Hz, de 0 à 1. |
| `band_7` | Niveau de 12 000 à 22 050 Hz, de 0 à 1. |
| `peak` | Niveau le plus fort, de 0 à 1. |
| `rms` | Niveau moyen, de 0 à 1. |

## AudioCaptureNode

Écoute l'entrée son choisie dans le système, ou le morceau du projet, et la donne aux autres nœuds audio.

### Entrées de AudioCaptureNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de AudioCaptureNode

| Sortie | Rôle |
|---|---|
| `audio` | Le son, à relier à l'entrée `audio` d'un autre nœud. |
| `samples_ready` | Vaut 1 quand du son vient d'arriver. |

### Réglages de AudioCaptureNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `source` | source | choix : `microphone`, `music` | `microphone` | microphone (ce que l'ordinateur entend) ou music (le morceau du projet, tel qu'il joue). |

## BandSplitNode

Résume les huit bandes de l'analyseur en trois niveaux adoucis : graves, médiums, aigus. L'analyseur est ajouté et branché d'office.

### Entrées de BandSplitNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `band_0` | reliée d'office à l'analyseur | libre | Bande 0 de l'analyseur. |
| `band_1` | reliée d'office à l'analyseur | libre | Bande 1 de l'analyseur. |
| `band_2` | reliée d'office à l'analyseur | libre | Bande 2 de l'analyseur. |
| `band_3` | reliée d'office à l'analyseur | libre | Bande 3 de l'analyseur. |
| `band_4` | reliée d'office à l'analyseur | libre | Bande 4 de l'analyseur. |
| `band_5` | reliée d'office à l'analyseur | libre | Bande 5 de l'analyseur. |
| `band_6` | reliée d'office à l'analyseur | libre | Bande 6 de l'analyseur. |
| `band_7` | reliée d'office à l'analyseur | libre | Bande 7 de l'analyseur. |
| `entity` | aucun lien | lien | Sans effet sur ce nœud : laisse-la libre. |
| `smoothing` | `0.3` | `0` à `1` | Adoucissement, de 0 (immédiat) à 0,99 (très lent). |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de BandSplitNode

| Sortie | Rôle |
|---|---|
| `high` | Moyenne des bandes 6 et 7, au-delà de 6 000 Hz : cymbales et souffle. |
| `low` | Moyenne des bandes 0 à 2, de 20 à 400 Hz : grosse caisse et basse. |
| `mid` | Moyenne des bandes 3 à 5, de 400 à 6 000 Hz : voix et instruments. |

## BeatDetectorNode

Repère les battements dans le son et mesure le tempo. Un analyseur et une capture sont ajoutés d'office.

### Entrées de BeatDetectorNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `audio` | aucun lien | lien | Lien vers un AudioAnalyzerNode. |
| `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| `sensitivity` | `0.5` | `0` à `1` | De 0 à 1. Bas : seuls les coups francs comptent. Haut : les coups légers aussi. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de BeatDetectorNode

| Sortie | Rôle |
|---|---|
| `beat` | Vaut 1 sur l'image d'un battement. |
| `bpm` | Tempo mesuré, entre 40 et 300. |

## MusicNode

Le morceau du projet, en nombres : ses coups, ses niveaux, ses sections. Voir [relier la musique au graphe](../guide/musique.md#relier-la-musique-au-graphe).

> **Astuce.** Relie `kick` à un MapperNode, puis à une taille ou à une lumière.

### Entrées de MusicNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `loop` | `0` | `0` à `1` | Le passage à 1 allume la boucle de la Timeline, le passage à 0 l'éteint. |
| `play` | `1` | `0` à `2` | Le passage à 1 lance la lecture, le passage à 0 la met en pause. |
| `seek` | `0` | `0` à `1` | Quand cette valeur change, la lecture va à ce battement. |
| `volume` | `1` | `0` à `2` | Volume du morceau, appliqué quand la valeur change. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de MusicNode

| Sortie | Rôle |
|---|---|
| `energy` | À quel point le morceau est plein à cet instant, de 0 à 1. |
| `hat` | Saute à chaque charleston, puis retombe. |
| `high` | Niveau des aigus, de 0 à 1. |
| `kick` | Saute à chaque grosse caisse, puis retombe. |
| `low` | Niveau des graves, de 0 à 1. |
| `mid` | Niveau des médiums, de 0 à 1. |
| `playing` | Vaut 1 quand le morceau s'entend. |
| `position` | Position dans le morceau, en secondes. |
| `section` | Numéro de la section en cours, à partir de 1. 0 = hors de toute section. |
| `section_progress` | Avancement dans cette section, de 0 à 1. |
| `snare` | Saute à chaque caisse claire, puis retombe. |

### Réglages de MusicNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `track` | Track | texte | *(lecture seule)* | Le morceau chargé. |
| `kick_fall` | Kick fall | nombre de `0.02` à `2` | `0.18` | Durée de la retombée de `kick`, en secondes. |
| `snare_fall` | Snare fall | nombre de `0.02` à `2` | `0.16` | Durée de la retombée de `snare`, en secondes. |
| `hat_fall` | Hat fall | nombre de `0.02` à `2` | `0.06` | Durée de la retombée de `hat`, en secondes. |
