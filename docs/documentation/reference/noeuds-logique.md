# Nœuds : la logique

Catégorie **Logic** du menu **Create Node**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [AccumulatorNode](#accumulatornode), [LuaAnimationNode](#luaanimationnode), [SubgraphNode](#subgraphnode).

## AccumulatorNode

Ajoute `delta` à un total à chaque image. Sert à compter ou à faire avancer une valeur sans fin.

> **Astuce.** `delta` est ajouté par image, pas par seconde : multiplie-le par `dt` dans un MathNode pour une vitesse constante.

### Entrées de AccumulatorNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `delta` | `0` | `0` à `1` | Quantité ajoutée à chaque image. |
| `max` | `0` | `0` à `1` | Borne haute. |
| `min` | `0` | `0` à `1` | Borne basse. Les bornes n'agissent que si `max` est plus grand que `min`. |
| `reset` | `0` | `0` à `1` | Le passage de 0 à 1 remet le total à `min`, ou à 0 s'il n'y a pas de bornes. |
| `wrap` | `0` | `0` à `1` | Au-dessus de 0,5, le total repart à l'autre borne ; sinon il s'arrête à la borne. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de AccumulatorNode

| Sortie | Rôle |
|---|---|
| `sum` | Total courant. |

## LuaAnimationNode

Un nœud dont tu écris le calcul en Lua, directement dans l'Inspector (zone « Lua Source », bouton Apply). Dans un projet reçu, son code [attend ton accord](../guide/projets.md#un-projet-reçu-de-quelquun-dautre).

> **Astuce.** Le code reçoit le nœud : `local v = node:getInput("in"):getValue()` puis `node:getOutput("out"):setValue(v * 2)`.

### Entrées de LuaAnimationNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `entity` | aucun lien | lien | Lien vers un objet, que ton code retrouve avec `node:getTargetSceneNode()`. S'il y en a plusieurs, le code tourne une fois pour chacun. |
| `in` | `0` | `0` à `1` | Valeur mise à la disposition du script. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de LuaAnimationNode

| Sortie | Rôle |
|---|---|
| `out` | Valeur écrite par le script. |

## SubgraphNode

Un point de passage : recopie `in` dans `out`. Sert à garder un graphe lisible ou à préparer un point de branchement.

### Entrées de SubgraphNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `entity` | aucun lien | lien | Sans effet sur ce nœud : laisse-la libre. |
| `in` | `0` | `0` à `1` | Valeur reçue. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de SubgraphNode

| Sortie | Rôle |
|---|---|
| `out` | La même valeur. |
