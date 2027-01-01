# Nœuds : les calculs

Catégorie **Calcul** du menu **Créer un nœud**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [Calcul](#calcul-mathnode), [Conversion de plage](#conversion-de-plage-mappernode), [Mélangeur](#mélangeur-mixernode).

## Calcul (MathNode)

Une opération entre deux ou trois valeurs.

> **Astuce.** `multiply` avec `b` fixe sert à changer d'échelle ; `noise` donne un mouvement irrégulier.

### Entrées du nœud Calcul

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| A | `a` | `0` | `0` à `1` | Première valeur. |
| B | `b` | `0` | `0` à `1` | Deuxième valeur. |
| Opération | `operation` | `0` | `0` à `1` | Calcul : add (a+b), subtract (a-b), multiply (a×b), divide (a/b, 0 si b vaut 0), modulo (reste), power (a puissance b), min, max, abs (sans le signe), clamp (a gardé entre b et t), lerp (de a à b selon t), smoothstep (t adouci), sin, cos, noise (bruit de a, de fréquence b, entre -1 et 1). L'entrée du même nom reçoit le numéro du choix, à partir de 0. La liste et l'entrée se suivent : changer l'une change l'autre. |
| Dosage | `t` | `0` | `0` à `1` | Troisième valeur : dosage de lerp et smoothstep, borne haute de clamp. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Calcul

| Sortie | Nom technique | Rôle |
|---|---|---|
| Sortie | `out` | Résultat. |

### Réglages du nœud Calcul

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Opération | `operation` | choix : Addition (`add`), Soustraction (`subtract`), Multiplication (`multiply`), Division (`divide`), Modulo (`modulo`), Puissance (`power`), Minimum (`min`), Maximum (`max`), Valeur absolue (`abs`), Borner (`clamp`), Mélange (`lerp`), Mélange doux (`smoothstep`), Sinus (`sin`), Cosinus (`cos`), Bruit (`noise`) | Addition | Calcul : add (a+b), subtract (a-b), multiply (a×b), divide (a/b, 0 si b vaut 0), modulo (reste), power (a puissance b), min, max, abs (sans le signe), clamp (a gardé entre b et t), lerp (de a à b selon t), smoothstep (t adouci), sin, cos, noise (bruit de a, de fréquence b, entre -1 et 1). L'entrée du même nom reçoit le numéro du choix, à partir de 0. La liste et l'entrée se suivent : changer l'une change l'autre. |

## Conversion de plage (MapperNode)

Change une plage de valeurs en une autre : 0..1 en 20..60, par exemple.

### Entrées du nœud Conversion de plage

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Courbe | `curve` | `0` | `0` à `1` | Courbe : linear (droite), smooth (douce aux deux bouts), exponential (lente puis rapide), logarithmic (rapide puis lente). L'entrée du même nom reçoit le numéro du choix, de 0 à 3. |
| Entrée | `in` | `0` | `0` à `1` | Valeur reçue. |
| Entrée : maximum | `in_max` | `1` | `0` à `2` | Fin de la plage reçue. |
| Entrée : minimum | `in_min` | `0` | `0` à `1` | Début de la plage reçue. |
| Sortie : maximum | `out_max` | `1` | `0` à `2` | Fin de la plage rendue. |
| Sortie : minimum | `out_min` | `0` | `0` à `1` | Début de la plage rendue. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Conversion de plage

| Sortie | Nom technique | Rôle |
|---|---|---|
| Sortie | `out` | Valeur changée d'échelle. |

### Réglages du nœud Conversion de plage

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Courbe | `curve` | choix : Linéaire (`linear`), Douce (`smooth`), Exponentielle (`exponential`), Logarithmique (`logarithmic`) | Linéaire | Courbe : linear (droite), smooth (douce aux deux bouts), exponential (lente puis rapide), logarithmic (rapide puis lente). L'entrée du même nom reçoit le numéro du choix, de 0 à 3. |
| Borner | `clamp` | case | coché | Garde le résultat dans la plage rendue. Décochée, la courbe continue au-delà, dans le même sens. |

## Mélangeur (MixerNode)

Réunit quatre valeurs en une.

### Entrées du nœud Mélangeur

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Entrée 1 | `in_1` | `0` | `0` à `1` | Valeur 1. |
| Entrée 2 | `in_2` | `0` | `0` à `1` | Valeur 2. |
| Entrée 3 | `in_3` | `0` | `0` à `1` | Valeur 3. |
| Entrée 4 | `in_4` | `0` | `0` à `1` | Valeur 4. |
| Mode | `mode` | `0` | `0` à `1` | Calcul : average (moyenne), max, min, sum (somme), weighted (moyenne avec poids). L'entrée du même nom reçoit le numéro du choix, de 0 à 4. |
| Poids 1 | `w_1` | `1` | `0` à `2` | Poids de la valeur 1, pour weighted. |
| Poids 2 | `w_2` | `1` | `0` à `2` | Poids de la valeur 2, pour weighted. |
| Poids 3 | `w_3` | `1` | `0` à `2` | Poids de la valeur 3, pour weighted. |
| Poids 4 | `w_4` | `1` | `0` à `2` | Poids de la valeur 4, pour weighted. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Mélangeur

| Sortie | Nom technique | Rôle |
|---|---|---|
| Sortie | `out` | Résultat. |

### Réglages du nœud Mélangeur

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Mode | `mode` | choix : Moyenne (`average`), Maximum (`max`), Minimum (`min`), Somme (`sum`), Moyenne pondérée (`weighted`) | Moyenne | Calcul : average (moyenne), max, min, sum (somme), weighted (moyenne avec poids). L'entrée du même nom reçoit le numéro du choix, de 0 à 4. |
