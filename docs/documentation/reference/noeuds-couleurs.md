# Nœuds : les couleurs

Catégorie **Color** du menu **Create Node**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [PaletteNode](#palettenode).

## PaletteNode

Trois couleurs accordées, tirées de quatre palettes. Voir [des couleurs qui vont ensemble](../guide/rendu.md#des-couleurs-qui-vont-ensemble).

### Entrées de PaletteNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `place` | `0` | `0` à `1` | Passe d'une palette à la suivante, de 0 à 1. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de PaletteNode

| Sortie | Rôle |
|---|---|
| `accent.b` | Bleu de la couleur qui tranche. |
| `accent.g` | Vert de la couleur qui tranche. |
| `accent.r` | Rouge de la couleur qui tranche. |
| `deep.b` | Bleu de la couleur sombre, pour les fonds. |
| `deep.g` | Vert de la couleur sombre, pour les fonds. |
| `deep.r` | Rouge de la couleur sombre, pour les fonds. |
| `main.b` | Bleu de la couleur principale. |
| `main.g` | Vert de la couleur principale. |
| `main.r` | Rouge de la couleur principale. |

### Réglages de PaletteNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `place` | Place | nombre de `0` à `1` | `0` | Passe d'une palette à la suivante, de 0 à 1. |
| `first_set` | Set 1 | choix : `ice`, `ember`, `neon`, `gold`, `violet`, `acid`, `sunset`, `ocean`, `rose`, `blood`, `forest`, `aurora`, `copper`, `candy`, `steel`, `white` | `ice` | Première palette. |
| `second_set` | Set 2 | choix : `ice`, `ember`, `neon`, `gold`, `violet`, `acid`, `sunset`, `ocean`, `rose`, `blood`, `forest`, `aurora`, `copper`, `candy`, `steel`, `white` | `ember` | Deuxième palette. |
| `third_set` | Set 3 | choix : `ice`, `ember`, `neon`, `gold`, `violet`, `acid`, `sunset`, `ocean`, `rose`, `blood`, `forest`, `aurora`, `copper`, `candy`, `steel`, `white` | `neon` | Troisième palette. |
| `fourth_set` | Set 4 | choix : `ice`, `ember`, `neon`, `gold`, `violet`, `acid`, `sunset`, `ocean`, `rose`, `blood`, `forest`, `aurora`, `copper`, `candy`, `steel`, `white` | `gold` | Quatrième palette. |
