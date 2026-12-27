# Nœuds : les effets d'image

Catégorie **PostProcess** du menu **Create Node**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [CompositorNode](#compositornode), [PostProcessNode](#postprocessnode).

## CompositorNode

L'ancien nom du PostProcessNode, gardé pour les projets existants. Mêmes réglages et même résultat.

### Entrées de CompositorNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `strength` | `0.8` | `0` à `1` | Force de l'effet Vignette (réglage de l'effet d'office). |
| `enabled` | `1` | `0` ou `1` | Allume ou éteint l'effet. |

### Réglages de CompositorNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `compositor` | Effect | effet | `Vignette` | Effet choisi. |
| `enabled` | Enabled | case | coché | La même chose que l'entrée `enabled`, sous forme de case. |
| `order` | Order | entier de `-100` à `100` | `0` | Place dans la chaîne : les plus petits passent en premier. |

## PostProcessNode

Un effet appliqué à toute l'image : flou, kaléidoscope, vieille télé… Les entrées changent avec l'effet choisi : voir [les effets d'image](effets-image.md).

> **Astuce.** Pour enchaîner plusieurs effets, crée plusieurs nœuds et règle leur ordre dans le Compositor Stack.

### Entrées de PostProcessNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `strength` | `0.8` | `0` à `1` | Force de l'effet Vignette (réglage de l'effet d'office). |
| `enabled` | `1` | `0` ou `1` | Allume ou éteint l'effet. |

### Réglages de PostProcessNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `compositor` | Effect | effet | `Vignette` | Effet choisi. |
| `enabled` | Enabled | case | coché | La même chose que l'entrée `enabled`, sous forme de case. |
| `order` | Order | entier de `-100` à `100` | `0` | Place dans la chaîne : les plus petits passent en premier. |
