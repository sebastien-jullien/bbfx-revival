# Nœuds : les signaux

Catégorie **Signaux** du menu **Créer un nœud**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [Commandes](#commandes-controlsnode), [Déclencheur](#déclencheur-triggernode), [Déclencheur au battement](#déclencheur-au-battement-beattriggernode), [LFO](#lfo-lfonode), [Rampe](#rampe-rampnode), [Répartiteur](#répartiteur-splitternode), [Retard](#retard-delaynode), [Séquenceur](#séquenceur-stepsequencernode), [Suiveur d'enveloppe](#suiveur-denveloppe-envelopefollowernode).

## Commandes (ControlsNode)

Les curseurs d'une scène ou d'un effet, réunis au même endroit. Chacun ressort par une sortie du même nom.

> **Astuce.** Relie une même sortie à plusieurs entrées : un seul curseur change alors tout l'effet.

### Entrées du nœud Commandes

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Intensité | `amount` | `0.5` | `0` à `1` | Premier curseur d'un nœud neuf. Les entrées et les sorties suivent la liste **Commandes**. |
| Vitesse | `speed` | `0.5` | `0` à `1` | Deuxième curseur d'un nœud neuf. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Commandes

| Sortie | Nom technique | Rôle |
|---|---|---|
| Intensité | `amount` | Premier curseur d'un nœud neuf. Les entrées et les sorties suivent la liste **Commandes**. |
| Vitesse | `speed` | Deuxième curseur d'un nœud neuf. |

### Réglages du nœud Commandes

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Commandes | `knobs` | texte | `Amount=0.5; Speed=0.5` | Les curseurs et leur valeur de départ, séparés par des points-virgules : `Energy=0.5; Speed=0.3`. La liste est prise quand tu quittes le champ. |
| Intensité | `amount` | nombre de `0` à `1` | `0.5` | Premier curseur d'un nœud neuf. Les entrées et les sorties suivent la liste **Commandes**. |
| Vitesse | `speed` | nombre de `0` à `1` | `0.5` | Deuxième curseur d'un nœud neuf. |

## Déclencheur (TriggerNode)

Surveille une valeur et réagit quand elle franchit un seuil.

### Entrées du nœud Déclencheur

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Entrée | `in` | `0` | `0` à `1` | Valeur surveillée. |
| Mode | `mode` | `0` | `0` à `1` | Condition : rising (monte au-dessus), falling (descend en dessous), both (les deux), above (reste au-dessus), below (reste en dessous). L'entrée du même nom reçoit le numéro du choix, de 0 à 4. |
| Seuil | `threshold` | `0.5` | `0` à `1` | Seuil. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Déclencheur

| Sortie | Nom technique | Rôle |
|---|---|---|
| Appui | `gate` | Vaut 1 tant que la valeur est du côté surveillé : sous le seuil pour falling et below, au-dessus pour les autres modes. |
| Déclencheur | `trigger` | Vaut 1 après un franchissement, pendant `hold_time`. Avec above et below, reste à 1 tant que la condition est vraie, puis encore pendant `hold_time`. |

### Réglages du nœud Déclencheur

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Mode | `mode` | choix : À la montée (`rising`), À la descente (`falling`), Dans les deux sens (`both`), Au-dessus du seuil (`above`), En dessous du seuil (`below`) | À la montée | Condition : rising (monte au-dessus), falling (descend en dessous), both (les deux), above (reste au-dessus), below (reste en dessous). L'entrée du même nom reçoit le numéro du choix, de 0 à 4. |
| Durée de maintien | `hold_time` | nombre de `0` à `5` | `0.1` | Durée pendant laquelle `trigger` reste à 1, en secondes ; 0 = une seule image. |

## Déclencheur au battement (BeatTriggerNode)

Une impulsion à chaque battement, ou à une subdivision du tempo. N'a pas besoin de son : il suit l'horloge du projet.

> **Astuce.** `envelope` est la sortie à relier pour faire battre une taille, une lumière ou un déplacement.

### Entrées du nœud Déclencheur au battement

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Battement | `beat` | reliée d'office à `time.beat` | libre | Battements écoulés, reliés d'office à `time.beat`. |
| Place dans le battement | `beatFrac` | reliée d'office à `time.beatFrac` | libre | Position dans le battement, reliée d'office à `time.beatFrac`. |
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Déclencheur au battement

| Sortie | Nom technique | Rôle |
|---|---|---|
| Enveloppe | `envelope` | Impulsion qui monte puis redescend. |
| Phase | `phase` | Position dans la subdivision choisie, de 0 à 1 : dans la mesure pour bar, dans le quart de battement pour quarter. |
| Déclencheur | `trigger` | Vaut 1 sur l'image du départ. |

### Réglages du nœud Déclencheur au battement

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Cadence | `subdivision` | choix : Battement (`beat`), Demi-battement (`half`), Quart de battement (`quarter`), Huitième de battement (`eighth`), Mesure (`bar`), Cycle (`cycle`) | Battement | Rythme : beat (chaque battement), half (2 par battement), quarter (4), eighth (8), bar (tous les 4 battements), cycle (tous les 16). |
| Attaque | `attack` | nombre de `0.001` à `0.5` | `0.02` | Durée de la montée, en secondes. |
| Retombée | `decay` | nombre de `0.01` à `2` | `0.15` | Durée de la descente, en secondes, quand `intensity` vaut 1. |
| Intensité | `intensity` | nombre de `0` à `5` | `1` | Valeur du sommet. |

## LFO (LFONode)

Une oscillation régulière. C'est le moyen le plus simple d'animer une entrée.

> **Astuce.** Pour suivre le tempo, mets `beat_sync` à 1 : `frequency` compte alors des tours par battement. 1 = un tour par battement, 0,25 = un tour en quatre.

### Entrées du nœud LFO

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Amplitude | `amplitude` | `1` | `0` à `2` | Hauteur de l'oscillation de part et d'autre d'`offset`. |
| Place dans le battement | `beatFrac` | reliée d'office à `time.beatFrac` | libre | Position dans le battement, reliée d'office à `time.beatFrac`. |
| Calé sur le battement | `beat_sync` | `0` | `0` à `1` | 1 = suit le tempo, 0 = suit le temps. |
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Objet | `entity` | aucun lien | lien | Sans effet sur ce nœud : laisse-la libre. |
| Fréquence | `frequency` | `1` | `0` à `2` | Tours par seconde, ou par battement si `beat_sync` est à 1. |
| Décalage | `offset` | `0` | `0` à `1` | Valeur du milieu. |
| Phase | `phase` | `0` | `0` à `1` | Décalage de départ, de 0 à 1. |
| Forme d'onde | `waveform` | `0` | `0` à `1` | Forme : 0 = sinus, 1 = triangle, 2 = carré, 3 = dents de scie. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud LFO

| Sortie | Nom technique | Rôle |
|---|---|---|
| Sortie | `out` | Valeur de l'oscillation. |

## Rampe (RampNode)

Va vers une valeur à vitesse constante, au lieu d'y sauter.

### Entrées du nœud Rampe

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Calé sur le battement | `beat_sync` | `0` | `0` à `1` | 1 = la vitesse compte en battements. |
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Objet | `entity` | aucun lien | lien | Sans effet sur ce nœud : laisse-la libre. |
| Vitesse | `rate` | `1` | `0` à `2` | Vitesse, en unités par seconde, ou par battement si `beat_sync` est à 1. |
| Cible | `target` | `0` | `0` à `1` | Valeur à atteindre. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Rampe

| Sortie | Nom technique | Rôle |
|---|---|---|
| Sortie | `out` | Valeur courante. |

## Répartiteur (SplitterNode)

Recopie une valeur sur plusieurs sorties.

### Entrées du nœud Répartiteur

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Entrée | `in` | `0` | `0` à `1` | Valeur reçue. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Répartiteur

| Sortie | Nom technique | Rôle |
|---|---|---|
| Sortie 1 | `out_1` | Copie 1. |
| Sortie 2 | `out_2` | Copie 2. |
| Sortie 3 | `out_3` | Copie 3. |
| Sortie 4 | `out_4` | Copie 4. |

### Réglages du nœud Répartiteur

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Nombre de sorties | `outputs` | entier de `2` à `8` | `4` | Nombre de sorties. |

## Retard (DelayNode)

Rend la valeur reçue un peu plus tard, d'une minute au plus.

### Entrées du nœud Retard

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Retard | `delay_time` | `0` | `0` à `1` | Retard, en secondes. |
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Objet | `entity` | aucun lien | lien | Sans effet sur ce nœud : laisse-la libre. |
| Entrée | `in` | `0` | `0` à `1` | Valeur reçue. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Retard

| Sortie | Nom technique | Rôle |
|---|---|---|
| Sortie | `out` | Valeur reçue il y a `delay_time` secondes. |

## Séquenceur (StepSequencerNode)

Un rythme que tu dessines pas à pas, sur huit pistes. Voir [le séquenceur de pas](../guide/scenes-partition.md#le-séquenceur-de-pas).

### Entrées du nœud Séquenceur

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Battement | `beat` | `-1` | `-1` à `2` | Battement à jouer. Sans lien, l'horloge du projet. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Séquenceur

| Sortie | Nom technique | Rôle |
|---|---|---|
| Pas | `step` | Numéro du pas en cours, à partir de 1. |
| Ligne 1 | `track_1` | Force du dernier pas de la piste 1, de 0 à 1, avec sa montée et sa retombée. |
| Ligne 2 | `track_2` | Force du dernier pas de la piste 2, de 0 à 1, avec sa montée et sa retombée. |
| Ligne 3 | `track_3` | Force du dernier pas de la piste 3, de 0 à 1, avec sa montée et sa retombée. |
| Ligne 4 | `track_4` | Force du dernier pas de la piste 4, de 0 à 1, avec sa montée et sa retombée. |
| Ligne 5 | `track_5` | Force du dernier pas de la piste 5, de 0 à 1, avec sa montée et sa retombée. |
| Ligne 6 | `track_6` | Force du dernier pas de la piste 6, de 0 à 1, avec sa montée et sa retombée. |
| Ligne 7 | `track_7` | Force du dernier pas de la piste 7, de 0 à 1, avec sa montée et sa retombée. |
| Ligne 8 | `track_8` | Force du dernier pas de la piste 8, de 0 à 1, avec sa montée et sa retombée. |

### Réglages du nœud Séquenceur

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Motif | `pattern` | choix : `A`, `B`, `C`, `D`, `E`, `F`, `G`, `H` | A | Motif joué, de A à H. La partition peut le choisir. |
| Nombre de pas | `steps` | choix : `16`, `32` | 16 | 16 pas durent une mesure, 32 en durent deux. |
| Swing | `swing` | nombre de `0` à `1` | `0` | Retarde un pas sur deux : 0 = droit, 0,67 = ternaire, 1 = pointé. |
| Attaque 1 | `attack_1` | nombre de `0` à `1` | `0` | Durée de la montée de la piste 1, en secondes. |
| Relâchement 1 | `release_1` | nombre de `0.01` à `4` | `0.2` | Durée de la retombée de la piste 1, en secondes. |
| Attaque 2 | `attack_2` | nombre de `0` à `1` | `0` | Durée de la montée de la piste 2, en secondes. |
| Relâchement 2 | `release_2` | nombre de `0.01` à `4` | `0.2` | Durée de la retombée de la piste 2, en secondes. |
| Attaque 3 | `attack_3` | nombre de `0` à `1` | `0` | Durée de la montée de la piste 3, en secondes. |
| Relâchement 3 | `release_3` | nombre de `0.01` à `4` | `0.2` | Durée de la retombée de la piste 3, en secondes. |
| Attaque 4 | `attack_4` | nombre de `0` à `1` | `0` | Durée de la montée de la piste 4, en secondes. |
| Relâchement 4 | `release_4` | nombre de `0.01` à `4` | `0.2` | Durée de la retombée de la piste 4, en secondes. |
| Attaque 5 | `attack_5` | nombre de `0` à `1` | `0` | Durée de la montée de la piste 5, en secondes. |
| Relâchement 5 | `release_5` | nombre de `0.01` à `4` | `0.2` | Durée de la retombée de la piste 5, en secondes. |
| Attaque 6 | `attack_6` | nombre de `0` à `1` | `0` | Durée de la montée de la piste 6, en secondes. |
| Relâchement 6 | `release_6` | nombre de `0.01` à `4` | `0.2` | Durée de la retombée de la piste 6, en secondes. |
| Attaque 7 | `attack_7` | nombre de `0` à `1` | `0` | Durée de la montée de la piste 7, en secondes. |
| Relâchement 7 | `release_7` | nombre de `0.01` à `4` | `0.2` | Durée de la retombée de la piste 7, en secondes. |
| Attaque 8 | `attack_8` | nombre de `0` à `1` | `0` | Durée de la montée de la piste 8, en secondes. |
| Relâchement 8 | `release_8` | nombre de `0.01` à `4` | `0.2` | Durée de la retombée de la piste 8, en secondes. |

## Suiveur d'enveloppe (EnvelopeFollowerNode)

Suit un signal avec une montée et une descente douces.

### Entrées du nœud Suiveur d'enveloppe

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Attaque | `attack` | `0.1` | `0` à `1` | Durée de la montée de 0 à 1, en secondes. |
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Objet | `entity` | aucun lien | lien | Sans effet sur ce nœud : laisse-la libre. |
| Entrée | `in` | `0` | `0` à `1` | Signal à suivre, de 0 à 1. |
| Relâchement | `release` | `0.5` | `0` à `1` | Durée de la descente de 1 à 0, en secondes. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Suiveur d'enveloppe

| Sortie | Nom technique | Rôle |
|---|---|---|
| Sortie | `out` | Signal adouci. |
