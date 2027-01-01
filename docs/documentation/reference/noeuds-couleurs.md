# Nœuds : les couleurs

Catégorie **Couleur** du menu **Créer un nœud**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [Palette](#palette-palettenode).

## Palette (PaletteNode)

Trois couleurs accordées, tirées de quatre palettes. Voir [des couleurs qui vont ensemble](../guide/rendu.md#des-couleurs-qui-vont-ensemble).

### Entrées du nœud Palette

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Place | `place` | `0` | `0` à `1` | Passe d'une palette à la suivante, de 0 à 1. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Palette

| Sortie | Nom technique | Rôle |
|---|---|---|
| Couleur d'accent : bleu | `accent.b` | Bleu de la couleur qui tranche. |
| Couleur d'accent : vert | `accent.g` | Vert de la couleur qui tranche. |
| Couleur d'accent : rouge | `accent.r` | Rouge de la couleur qui tranche. |
| Couleur de fond : bleu | `deep.b` | Bleu de la couleur de fond. |
| Couleur de fond : vert | `deep.g` | Vert de la couleur de fond. |
| Couleur de fond : rouge | `deep.r` | Rouge de la couleur de fond : sombre dans la plupart des palettes, claire ou vive dans quelques-unes. |
| Couleur principale : bleu | `main.b` | Bleu de la couleur principale. |
| Couleur principale : vert | `main.g` | Vert de la couleur principale. |
| Couleur principale : rouge | `main.r` | Rouge de la couleur principale. |

### Réglages du nœud Palette

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Place | `place` | nombre de `0` à `1` | `0` | Passe d'une palette à la suivante, de 0 à 1. |
| Premier jeu | `first_set` | choix : Glace (`ice`), Braise (`ember`), Néon (`neon`), Or (`gold`), Violet (`violet`), Acide (`acid`), Coucher de soleil (`sunset`), Océan (`ocean`), Rose (`rose`), Sang (`blood`), Forêt (`forest`), Aurore (`aurora`), Cuivre (`copper`), Bonbon (`candy`), Acier (`steel`), Blanc (`white`), Papier (`paper`), Affiche (`poster`), Imprimé (`print`), Pêche (`peach`), Échecs (`chess`), Signal (`signal`), Cobalt (`cobalt`), Écarlate (`scarlet`) | Glace | Première palette. |
| Deuxième jeu | `second_set` | choix : Glace (`ice`), Braise (`ember`), Néon (`neon`), Or (`gold`), Violet (`violet`), Acide (`acid`), Coucher de soleil (`sunset`), Océan (`ocean`), Rose (`rose`), Sang (`blood`), Forêt (`forest`), Aurore (`aurora`), Cuivre (`copper`), Bonbon (`candy`), Acier (`steel`), Blanc (`white`), Papier (`paper`), Affiche (`poster`), Imprimé (`print`), Pêche (`peach`), Échecs (`chess`), Signal (`signal`), Cobalt (`cobalt`), Écarlate (`scarlet`) | Braise | Deuxième palette. |
| Troisième jeu | `third_set` | choix : Glace (`ice`), Braise (`ember`), Néon (`neon`), Or (`gold`), Violet (`violet`), Acide (`acid`), Coucher de soleil (`sunset`), Océan (`ocean`), Rose (`rose`), Sang (`blood`), Forêt (`forest`), Aurore (`aurora`), Cuivre (`copper`), Bonbon (`candy`), Acier (`steel`), Blanc (`white`), Papier (`paper`), Affiche (`poster`), Imprimé (`print`), Pêche (`peach`), Échecs (`chess`), Signal (`signal`), Cobalt (`cobalt`), Écarlate (`scarlet`) | Néon | Troisième palette. |
| Quatrième jeu | `fourth_set` | choix : Glace (`ice`), Braise (`ember`), Néon (`neon`), Or (`gold`), Violet (`violet`), Acide (`acid`), Coucher de soleil (`sunset`), Océan (`ocean`), Rose (`rose`), Sang (`blood`), Forêt (`forest`), Aurore (`aurora`), Cuivre (`copper`), Bonbon (`candy`), Acier (`steel`), Blanc (`white`), Papier (`paper`), Affiche (`poster`), Imprimé (`print`), Pêche (`peach`), Échecs (`chess`), Signal (`signal`), Cobalt (`cobalt`), Écarlate (`scarlet`) | Or | Quatrième palette. |
