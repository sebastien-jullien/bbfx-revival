# Nœuds : la logique

Catégorie **Logique** du menu **Créer un nœud**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [Accumulateur](#accumulateur-accumulatornode), [Code Lua](#code-lua-luaanimationnode), [Sous-graphe](#sous-graphe-subgraphnode).

## Accumulateur (AccumulatorNode)

Ajoute `delta` à un total à chaque image. Sert à compter ou à faire avancer une valeur sans fin.

> **Astuce.** `delta` est ajouté par image, pas par seconde : multiplie-le par `dt` dans un MathNode pour une vitesse constante.

### Entrées du nœud Accumulateur

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Ajout | `delta` | `0` | `0` à `1` | Quantité ajoutée à chaque image. |
| Maximum | `max` | `0` | `0` à `1` | Borne haute. |
| Minimum | `min` | `0` | `0` à `1` | Borne basse. Les bornes n'agissent que si `max` est plus grand que `min`. |
| Remise à zéro | `reset` | `0` | `0` à `1` | Le passage de 0 à 1 remet le total à `min`, ou à 0 s'il n'y a pas de bornes. |
| Recommencer | `wrap` | `0` | `0` à `1` | Au-dessus de 0,5, le total repart à l'autre borne ; sinon il s'arrête à la borne. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Accumulateur

| Sortie | Nom technique | Rôle |
|---|---|---|
| Total | `sum` | Total courant. |

## Code Lua (LuaAnimationNode)

Un nœud dont tu écris le calcul en Lua, directement dans l'Inspecteur. **Appliquer** met le calcul en marche. Dans un projet reçu, son code [attend ton accord](../guide/projets.md#un-projet-reçu-de-quelquun-dautre).

> **Astuce.** Le code reçoit le nœud : `local v = node:getInput("in"):getValue()` puis `node:getOutput("out"):setValue(v * 2)`.

### Entrées du nœud Code Lua

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Objet | `entity` | aucun lien | lien | Lien vers un objet, que ton code retrouve avec `node:getTargetSceneNode()`. S'il y en a plusieurs, un code qui appelle cette fonction tourne une fois pour chacun. |
| Entrée | `in` | `0` | `0` à `1` | Valeur mise à la disposition du script. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Code Lua

| Sortie | Nom technique | Rôle |
|---|---|---|
| Sortie | `out` | Valeur écrite par le script. |

## Sous-graphe (SubgraphNode)

Un point de passage : recopie `in` dans `out`. Sert à garder un graphe lisible ou à préparer un point de branchement.

### Entrées du nœud Sous-graphe

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Objet | `entity` | aucun lien | lien | Sans effet sur ce nœud : laisse-la libre. |
| Entrée | `in` | `0` | `0` à `1` | Valeur reçue. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Sous-graphe

| Sortie | Nom technique | Rôle |
|---|---|---|
| Sortie | `out` | La même valeur. |
