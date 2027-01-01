# Nœuds : les sorties (déformation et raccord)

Catégorie **Projection** du menu **Créer un nœud**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [Bords fondus](#bords-fondus-blendnode), [Warp](#warp-warpnode).

## Bords fondus (BlendNode)

Règle depuis le graphe les bords fondus d'une sortie, pour raccorder deux projecteurs. N'agit que si **Allumer les bords fondus** est coché pour cette sortie, dans la fenêtre Sorties.

### Entrées du nœud Bords fondus

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Bas | `bottom` | `0` | `0` à `1` | Largeur du fondu en bas, de 0 à 0,5. |
| Gamma | `gamma` | `2.2` | `0` à `4.4` | Correction de luminosité du raccord, de 1 à 3. |
| Gauche | `left` | `0` | `0` à `1` | Largeur du fondu à gauche, de 0 à 0,5. |
| Numéro de sortie | `output_id` | `0` | `0` à `7` | Numéro de la sortie pilotée, tel qu'il est écrit dans la fenêtre Sorties. |
| Droite | `right` | `0` | `0` à `1` | Largeur du fondu à droite, de 0 à 0,5. |
| Haut | `top` | `0` | `0` à `1` | Largeur du fondu en haut, de 0 à 0,5. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages du nœud Bords fondus

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Numéro de sortie | `output_id` | entier de `0` à `7` | `0` | Numéro de la sortie pilotée, tel qu'il est écrit dans la fenêtre Sorties. |
| Compté depuis | `counted_from` | choix : Haut (`top`), Bas (`bottom`) | Haut | D'où se comptent les hauteurs : top (le haut) ou bottom (le bas, donc `top` et `bottom` échangés). Un projet d'avant la 3.6.1 garde bottom, pour projeter la même image. |

## Warp (WarpNode)

Déplace les quatre coins d'une sortie depuis le graphe, pour animer une déformation. 0 et 1 sont les bords de l'image. N'agit que si **Allumer le warp** est coché pour cette sortie, dans la fenêtre Sorties.

> **Astuce.** Relie un LFONode, réduit par un MapperNode, à un coin : l'image se tord en rythme. Voir [les sorties](../guide/sorties-mapping.md#redresser-limage).

### Entrées du nœud Warp

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Bas gauche X | `bl_x` | `0` | `0` à `1` | Coin bas gauche, horizontal. |
| Bas gauche Y | `bl_y` | `1` | `0` à `2` | Coin bas gauche, vertical. |
| Bas droite X | `br_x` | `1` | `0` à `2` | Coin bas droit, horizontal. |
| Bas droite Y | `br_y` | `1` | `0` à `2` | Coin bas droit, vertical. |
| Numéro de sortie | `output_id` | `0` | `0` à `7` | Numéro de la sortie pilotée, tel qu'il est écrit dans la fenêtre Sorties. |
| Haut gauche X | `tl_x` | `0` | `0` à `1` | Coin haut gauche, horizontal. |
| Haut gauche Y | `tl_y` | `0` | `0` à `1` | Coin haut gauche, vertical. |
| Haut droite X | `tr_x` | `1` | `0` à `2` | Coin haut droit, horizontal. |
| Haut droite Y | `tr_y` | `0` | `0` à `1` | Coin haut droit, vertical. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages du nœud Warp

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Numéro de sortie | `output_id` | entier de `0` à `7` | `0` | Numéro de la sortie pilotée, tel qu'il est écrit dans la fenêtre Sorties. |
| Compté depuis | `counted_from` | choix : Haut (`top`), Bas (`bottom`) | Haut | D'où se comptent les hauteurs : top (le haut, 0 en haut) ou bottom (le bas). Un projet d'avant la 3.6.1 garde bottom, pour projeter la même image. |
