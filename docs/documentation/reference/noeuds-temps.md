# Nœuds : l'horloge

Catégorie **Base** du menu **Créer un nœud**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [Horloge](#horloge-roottimenode).

## Horloge (RootTimeNode)

L'horloge du projet. Il n'y en a qu'une, nommée `time`, que l'on ne supprime pas. Quand un morceau joue, elle suit le morceau. Elle donne le temps et le tempo à tous les autres nœuds.

> **Astuce.** Relie `total` à une entrée `rotation.y` pour une rotation lente, `beatFrac` à une taille pour un effet de battement.

### Entrées du nœud Horloge

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Tempo (BPM) | `bpm` | `120` | libre | Tempo en battements par minute. La barre de la Timeline règle la même valeur. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Horloge

| Sortie | Nom technique | Rôle |
|---|---|---|
| Battements | `beat` | Nombre de battements écoulés, avec la partie décimale. |
| Place dans le battement | `beatFrac` | Position dans le battement en cours, de 0 à 1. |
| Durée de l'image | `dt` | Durée de l'image, en secondes (au plus 0,1). |
| Temps total | `total` | Temps écoulé depuis le début, en secondes. |
