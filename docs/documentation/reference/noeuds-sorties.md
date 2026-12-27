# Nœuds : les sorties (déformation et raccord)

Catégorie **Stage** du menu **Create Node**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [BlendNode](#blendnode), [WarpNode](#warpnode).

## BlendNode

Règle depuis le graphe les bords fondus d'une sortie, pour raccorder deux projecteurs. N'agit que si **Enable Blend** est coché pour cette sortie, dans l'Output Manager.

### Entrées de BlendNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `bottom` | `0` | `0` à `1` | Largeur du fondu en bas, de 0 à 0,5. |
| `gamma` | `2.2` | `0` à `4.4` | Correction de luminosité du raccord. |
| `left` | `0` | `0` à `1` | Largeur du fondu à gauche, de 0 à 0,5. |
| `output_id` | `0` | `0` à `7` | Numéro de la sortie pilotée, tel qu'il est écrit dans l'Output Manager. |
| `right` | `0` | `0` à `1` | Largeur du fondu à droite, de 0 à 0,5. |
| `top` | `0` | `0` à `1` | Largeur du fondu en haut, de 0 à 0,5. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages de BlendNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `output_id` | Output ID | entier de `0` à `7` | `0` | Numéro de la sortie pilotée, tel qu'il est écrit dans l'Output Manager. |
| `counted_from` | Counted from | choix : `top`, `bottom` | `top` | D'où se comptent les hauteurs : top (le haut) ou bottom (le bas, donc `top` et `bottom` échangés). Un projet d'avant la 3.6.1 garde bottom, pour projeter la même image. |

## WarpNode

Déplace les quatre coins d'une sortie depuis le graphe, pour animer une déformation. 0 et 1 sont les bords de l'image. N'agit que si **Enable Warp** est coché pour cette sortie, dans l'Output Manager.

> **Astuce.** Relie un LFONode, réduit par un MapperNode, à un coin : l'image se tord en rythme. Voir [les sorties](../guide/sorties-mapping.md#redresser-limage).

### Entrées de WarpNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `bl_x` | `0` | `0` à `1` | Coin bas gauche, horizontal. |
| `bl_y` | `1` | `0` à `2` | Coin bas gauche, vertical. |
| `br_x` | `1` | `0` à `2` | Coin bas droit, horizontal. |
| `br_y` | `1` | `0` à `2` | Coin bas droit, vertical. |
| `output_id` | `0` | `0` à `7` | Numéro de la sortie pilotée, tel qu'il est écrit dans l'Output Manager. |
| `tl_x` | `0` | `0` à `1` | Coin haut gauche, horizontal. |
| `tl_y` | `0` | `0` à `1` | Coin haut gauche, vertical. |
| `tr_x` | `1` | `0` à `2` | Coin haut droit, horizontal. |
| `tr_y` | `0` | `0` à `1` | Coin haut droit, vertical. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages de WarpNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `output_id` | Output ID | entier de `0` à `7` | `0` | Numéro de la sortie pilotée, tel qu'il est écrit dans l'Output Manager. |
| `counted_from` | Counted from | choix : `top`, `bottom` | `top` | D'où se comptent les hauteurs : top (le haut, 0 en haut) ou bottom (le bas). Un projet d'avant la 3.6.1 garde bottom, pour projeter la même image. |
