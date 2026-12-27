# Nœuds : les calculs

Catégorie **Math** du menu **Create Node**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [MapperNode](#mappernode), [MathNode](#mathnode), [MixerNode](#mixernode).

## MapperNode

Change une plage de valeurs en une autre : 0..1 en 20..60, par exemple.

### Entrées de MapperNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `curve` | `0` | `0` à `1` | Courbe : linear (droite), smooth (douce aux deux bouts), exponential (lente puis rapide), logarithmic (rapide puis lente). L'entrée du même nom reçoit le numéro du choix, de 0 à 3. |
| `in` | `0` | `0` à `1` | Valeur reçue. |
| `in_max` | `1` | `0` à `2` | Fin de la plage reçue. |
| `in_min` | `0` | `0` à `1` | Début de la plage reçue. |
| `out_max` | `1` | `0` à `2` | Fin de la plage rendue. |
| `out_min` | `0` | `0` à `1` | Début de la plage rendue. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de MapperNode

| Sortie | Rôle |
|---|---|
| `out` | Valeur changée d'échelle. |

### Réglages de MapperNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `curve` | Curve | choix : `linear`, `smooth`, `exponential`, `logarithmic` | `linear` | Courbe : linear (droite), smooth (douce aux deux bouts), exponential (lente puis rapide), logarithmic (rapide puis lente). L'entrée du même nom reçoit le numéro du choix, de 0 à 3. |
| `clamp` | Clamp | case | coché | Garde le résultat dans la plage rendue. |

## MathNode

Une opération entre deux ou trois valeurs.

> **Astuce.** `multiply` avec `b` fixe sert à changer d'échelle ; `noise` donne un mouvement irrégulier.

### Entrées de MathNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `a` | `0` | `0` à `1` | Première valeur. |
| `b` | `0` | `0` à `1` | Deuxième valeur. |
| `operation` | `0` | `0` à `1` | Calcul : add (a+b), subtract (a-b), multiply (a×b), divide (a/b, 0 si b vaut 0), modulo (reste), power (a puissance b), min, max, abs (sans le signe), clamp (a gardé entre b et t), lerp (de a à b selon t), smoothstep (t adouci), sin, cos, noise (bruit de a, de fréquence b, entre -1 et 1). L'entrée du même nom reçoit le numéro du choix, à partir de 0. La liste ne suit pas l'entrée : si tu changes l'entrée, c'est elle qui compte. |
| `t` | `0` | `0` à `1` | Troisième valeur : dosage de lerp et smoothstep, borne haute de clamp. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de MathNode

| Sortie | Rôle |
|---|---|
| `out` | Résultat. |

### Réglages de MathNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `operation` | Operation | choix : `add`, `subtract`, `multiply`, `divide`, `modulo`, `power`, `min`, `max`, `abs`, `clamp`, `lerp`, `smoothstep`, `sin`, `cos`, `noise` | `add` | Calcul : add (a+b), subtract (a-b), multiply (a×b), divide (a/b, 0 si b vaut 0), modulo (reste), power (a puissance b), min, max, abs (sans le signe), clamp (a gardé entre b et t), lerp (de a à b selon t), smoothstep (t adouci), sin, cos, noise (bruit de a, de fréquence b, entre -1 et 1). L'entrée du même nom reçoit le numéro du choix, à partir de 0. La liste ne suit pas l'entrée : si tu changes l'entrée, c'est elle qui compte. |

## MixerNode

Réunit quatre valeurs en une.

### Entrées de MixerNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `in_1` | `0` | `0` à `1` | Valeur 1. |
| `in_2` | `0` | `0` à `1` | Valeur 2. |
| `in_3` | `0` | `0` à `1` | Valeur 3. |
| `in_4` | `0` | `0` à `1` | Valeur 4. |
| `mode` | `0` | `0` à `1` | Calcul : average (moyenne), max, min, sum (somme), weighted (moyenne avec poids). L'entrée du même nom reçoit le numéro du choix, de 0 à 4. |
| `w_1` | `1` | `0` à `2` | Poids de la valeur 1, pour weighted. |
| `w_2` | `1` | `0` à `2` | Poids de la valeur 2, pour weighted. |
| `w_3` | `1` | `0` à `2` | Poids de la valeur 3, pour weighted. |
| `w_4` | `1` | `0` à `2` | Poids de la valeur 4, pour weighted. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de MixerNode

| Sortie | Rôle |
|---|---|
| `out` | Résultat. |

### Réglages de MixerNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `mode` | Mode | choix : `average`, `max`, `min`, `sum`, `weighted` | `average` | Calcul : average (moyenne), max, min, sum (somme), weighted (moyenne avec poids). L'entrée du même nom reçoit le numéro du choix, de 0 à 4. |
