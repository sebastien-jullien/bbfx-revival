# Nœuds : le lieu, le ciel et la brume

Catégorie **Environment** du menu **Create Node**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [EnvironmentNode](#environmentnode), [FogNode](#fognode), [SkyboxNode](#skyboxnode).

## EnvironmentNode

Un lieu autour de la scène : il l'éclaire, se reflète dans les matières et peut poser un sol. Voir [éclairer avec un lieu](../guide/rendu.md#éclairer-avec-un-lieu).

> **Astuce.** Sans ce nœud, un studio neutre éclaire les matières `Matter/…`. Ajoute-le pour choisir le lieu, ses reflets et sa force.

### Entrées de EnvironmentNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `ambient.b` | `0.035` | `0` à `1` | Bleu de cette lumière, de 0 à 1. |
| `ambient.g` | `0.03` | `0` à `1` | Vert de cette lumière, de 0 à 1. |
| `ambient.r` | `0.03` | `0` à `1` | Rouge de cette lumière, de 0 à 1. |
| `background` | `0` | `0` à `2` | Montre le lieu derrière la scène. 0 = caché. |
| `background_blur` | `0.35` | `0` à `1` | Flou de ce fond. |
| `floor_gloss` | `1` | `0` à `2` | Poli du sol : 0 = mat, 1 = celui de la matière, 2 = parfaitement lisse. |
| `floor_height` | `-20` | `-200` à `200` | Hauteur du sol. |
| `floor_mirror` | `1` | `0` à `1` | Force du reflet de la scène dans le sol. |
| `floor_relief` | `1` | `0` à `3` | Force de ses bosses. |
| `floor_size` | `400` | `20` à `2000` | Distance où le sol se fond dans le noir. |
| `rotation` | `0` | `-360` à `360` | Fait tourner le lieu, en degrés. |
| `strength` | `1` | `0` à `4` | Force de sa lumière. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages de EnvironmentNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `surroundings` | Surroundings | choix : `none`, `studio_softbox`, `studio_neon`, `studio_rim`, `studio_dusk`, `burning_sky`, `city_river_night`, `desert_night`, `gothic_church`, `moonless_night`, `photo_studio`, `small_studio`, `venice_sunset` | `studio_softbox` | Le lieu. |
| `strength` | Strength | nombre de `0` à `4` | `1` | Force de sa lumière. |
| `rotation` | Rotation | nombre de `-360` à `360` | `0` | Fait tourner le lieu, en degrés. |
| `ambient` | Ambient | couleur | `0.03 0.03 0.035 1` | Lumière égale, ajoutée partout. |
| `background` | Background | nombre de `0` à `2` | `0` | Montre le lieu derrière la scène. 0 = caché. |
| `background_blur` | Background blur | nombre de `0` à `1` | `0.35` | Flou de ce fond. |
| `floor` | Floor | choix : `none`, `Armor Plates`, `Beetle`, `Black Marble`, `Black Mirror`, `Brushed Steel`, `Candy Blue`, `Carbon Fiber`, `Chrome`, `Circuits`, `City Windows`, `Clear Glass`, `Copper`, `Embers`, `Glossy Red`, `Gold`, `Hammered Bronze`, `Ice`, `Light Bands`, `Matte Black`, `Neon Cyan`, `Neon Magenta`, `Obsidian`, `Pearl`, `Polished Concrete`, `Rock`, `Ruby Glass`, `Rusted Iron`, `Soap Bubble`, `Wet Asphalt`, `White Ceramic`, `White Marble` | `none` | Matière du sol. none = pas de sol. |
| `floor_height` | Floor height | nombre de `-200` à `200` | `-20` | Hauteur du sol. |
| `floor_size` | Floor size | nombre de `20` à `2000` | `400` | Distance où le sol se fond dans le noir. |
| `floor_mirror` | Floor mirror | nombre de `0` à `1` | `1` | Force du reflet de la scène dans le sol. |
| `floor_gloss` | Floor gloss | nombre de `0` à `2` | `1` | Poli du sol : 0 = mat, 1 = celui de la matière, 2 = parfaitement lisse. |
| `floor_relief` | Floor relief | nombre de `0` à `3` | `1` | Force de ses bosses. |

## FogNode

De l'air dans l'image : un brouillard qui cache les objets lointains, une brume au sol, des faisceaux visibles. Voir [la brume](../guide/rendu.md#la-brume).

### Entrées de FogNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `color.b` | `0.5` | `0` à `1` | Bleu de la couleur, de 0 à 1. |
| `color.g` | `0.5` | `0` à `1` | Vert de la couleur, de 0 à 1. |
| `color.r` | `0.5` | `0` à `1` | Rouge de la couleur, de 0 à 1. |
| `density` | `0.001` | `0` à `0.1` | Épaisseur, pour exp et exp2. |
| `drift` | `1` | `0` à `10` | Vitesse de la brume. |
| `dust` | `1` | `0` à `4` | Force des faisceaux de lumière dans l'air. Rendu à grande dynamique seulement. |
| `end` | `500` | `0` à `5000` | Distance où il cache tout, pour linear. |
| `ground` | `0` | `0` à `0.2` | Brume posée au sol. Rendu à grande dynamique seulement. |
| `ground_height` | `8` | `0.5` à `80` | Hauteur de cette brume. |
| `patches` | `0.7` | `0` à `1` | D'une couche régulière (0) à des lambeaux séparés (1). |
| `start` | `50` | `0` à `1000` | Distance où il commence, pour linear. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages de FogNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `fog_type` | Type | choix : `none`, `linear`, `exp`, `exp2` | `none` | Genre : none (aucun brouillard, le choix d'office), linear (entre `start` et `end`), exp et exp2 (de plus en plus dense). |
| `color` | Color | couleur | `0.5 0.5 0.5 1` | Couleur du brouillard. |
| `density` | Density | nombre de `0` à `0.1` | `0.001` | Épaisseur, pour exp et exp2. |
| `start` | Start | nombre de `0` à `1000` | `50` | Distance où il commence, pour linear. |
| `end` | End | nombre de `0` à `5000` | `500` | Distance où il cache tout, pour linear. |
| `ground` | Ground mist | nombre de `0` à `0.2` | `0` | Brume posée au sol. Rendu à grande dynamique seulement. |
| `ground_height` | Mist height | nombre de `0.5` à `80` | `8` | Hauteur de cette brume. |
| `patches` | Patches | nombre de `0` à `1` | `0.7` | D'une couche régulière (0) à des lambeaux séparés (1). |
| `drift` | Drift | nombre de `0` à `10` | `1` | Vitesse de la brume. |
| `dust` | Dust | nombre de `0` à `4` | `1` | Force des faisceaux de lumière dans l'air. Rendu à grande dynamique seulement. |

## SkyboxNode

Le fond de la scène : une couleur, un dégradé ou un ciel complet.

### Entrées de SkyboxNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `rotation` | `0` | `0` à `1` | Rotation du ciel autour de l'axe vertical, en degrés. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages de SkyboxNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `sky_type` | Type | choix : `skybox`, `color`, `gradient` | `color` | Genre de fond : color (couleur unie), gradient (un dégradé, de `bg_color` au zénith jusqu'à une teinte quatre fois plus sombre sous les pieds), skybox (ciel). |
| `bg_color` | Background | couleur | `0.05 0.05 0.1 1` | Couleur du fond. |
| `material` | Skybox Material | texte | `BBFx/StormySkyBox` | Matière du ciel, pour skybox : voir [les ciels livrés](ressources.md#pour-le-ciel). |
