# Nœuds : les effets d'image

Catégorie **Effet d'image** du menu **Créer un nœud**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [Effet d'image](#effet-dimage-compositornode), [Effet d'image (shader)](#effet-dimage-shader-postprocessnode).

## Effet d'image (CompositorNode)

L'ancien nom du PostProcessNode, gardé pour les projets existants. Mêmes réglages et même résultat.

### Entrées du nœud Effet d'image

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Force | `strength` | `0.8` | `0` à `1` | Force de l'effet Vignette (réglage de l'effet d'office). |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume ou éteint l'effet. |

### Réglages du nœud Effet d'image

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Effet | `compositor` | effet | `Vignette` | Effet choisi. |
| Allumé | `enabled` | case | coché | La même chose que l'entrée `enabled`, sous forme de case. |
| Ordre | `order` | entier de `-100` à `100` | `0` | Place dans la chaîne : les plus petits passent en premier. Le premier effet reçoit 0, chaque nouvel effet se place après les autres. |
| Calcul | `calculation` | choix : Actuel (`current`), Avant la 3.9 (`before_3_9`) | Actuel | Calcul de cinq effets (Pixelate, Halftone, Kaleidoscope, FeedbackZoom, ChromaticAberration), montré seulement pour eux : current (les formes gardent leurs proportions dans une image large) ou before_3_9 (étirées). Un projet d'avant la 3.9 garde before_3_9, pour montrer la même image. |

## Effet d'image (shader) (PostProcessNode)

Un effet appliqué à toute l'image : flou, kaléidoscope, vieille télé… Les entrées changent avec l'effet choisi : voir [les effets d'image](effets-image.md).

> **Astuce.** Pour enchaîner plusieurs effets, crée plusieurs nœuds et règle leur ordre dans la Chaîne d'effets.

### Entrées du nœud Effet d'image (shader)

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Force | `strength` | `0.8` | `0` à `1` | Force de l'effet Vignette (réglage de l'effet d'office). |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume ou éteint l'effet. |

### Réglages du nœud Effet d'image (shader)

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Effet | `compositor` | effet | `Vignette` | Effet choisi. |
| Allumé | `enabled` | case | coché | La même chose que l'entrée `enabled`, sous forme de case. |
| Ordre | `order` | entier de `-100` à `100` | `0` | Place dans la chaîne : les plus petits passent en premier. Le premier effet reçoit 0, chaque nouvel effet se place après les autres. |
| Calcul | `calculation` | choix : Actuel (`current`), Avant la 3.9 (`before_3_9`) | Actuel | Calcul de cinq effets (Pixelate, Halftone, Kaleidoscope, FeedbackZoom, ChromaticAberration), montré seulement pour eux : current (les formes gardent leurs proportions dans une image large) ou before_3_9 (étirées). Un projet d'avant la 3.9 garde before_3_9, pour montrer la même image. |
