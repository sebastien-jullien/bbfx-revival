# Nœuds : le lieu, le ciel et la brume

Catégorie **Environnement** du menu **Créer un nœud**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [Brume](#brume-fognode), [Ciel](#ciel-skyboxnode), [Lieu](#lieu-environmentnode).

## Brume (FogNode)

De l'air dans l'image : un brouillard qui cache les objets lointains, une brume au sol, des faisceaux visibles. Voir [la brume](../guide/rendu.md#la-brume).

### Entrées du nœud Brume

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Couleur : bleu | `color.b` | `0.5` | `0` à `1` | Bleu de la couleur, de 0 à 1. |
| Couleur : vert | `color.g` | `0.5` | `0` à `1` | Vert de la couleur, de 0 à 1. |
| Couleur : rouge | `color.r` | `0.5` | `0` à `1` | Rouge de la couleur, de 0 à 1. |
| Densité | `density` | `0.001` | `0` à `0.1` | Épaisseur, pour exp et exp2. |
| Dérive | `drift` | `1` | `0` à `10` | Vitesse de la brume. |
| Poussière | `dust` | `1` | `0` à `4` | Force des faisceaux de lumière dans l'air. Rendu à grande dynamique seulement. |
| Fin | `end` | `500` | `0` à `5000` | Distance où il cache tout, pour linear. |
| Nappe au sol | `ground` | `0` | `0` à `0.2` | Brume posée au sol. Rendu à grande dynamique seulement. |
| Hauteur de la nappe | `ground_height` | `8` | `0.5` à `80` | Hauteur de cette brume. |
| Volutes | `patches` | `0.7` | `0` à `1` | D'une couche régulière (0) à des lambeaux séparés (1). |
| Début | `start` | `50` | `0` à `1000` | Distance où il commence, pour linear. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages du nœud Brume

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Sorte de brume | `fog_type` | choix : Aucune (`none`), Linéaire (`linear`), Exponentielle (`exp`), Exponentielle forte (`exp2`) | Aucune | Genre : none (aucun brouillard, le choix d'office), linear (entre `start` et `end`), exp (elle épaissit régulièrement) et exp2 (claire de près, puis vite épaisse). |
| Couleur | `color` | couleur | `0.5 0.5 0.5 1` | Couleur du brouillard. |
| Densité | `density` | nombre de `0` à `0.1` | `0.001` | Épaisseur, pour exp et exp2. |
| Début | `start` | nombre de `0` à `1000` | `50` | Distance où il commence, pour linear. |
| Fin | `end` | nombre de `0` à `5000` | `500` | Distance où il cache tout, pour linear. |
| Nappe au sol | `ground` | nombre de `0` à `0.2` | `0` | Brume posée au sol. Rendu à grande dynamique seulement. |
| Hauteur de la nappe | `ground_height` | nombre de `0.5` à `80` | `8` | Hauteur de cette brume. |
| Volutes | `patches` | nombre de `0` à `1` | `0.7` | D'une couche régulière (0) à des lambeaux séparés (1). |
| Dérive | `drift` | nombre de `0` à `10` | `1` | Vitesse de la brume. |
| Poussière | `dust` | nombre de `0` à `4` | `1` | Force des faisceaux de lumière dans l'air. Rendu à grande dynamique seulement. |

## Ciel (SkyboxNode)

Le fond de la scène : une couleur, un dégradé ou un ciel complet.

### Entrées du nœud Ciel

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Rotation | `rotation` | `0` | `0` à `1` | Rotation du ciel autour de l'axe vertical, en degrés. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages du nœud Ciel

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Sorte de ciel | `sky_type` | choix : Images du ciel (`skybox`), Couleur (`color`), Dégradé (`gradient`) | Couleur | Genre de fond : color (couleur unie), gradient (un dégradé, de `bg_color` au zénith jusqu'à une teinte quatre fois plus sombre sous les pieds), skybox (ciel). |
| Couleur du fond | `bg_color` | couleur | `0.05 0.05 0.1 1` | Couleur du fond. |
| Matière | `material` | texte | `BBFx/StormySkyBox` | Matière du ciel, pour skybox : voir [les ciels livrés](ressources.md#pour-le-ciel). |

## Lieu (EnvironmentNode)

Un lieu autour de la scène : il l'éclaire, se reflète dans les matières et peut poser un sol. Voir [éclairer avec un lieu](../guide/rendu.md#éclairer-avec-un-lieu).

> **Astuce.** Sans ce nœud, un studio neutre éclaire les matières `Matter/…`. Ajoute-le pour choisir le lieu, ses reflets et sa force.

### Entrées du nœud Lieu

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Lumière ambiante : bleu | `ambient.b` | `0.035` | `0` à `1` | Bleu de cette lumière, de 0 à 1. |
| Lumière ambiante : vert | `ambient.g` | `0.03` | `0` à `1` | Vert de cette lumière, de 0 à 1. |
| Lumière ambiante : rouge | `ambient.r` | `0.03` | `0` à `1` | Rouge de cette lumière, de 0 à 1. |
| Fond | `background` | `0` | `0` à `2` | Montre le lieu derrière la scène. 0 = caché. |
| Flou du fond | `background_blur` | `0.35` | `0` à `1` | Flou de ce fond. |
| Brillant du sol | `floor_gloss` | `1` | `0` à `2` | Poli du sol : 0 = mat, 1 = celui de la matière, 2 = parfaitement lisse. |
| Hauteur du sol | `floor_height` | `-20` | `-200` à `200` | Hauteur du sol. |
| Reflet du sol | `floor_mirror` | `1` | `0` à `1` | Force du reflet de la scène dans le sol. |
| Relief du sol | `floor_relief` | `1` | `0` à `3` | Force de ses bosses. |
| Taille du sol | `floor_size` | `400` | `20` à `2000` | Distance où le sol se fond dans le noir. |
| Rotation | `rotation` | `0` | `-360` à `360` | Fait tourner le lieu, en degrés. |
| Force | `strength` | `1` | `0` à `4` | Force de sa lumière. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages du nœud Lieu

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Alentours | `surroundings` | choix : Aucun (`none`), Studio, boîte à lumière (`studio_softbox`), Studio, néons (`studio_neon`), Studio, contre-jour (`studio_rim`), Studio, crépuscule (`studio_dusk`), Ciel en feu (`burning_sky`), Ville et rivière, la nuit (`city_river_night`), Désert, la nuit (`desert_night`), Église gothique (`gothic_church`), Nuit sans lune (`moonless_night`), Studio photo (`photo_studio`), Petit studio (`small_studio`), Venise, coucher de soleil (`venice_sunset`) | Studio, boîte à lumière | Le lieu. |
| Force | `strength` | nombre de `0` à `4` | `1` | Force de sa lumière. |
| Rotation | `rotation` | nombre de `-360` à `360` | `0` | Fait tourner le lieu, en degrés. |
| Lumière ambiante | `ambient` | couleur | `0.03 0.03 0.035 1` | Lumière égale, ajoutée partout. |
| Fond | `background` | nombre de `0` à `2` | `0` | Montre le lieu derrière la scène. 0 = caché. |
| Flou du fond | `background_blur` | nombre de `0` à `1` | `0.35` | Flou de ce fond. |
| Sol | `floor` | choix : Aucun (`none`), `Armor Plates`, `Beetle`, `Black Marble`, `Black Mirror`, `Brushed Steel`, `Candy Blue`, `Carbon Fiber`, `Chrome`, `Circuits`, `City Windows`, `Clear Glass`, `Copper`, `Embers`, `Glossy Red`, `Gold`, `Hammered Bronze`, `Ice`, `Light Bands`, `Matte Black`, `Neon Cyan`, `Neon Magenta`, `Obsidian`, `Pearl`, `Polished Concrete`, `Rock`, `Ruby Glass`, `Rusted Iron`, `Soap Bubble`, `Wet Asphalt`, `White Ceramic`, `White Marble` | Aucun | Matière du sol. none = pas de sol. |
| Hauteur du sol | `floor_height` | nombre de `-200` à `200` | `-20` | Hauteur du sol. |
| Taille du sol | `floor_size` | nombre de `20` à `2000` | `400` | Distance où le sol se fond dans le noir. |
| Reflet du sol | `floor_mirror` | nombre de `0` à `1` | `1` | Force du reflet de la scène dans le sol. |
| Brillant du sol | `floor_gloss` | nombre de `0` à `2` | `1` | Poli du sol : 0 = mat, 1 = celui de la matière, 2 = parfaitement lisse. |
| Relief du sol | `floor_relief` | nombre de `0` à `3` | `1` | Force de ses bosses. |
| Éclats du sol | `floor_shine` | choix : À leur place (`in_place`), Décalés (`shifted`) | À leur place | Où le sol montre les éclats des lampes : in_place (à leur place) ou shifted (un peu à côté). Un projet d'avant la 3.9 garde shifted, pour montrer la même image. |
