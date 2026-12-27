# Nœuds : les signaux

Catégorie **Signal** du menu **Create Node**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [BeatTriggerNode](#beattriggernode), [ControlsNode](#controlsnode), [DelayNode](#delaynode), [EnvelopeFollowerNode](#envelopefollowernode), [LFONode](#lfonode), [RampNode](#rampnode), [SplitterNode](#splitternode), [StepSequencerNode](#stepsequencernode), [TriggerNode](#triggernode).

## BeatTriggerNode

Une impulsion à chaque battement, ou à une subdivision du tempo. N'a pas besoin de son : il suit l'horloge du projet.

> **Astuce.** `envelope` est la sortie à relier pour faire battre une taille, une lumière ou un déplacement.

### Entrées de BeatTriggerNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `beat` | reliée d'office à `time.beat` | libre | Battements écoulés, reliés d'office à `time.beat`. |
| `beatFrac` | reliée d'office à `time.beatFrac` | libre | Position dans le battement, reliée d'office à `time.beatFrac`. |
| `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de BeatTriggerNode

| Sortie | Rôle |
|---|---|
| `envelope` | Impulsion qui monte puis redescend. |
| `phase` | Position dans la subdivision choisie, de 0 à 1 : dans la mesure pour bar, dans le quart de battement pour quarter. |
| `trigger` | Vaut 1 sur l'image du départ. |

### Réglages de BeatTriggerNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `subdivision` | Subdivision | choix : `beat`, `half`, `quarter`, `eighth`, `bar`, `cycle` | `beat` | Rythme : beat (chaque battement), half (2 par battement), quarter (4), eighth (8), bar (tous les 4 battements), cycle (tous les 16). |
| `attack` | Attack | nombre de `0.001` à `0.5` | `0.02` | Durée de la montée, en secondes. |
| `decay` | Decay | nombre de `0.01` à `2` | `0.15` | Durée de la descente, en secondes, quand `intensity` vaut 1. |
| `intensity` | Intensity | nombre de `0` à `5` | `1` | Valeur du sommet. |

## ControlsNode

Les curseurs d'une scène ou d'un effet, réunis au même endroit. Chacun ressort par une sortie du même nom.

> **Astuce.** Relie une même sortie à plusieurs entrées : un seul curseur change alors tout l'effet.

### Entrées de ControlsNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `amount` | `0.5` | `0` à `1` | Premier curseur d'un nœud neuf. Les entrées et les sorties suivent la liste **Controls**. |
| `speed` | `0.5` | `0` à `1` | Deuxième curseur d'un nœud neuf. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de ControlsNode

| Sortie | Rôle |
|---|---|
| `amount` | Premier curseur d'un nœud neuf. Les entrées et les sorties suivent la liste **Controls**. |
| `speed` | Deuxième curseur d'un nœud neuf. |

### Réglages de ControlsNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `knobs` | Controls | texte | `Amount=0.5; Speed=0.5` | Les curseurs et leur valeur de départ, séparés par des points-virgules : `Energy=0.5; Speed=0.3`. |
| `amount` | amount | nombre de `0` à `1` | `0.5` | Premier curseur d'un nœud neuf. Les entrées et les sorties suivent la liste **Controls**. |
| `speed` | speed | nombre de `0` à `1` | `0.5` | Deuxième curseur d'un nœud neuf. |

## DelayNode

Rend la valeur reçue un peu plus tard. Garde au plus 600 images, soit environ dix secondes à 60 images par seconde. Au-delà, la sortie vaut 0.

### Entrées de DelayNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `delay_time` | `0` | `0` à `1` | Retard, en secondes. |
| `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| `entity` | aucun lien | lien | Sans effet sur ce nœud : laisse-la libre. |
| `in` | `0` | `0` à `1` | Valeur reçue. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de DelayNode

| Sortie | Rôle |
|---|---|
| `out` | Valeur reçue il y a `delay_time` secondes. |

## EnvelopeFollowerNode

Suit un signal avec une montée et une descente douces.

### Entrées de EnvelopeFollowerNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `attack` | `0.1` | `0` à `1` | Durée de la montée de 0 à 1, en secondes. |
| `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| `entity` | aucun lien | lien | Sans effet sur ce nœud : laisse-la libre. |
| `in` | `0` | `0` à `1` | Signal à suivre, de 0 à 1. |
| `release` | `0.5` | `0` à `1` | Durée de la descente de 1 à 0, en secondes. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de EnvelopeFollowerNode

| Sortie | Rôle |
|---|---|
| `out` | Signal adouci. |

## LFONode

Une oscillation régulière. C'est le moyen le plus simple d'animer une entrée.

> **Astuce.** Pour suivre le tempo, mets `beat_sync` à 1 : `frequency` compte alors des tours par battement. 1 = un tour par battement, 0,25 = un tour en quatre.

### Entrées de LFONode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `amplitude` | `1` | `0` à `2` | Hauteur de l'oscillation de part et d'autre d'`offset`. |
| `beatFrac` | reliée d'office à `time.beatFrac` | libre | Position dans le battement, reliée d'office à `time.beatFrac`. |
| `beat_sync` | `0` | `0` à `1` | 1 = suit le tempo, 0 = suit le temps. |
| `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| `entity` | aucun lien | lien | Sans effet sur ce nœud : laisse-la libre. |
| `frequency` | `1` | `0` à `2` | Tours par seconde, ou par battement si `beat_sync` est à 1. |
| `offset` | `0` | `0` à `1` | Valeur du milieu. |
| `phase` | `0` | `0` à `1` | Décalage de départ, de 0 à 1. |
| `waveform` | `0` | `0` à `1` | Forme : 0 = sinus, 1 = triangle, 2 = carré, 3 = dents de scie. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de LFONode

| Sortie | Rôle |
|---|---|
| `out` | Valeur de l'oscillation. |

## RampNode

Va vers une valeur à vitesse constante, au lieu d'y sauter.

### Entrées de RampNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `beat_sync` | `0` | `0` à `1` | 1 = la vitesse compte en battements. |
| `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| `entity` | aucun lien | lien | Sans effet sur ce nœud : laisse-la libre. |
| `rate` | `1` | `0` à `2` | Vitesse, en unités par seconde, ou par battement si `beat_sync` est à 1. |
| `target` | `0` | `0` à `1` | Valeur à atteindre. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de RampNode

| Sortie | Rôle |
|---|---|
| `out` | Valeur courante. |

## SplitterNode

Recopie une valeur sur plusieurs sorties.

### Entrées de SplitterNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `in` | `0` | `0` à `1` | Valeur reçue. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de SplitterNode

| Sortie | Rôle |
|---|---|
| `out_1` | Copie 1. |
| `out_2` | Copie 2. |
| `out_3` | Copie 3. |
| `out_4` | Copie 4. |

### Réglages de SplitterNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `outputs` | Outputs | entier de `2` à `8` | `4` | Nombre de sorties. |

## StepSequencerNode

Un rythme que tu dessines pas à pas, sur huit pistes. Voir [le séquenceur de pas](../guide/scenes-partition.md#le-séquenceur-de-pas).

### Entrées de StepSequencerNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `beat` | `-1` | `-1` à `2` | Battement à jouer. Sans lien, l'horloge du projet. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de StepSequencerNode

| Sortie | Rôle |
|---|---|
| `step` | Numéro du pas en cours, à partir de 1. |
| `track_1` | Force du dernier pas de la piste 1, de 0 à 1, avec sa montée et sa retombée. |
| `track_2` | Force du dernier pas de la piste 2, de 0 à 1, avec sa montée et sa retombée. |
| `track_3` | Force du dernier pas de la piste 3, de 0 à 1, avec sa montée et sa retombée. |
| `track_4` | Force du dernier pas de la piste 4, de 0 à 1, avec sa montée et sa retombée. |
| `track_5` | Force du dernier pas de la piste 5, de 0 à 1, avec sa montée et sa retombée. |
| `track_6` | Force du dernier pas de la piste 6, de 0 à 1, avec sa montée et sa retombée. |
| `track_7` | Force du dernier pas de la piste 7, de 0 à 1, avec sa montée et sa retombée. |
| `track_8` | Force du dernier pas de la piste 8, de 0 à 1, avec sa montée et sa retombée. |

### Réglages de StepSequencerNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `pattern` | Pattern | choix : `A`, `B`, `C`, `D`, `E`, `F`, `G`, `H` | `A` | Motif joué, de A à H. La partition peut le choisir. |
| `steps` | Steps | choix : `16`, `32` | `16` | 16 pas durent une mesure, 32 en durent deux. |
| `swing` | Swing | nombre de `0` à `1` | `0` | Retarde un pas sur deux : 0 = droit, 0,67 = ternaire, 1 = pointé. |
| `attack_1` | Attack 1 | nombre de `0` à `1` | `0` | Durée de la montée de la piste 1, en secondes. |
| `release_1` | Release 1 | nombre de `0.01` à `4` | `0.2` | Durée de la retombée de la piste 1, en secondes. |
| `attack_2` | Attack 2 | nombre de `0` à `1` | `0` | Durée de la montée de la piste 2, en secondes. |
| `release_2` | Release 2 | nombre de `0.01` à `4` | `0.2` | Durée de la retombée de la piste 2, en secondes. |
| `attack_3` | Attack 3 | nombre de `0` à `1` | `0` | Durée de la montée de la piste 3, en secondes. |
| `release_3` | Release 3 | nombre de `0.01` à `4` | `0.2` | Durée de la retombée de la piste 3, en secondes. |
| `attack_4` | Attack 4 | nombre de `0` à `1` | `0` | Durée de la montée de la piste 4, en secondes. |
| `release_4` | Release 4 | nombre de `0.01` à `4` | `0.2` | Durée de la retombée de la piste 4, en secondes. |
| `attack_5` | Attack 5 | nombre de `0` à `1` | `0` | Durée de la montée de la piste 5, en secondes. |
| `release_5` | Release 5 | nombre de `0.01` à `4` | `0.2` | Durée de la retombée de la piste 5, en secondes. |
| `attack_6` | Attack 6 | nombre de `0` à `1` | `0` | Durée de la montée de la piste 6, en secondes. |
| `release_6` | Release 6 | nombre de `0.01` à `4` | `0.2` | Durée de la retombée de la piste 6, en secondes. |
| `attack_7` | Attack 7 | nombre de `0` à `1` | `0` | Durée de la montée de la piste 7, en secondes. |
| `release_7` | Release 7 | nombre de `0.01` à `4` | `0.2` | Durée de la retombée de la piste 7, en secondes. |
| `attack_8` | Attack 8 | nombre de `0` à `1` | `0` | Durée de la montée de la piste 8, en secondes. |
| `release_8` | Release 8 | nombre de `0.01` à `4` | `0.2` | Durée de la retombée de la piste 8, en secondes. |

## TriggerNode

Surveille une valeur et réagit quand elle franchit un seuil.

### Entrées de TriggerNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| `in` | `0` | `0` à `1` | Valeur surveillée. |
| `mode` | `0` | `0` à `1` | Condition : rising (monte au-dessus), falling (descend en dessous), both (les deux), above (reste au-dessus), below (reste en dessous). L'entrée du même nom reçoit le numéro du choix, de 0 à 4. |
| `threshold` | `0.5` | `0` à `1` | Seuil. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de TriggerNode

| Sortie | Rôle |
|---|---|
| `gate` | Vaut 1 tant que la valeur est du côté surveillé : sous le seuil pour falling et below, au-dessus pour les autres modes. |
| `trigger` | Vaut 1 après un franchissement, pendant `hold_time`. |

### Réglages de TriggerNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `mode` | Mode | choix : `rising`, `falling`, `both`, `above`, `below` | `rising` | Condition : rising (monte au-dessus), falling (descend en dessous), both (les deux), above (reste au-dessus), below (reste en dessous). L'entrée du même nom reçoit le numéro du choix, de 0 à 4. |
| `hold_time` | Hold | nombre de `0` à `5` | `0.1` | Durée pendant laquelle `trigger` reste à 1, en secondes. |
