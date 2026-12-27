# Nœuds : la scène

Catégorie **Scene** du menu **Create Node**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [BillboardLayerNode](#billboardlayernode), [CameraNode](#cameranode), [FullscreenOverlayNode](#fullscreenoverlaynode), [GpuParticleNode](#gpuparticlenode), [LightNode](#lightnode), [LightRigNode](#lightrignode), [MaterialAnimNode](#materialanimnode), [MaterialBridgeNode](#materialbridgenode), [MaterialNode](#materialnode), [MultiTextureBankNode](#multitexturebanknode), [ParticleNode](#particlenode), [RibbonNode](#ribbonnode), [SceneNode](#scenenode), [SceneObjectNode](#sceneobjectnode), [SculptNode](#sculptnode), [ShotNode](#shotnode), [SwarmNode](#swarmnode), [TextNode](#textnode), [TextureCycleNode](#texturecyclenode), [TextureNode](#texturenode), [TextureSetNode](#texturesetnode).

## BillboardLayerNode

Un panneau plat dans la scène 3D, qui peut rester tourné vers la caméra.

### Entrées de BillboardLayerNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `alpha` | `1` | `0` à `2` | Opacité : 1 = opaque, 0 = invisible. |
| `material_source` | aucun lien | lien | Lien vers un nœud qui produit une matière ou une texture : son résultat est affiché ici. |
| `position.x` | `0` | `-100` à `100` | Position sur l'axe horizontal. |
| `position.y` | `0` | `-100` à `100` | Position en hauteur. |
| `position.z` | `0` | `-100` à `100` | Position en profondeur (positif = vers la caméra). |
| `rotation.x` | `0` | `-6.283` à `6.283` | Rotation autour de l'axe horizontal, en radians. Demande **Face Camera** décoché. |
| `rotation.y` | `0` | `-6.283` à `6.283` | Rotation autour de l'axe vertical, en radians. Demande **Face Camera** décoché. |
| `rotation.z` | `0` | `-6.283` à `6.283` | Rotation autour de l'axe de profondeur, en radians (1,57 = un quart de tour). Demande **Face Camera** décoché. |
| `scale.x` | `1` | `0` à `2` | Largeur, multipliée par `width` (1 = `width`). |
| `scale.y` | `1` | `0` à `2` | Hauteur, multipliée par `height` (1 = `height`). |
| `scale.z` | `1` | `0` à `2` | Taille en profondeur. |
| `visible` | `1` | `0` à `2` | Affiche (1) ou cache (0). |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de BillboardLayerNode

| Sortie | Rôle |
|---|---|
| `entity` | Lien à relier à un MaterialBridgeNode. |

### Réglages de BillboardLayerNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `material` | Material | matière | `BaseWhite` | Matière affichée quand `material_source` n'est pas relié. |
| `width` | Width | nombre de `1` à `4096` | `720` | Largeur du panneau, en unités de la scène. D'office, il déborde de la vue : mets par exemple 60, et 48 pour **Height**. |
| `height` | Height | nombre de `1` à `4096` | `576` | Hauteur du panneau, en unités de la scène. |
| `face_camera` | Face Camera | case | coché | Le panneau reste tourné vers la caméra. Décoche-la pour que les entrées `rotation` agissent. |

## CameraNode

Une caméra animée. Elle n'agit que si **View > Use Editor Camera** est décoché.

> **Astuce.** Pour un mouvement avec un début et une fin, prends plutôt un [ShotNode](#shotnode).

### Entrées de CameraNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `crane_amplitude` | `60` | `0` à `500` | Hauteur de la montée et de la descente, pour crane. |
| `crane_radius` | `200` | `1` à `1000` | Distance à ce qu'elle regarde, pour crane. |
| `crane_speed` | `0.6` | `0` à `3` | Vitesse du mouvement, pour crane. |
| `damping` | `0.01` | `0` à `1` | Retard du suivi, pour track : 0 = colle à l'objet. Le retard ne se voit qu'à partir de 0,9 environ ; à 1, la caméra ne suit plus. |
| `dolly_speed` | `4` | `0` à `10` | Vitesse du dolly_zoom. |
| `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| `fly_speed` | `10` | `0` à `50` | Vitesse d'avance, en unités par seconde, pour fly_through. |
| `fov` | `45` | `10` à `120` | Angle de vue, en degrés : petit = zoom, grand = grand-angle. |
| `orbit_height` | `40` | `-200` à `200` | Hauteur, pour orbit et shake. |
| `orbit_radius` | `220` | `1` à `1000` | Distance à ce qu'elle regarde, pour orbit et shake. Un objet fait environ 80 de large. |
| `orbit_speed` | `0.5` | `0` à `5` | Vitesse de rotation, pour orbit et shake, en radians par seconde : à 0,5, un tour prend environ 13 secondes. |
| `shake_intensity` | `0` | `0` à `1` | Force du tremblement, pour shake. À 0, la caméra tourne sans trembler. |
| `track_distance` | `200` | `1` à `1000` | Distance gardée derrière l'objet suivi, pour track. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages de CameraNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `mode` | Mode | choix : `orbit`, `fly_through`, `shake`, `dolly_zoom`, `track`, `crane` | `orbit` | Mouvement : orbit (tourne autour), fly_through (traverse), shake (tremble), dolly_zoom (avance et recule), track (suit un objet), crane (tourne en montant et descendant). |
| `fov` | FOV | nombre de `10` à `120` | `45` | Angle de vue, en degrés : petit = zoom, grand = grand-angle. |
| `look_at` | Look At | choix : `object`, `scene` | `object` | Ce que la caméra regarde : object (le milieu du premier objet visible) ou scene (le centre de la scène). |
| `orbit_radius` | Radius | nombre de `1` à `1000` | `220` | Distance à ce qu'elle regarde, pour orbit et shake. Un objet fait environ 80 de large. |
| `orbit_speed` | Speed | nombre de `0` à `5` | `0.5` | Vitesse de rotation, pour orbit et shake, en radians par seconde : à 0,5, un tour prend environ 13 secondes. |
| `orbit_height` | Height | nombre de `-200` à `200` | `40` | Hauteur, pour orbit et shake. |
| `fly_speed` | Fly Speed | nombre de `0` à `50` | `10` | Vitesse d'avance, en unités par seconde, pour fly_through. |
| `fly_axis` | Fly Axis | entier de `0` à `2` | `2` | Axe de la traversée : 0 = X, 1 = Y, 2 = Z. |
| `shake_intensity` | Shake | nombre de `0` à `1` | `0` | Force du tremblement, pour shake. À 0, la caméra tourne sans trembler. |
| `dolly_speed` | Dolly Speed | nombre de `0` à `10` | `4` | Vitesse du dolly_zoom. |
| `target_distance` | Target Dist | nombre de `1` à `1000` | `250` | Distance moyenne, pour dolly_zoom : la caméra va de la moitié à une fois et demie. |
| `damping` | Damping | nombre de `0` à `1` | `0.01` | Retard du suivi, pour track : 0 = colle à l'objet. Le retard ne se voit qu'à partir de 0,9 environ ; à 1, la caméra ne suit plus. |
| `track_distance` | Track Distance | nombre de `1` à `1000` | `200` | Distance gardée derrière l'objet suivi, pour track. |
| `crane_radius` | Crane Radius | nombre de `1` à `1000` | `200` | Distance à ce qu'elle regarde, pour crane. |
| `crane_amplitude` | Crane Amp | nombre de `0` à `500` | `60` | Hauteur de la montée et de la descente, pour crane. |
| `crane_speed` | Crane Speed | nombre de `0` à `3` | `0.6` | Vitesse du mouvement, pour crane. |
| `transition_time` | Trans Time | nombre de `0.1` à `10` | `1` | Durée du passage d'un mode à l'autre, en secondes. |

## FullscreenOverlayNode

Affiche une matière, une texture ou une vidéo sur tout l'écran, par-dessus la scène 3D.

### Entrées de FullscreenOverlayNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `alpha` | `1` | `0` à `2` | Opacité : 1 = opaque, 0 = invisible. |
| `distance` | `100` | `0.5` à `2000` | Avec camera_locked : ce qui est plus près que cette distance cache l'image. |
| `material_source` | aucun lien | lien | Lien vers un nœud qui produit une matière ou une texture : son résultat est affiché ici. |
| `size` | `1` | `0.01` à `4` | Avec camera_locked : taille de l'image. 1 = toute la vue. |
| `visible` | `1` | `0` à `2` | Affiche (1) ou cache (0). |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de FullscreenOverlayNode

| Sortie | Rôle |
|---|---|
| `entity` | Lien à relier à un MaterialBridgeNode. |

### Réglages de FullscreenOverlayNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `material` | Material | matière | `BaseWhite` | Matière affichée quand `material_source` n'est pas relié. D'office, tout l'écran devient blanc : relie une image ou choisis une matière. Seules ses textures se voient : une couleur unie donne du blanc. |
| `mode` | Mode | choix : `screen_aligned`, `camera_locked` | `screen_aligned` | Position : screen_aligned (devant tout) ou camera_locked (suit la caméra, à une vraie distance). |
| `distance` | Distance | nombre de `0.5` à `2000` | `100` | Avec camera_locked : ce qui est plus près que cette distance cache l'image. |
| `size` | Size | nombre de `0.01` à `4` | `1` | Avec camera_locked : taille de l'image. 1 = toute la vue. |

## GpuParticleNode

Jusqu'à 500 000 particules, calculées par la carte graphique : fumée, étincelles, galaxie, ou une forme qui se compose et se défait. Voir [les particules par centaines de milliers](../guide/essaims-formes.md#des-particules-par-centaines-de-milliers).

### Entrées de GpuParticleNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `birth_size` | `40` | `0` à `400` | Taille de cet endroit. |
| `blow` | `0` | `0` à `1` | Chaque montée les souffle au loin : relie une grosse caisse. |
| `blow_force` | `60` | `0` à `400` | Force de ce souffle. |
| `color.b` | `1` | `0` à `1` | Bleu de la couleur, de 0 à 1. |
| `color.g` | `0.7` | `0` à `1` | Vert de la couleur, de 0 à 1. |
| `color.r` | `0.4` | `0` à `1` | Rouge de la couleur, de 0 à 1. |
| `drag` | `1` | `0` à `10` | Freinage : plus haut = elles s'arrêtent plus vite. |
| `flow` | `8` | `0` à `100` | Force d'un courant qui les emporte comme de la fumée. |
| `flow_size` | `30` | `1` à `200` | Taille des tourbillons de ce courant. |
| `flow_speed` | `0.3` | `0` à `4` | Vitesse à laquelle ce courant change. |
| `glow` | `1` | `0` à `10` | Force de leur lumière. |
| `grain` | `0.35` | `0.01` à `10` | Taille d'une particule. |
| `gravity` | `0` | `-100` à `100` | Les fait tomber. Négatif : les fait monter. |
| `hold` | `0.8` | `0` à `1` | Attache à la forme. 0 = elles s'échappent. |
| `life` | `4` | `0` à `30` | Durée de vie, en secondes. 0 = elles ne meurent jamais. |
| `opacity` | `0.6` | `0` à `1` | Opacité. |
| `passage` | `0` | `0` à `1` | Passage de la première forme (0) à la seconde (1). |
| `position.x` | `0` | `-100` à `100` | Position sur l'axe horizontal. |
| `position.y` | `0` | `-100` à `100` | Position en hauteur. |
| `position.z` | `0` | `-100` à `100` | Position en profondeur (positif = vers la caméra). |
| `pull` | `0` | `-100` à `100` | Les attire vers le centre. Négatif : les repousse. |
| `pull_to` | aucun lien | lien | Lien vers un objet : `pull` et `swirl` agissent autour de lui. |
| `rotation.x` | `0` | `-360` à `360` | Rotation autour de l'axe horizontal, en degrés. |
| `rotation.y` | `0` | `-360` à `360` | Rotation autour de l'axe vertical, en degrés. |
| `rotation.z` | `0` | `-360` à `360` | Rotation autour de l'axe de profondeur, en degrés. |
| `second.b` | `0.6` | `0` à `1` | Bleu de la seconde couleur, de 0 à 1. |
| `second.g` | `0.3` | `0` à `1` | Vert de la seconde couleur, de 0 à 1. |
| `second.r` | `1` | `0` à `1` | Rouge de la seconde couleur, de 0 à 1. |
| `shape_size` | `60` | `1` à `500` | Taille des formes. |
| `sound` | `0` | `0` à `5` | Les particules grossissent avec le son, chacune avec sa note. |
| `source` | aucun lien | lien | Lien vers un objet : les particules naissent à sa place. |
| `speed` | `4` | `0` à `100` | Vitesse au départ. |
| `swirl` | `0` | `-100` à `100` | Les fait tourner autour du centre. Négatif : dans l'autre sens. |
| `trail` | `0` | `0` à `0.5` | Les étire le long de leur chemin, en secondes. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de GpuParticleNode

| Sortie | Rôle |
|---|---|
| `entity` | L'ensemble des particules, à relier aux nœuds qui suivent un objet. |

### Réglages de GpuParticleNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `count` | Particles | entier de `100` à `500000` | `100000` | Nombre de particules. |
| `birth` | Born from | choix : `point`, `sphere`, `ring`, `disc`, `box`, `shape`, `spiral` | `sphere` | Endroit où elles naissent : point, sphere, ring (anneau), disc (disque), box (boîte), shape (la première forme) ou spiral (galaxie). |
| `birth_size` | Birth size | nombre de `0` à `400` | `40` | Taille de cet endroit. |
| `life` | Life | nombre de `0` à `30` | `4` | Durée de vie, en secondes. 0 = elles ne meurent jamais. |
| `speed` | Speed | nombre de `0` à `100` | `4` | Vitesse au départ. |
| `shape` | Shape | choix : `none`, `model`, `text`, `picture` | `none` | Forme sur laquelle elles se rassemblent : model (un objet), text (un mot) ou picture (une image). none = aucune. |
| `second_shape` | Second shape | choix : `none`, `model`, `text`, `picture` | `none` | Forme où elles vont quand `passage` monte. |
| `model` | Model | objet 3D | `knot.mesh` | Objet de la première forme. |
| `second_model` | Second model | objet 3D | `sphere.mesh` | Objet de la seconde forme. |
| `words` | Text | texte | `BBFX` | Mot formé avec `text`. |
| `font` | Font | texte | `Anton-Regular.ttf` | Police du mot : une police du pack, ou le chemin d'un fichier .ttf ou .otf. |
| `shape_picture` | Shape picture | texture | (vide) | Image formée avec `picture` : les particules occupent ses parties claires. |
| `shape_size` | Shape size | nombre de `1` à `500` | `60` | Taille des formes. |
| `passage` | Passage | nombre de `0` à `1` | `0` | Passage de la première forme (0) à la seconde (1). |
| `hold` | Hold | nombre de `0` à `1` | `0.8` | Attache à la forme. 0 = elles s'échappent. |
| `flow` | Flow | nombre de `0` à `100` | `8` | Force d'un courant qui les emporte comme de la fumée. |
| `flow_size` | Flow size | nombre de `1` à `200` | `30` | Taille des tourbillons de ce courant. |
| `flow_speed` | Flow speed | nombre de `0` à `4` | `0.3` | Vitesse à laquelle ce courant change. |
| `swirl` | Swirl | nombre de `-100` à `100` | `0` | Les fait tourner autour du centre. Négatif : dans l'autre sens. |
| `pull` | Pull | nombre de `-100` à `100` | `0` | Les attire vers le centre. Négatif : les repousse. |
| `gravity` | Gravity | nombre de `-100` à `100` | `0` | Les fait tomber. Négatif : les fait monter. |
| `blow` | Blow | nombre de `0` à `1` | `0` | Chaque montée les souffle au loin : relie une grosse caisse. |
| `blow_force` | Blow force | nombre de `0` à `400` | `60` | Force de ce souffle. |
| `drag` | Drag | nombre de `0` à `10` | `1` | Freinage : plus haut = elles s'arrêtent plus vite. |
| `grain` | Grain | nombre de `0.01` à `10` | `0.35` | Taille d'une particule. |
| `trail` | Trail | nombre de `0` à `0.5` | `0` | Les étire le long de leur chemin, en secondes. |
| `look` | Look | choix : `light`, `dust`, `beads` | `light` | light (elles s'additionnent, comme la lumière), dust (elles recouvrent, comme la poussière) ou beads (petites billes éclairées). |
| `color_by` | Color by | choix : `age`, `speed`, `shape`, `chance` | `age` | Ce qui fait passer de la première couleur à la seconde : age, speed (vitesse) ou chance (hasard). shape prend les couleurs de la forme. |
| `color` | Color | couleur | `0.4 0.7 1 1` | Couleur. |
| `second` | Second color | couleur | `1 0.3 0.6 1` | Seconde couleur. |
| `glow` | Glow | nombre de `0` à `10` | `1` | Force de leur lumière. |
| `opacity` | Opacity | nombre de `0` à `1` | `0.6` | Opacité. |
| `sound` | Sound | nombre de `0` à `5` | `0` | Les particules grossissent avec le son, chacune avec sa note. |
| `drawn` | Particles drawn | entier de `0` à `1` | *(lecture seule)* | Nombre de particules dessinées en ce moment. |

## LightNode

Une lampe. Voir [les lumières](../guide/lumieres.md).

> **Astuce.** Une lampe neuve est presque au centre de la scène, souvent à l'intérieur de l'objet. Mets par exemple `position.x` à 60, `position.y` à 80 et `position.z` à 120.

### Entrées de LightNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `angle` | `45` | `1` à `160` | Pour un spot : largeur du faisceau, en degrés. |
| `beam` | `0` | `0` à `4` | Force du faisceau dans l'air. Rendu à grande dynamique seulement. |
| `diffuse.b` | `1` | `0` à `1` | Bleu de la lumière, de 0 à 1. |
| `diffuse.g` | `1` | `0` à `1` | Vert de la lumière, de 0 à 1. |
| `diffuse.r` | `1` | `0` à `1` | Rouge de la lumière, de 0 à 1. |
| `direction.x` | `0` | `0` à `1` | Direction d'un spot ou d'un soleil, sur l'axe horizontal. |
| `direction.y` | `-1` | `-1` à `2` | Direction d'un spot ou d'un soleil, en hauteur : -1 = vers le bas. |
| `direction.z` | `0` | `0` à `1` | Direction d'un spot ou d'un soleil, en profondeur. |
| `position.x` | `0` | `-100` à `100` | Position sur l'axe horizontal. |
| `position.y` | `10` | `-100` à `100` | Position en hauteur. |
| `position.z` | `0` | `-100` à `100` | Position en profondeur (positif = vers la caméra). |
| `power` | `1` | `0` à `10` | Puissance. |
| `reach` | `0` | `0` à `1000` | Distance où la lumière s'arrête. 0 = jamais. |
| `softness` | `0.333` | `0` à `1` | Pour un spot : d'un bord net à une lumière qui s'éteint depuis son centre. |
| `target` | aucun lien | lien | Lien vers un objet : la lampe le suit. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de LightNode

| Sortie | Rôle |
|---|---|
| `entity` | La lampe elle-même, par exemple pour l'entrée `projector` d'un objet. |

### Réglages de LightNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `light_type` | Type | choix : `point`, `directional`, `spot` | `point` | point (ampoule), directional (soleil ; sa position ne change rien) ou spot (projecteur). |
| `diffuse` | Diffuse | couleur | `1 1 1 1` | Couleur de la lumière. |
| `power` | Power | nombre de `0` à `10` | `1` | Puissance. |
| `angle` | Angle | nombre de `1` à `160` | `45` | Pour un spot : largeur du faisceau, en degrés. |
| `softness` | Softness | nombre de `0` à `1` | `0.333` | Pour un spot : d'un bord net à une lumière qui s'éteint depuis son centre. |
| `reach` | Reach | nombre de `0` à `1000` | `0` | Distance où la lumière s'arrête. 0 = jamais. |
| `shadow` | Shadow | case | décoché | Fait des ombres. Rendu à grande dynamique seulement : une lampe directional et quatre spot au plus. |
| `beam` | Beam | nombre de `0` à `4` | `0` | Force du faisceau dans l'air. Rendu à grande dynamique seulement. |
| `pattern` | Pattern | choix : `none`, `bars`, `dots`, `foliage`, `rose`, `spiral`, `rays` | `none` | Motif découpé dans un spot. Rendu à grande dynamique seulement. |

## LightRigNode

Une rampe de projecteurs, jusqu'à seize, qui balaient et s'allument tour à tour. Voir [une rampe de projecteurs](../guide/lumieres.md#une-rampe-de-projecteurs).

### Entrées de LightRigNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `angle` | `14` | `1` à `120` | Largeur de chaque faisceau, en degrés. |
| `beam` | `1` | `0` à `4` | Force du faisceau dans l'air. Rendu à grande dynamique seulement. |
| `chase` | `0` | `0` à `1` | 0 = toutes allumées, 1 = la lumière court de lampe en lampe. |
| `chase_width` | `0.35` | `0.05` à `1` | Largeur de cette lumière qui court. |
| `color.b` | `1` | `0` à `1` | Bleu de la couleur, de 0 à 1. |
| `color.g` | `0.6` | `0` à `1` | Vert de la couleur, de 0 à 1. |
| `color.r` | `0.2` | `0` à `1` | Rouge de la couleur, de 0 à 1. |
| `fan` | `0` | `-120` à `120` | Ouvre les faisceaux en éventail, de la première lampe à la dernière. |
| `gradient` | `1` | `0` à `1` | Dégradé de la première couleur à la seconde. 0 = toutes de la première. |
| `lamp_size` | `3` | `0` à `20` | Taille du point lumineux de chaque lampe. 0 = caché. |
| `pan` | `0` | `-180` à `180` | Orientation de gauche à droite, en degrés. |
| `phase` | `0` | `0` à `1` | S'ajoute à la vitesse : relie un LFO ou un séquenceur. |
| `position.x` | `0` | `-100` à `100` | Position sur l'axe horizontal. |
| `position.y` | `40` | `-100` à `100` | Position en hauteur. |
| `position.z` | `0` | `-100` à `100` | Position en profondeur (positif = vers la caméra). |
| `power` | `2` | `0` à `10` | Puissance. |
| `reach` | `160` | `1` à `1000` | Distance où la lumière s'arrête. |
| `second.b` | `0.6` | `0` à `1` | Bleu de la seconde couleur, de 0 à 1. |
| `second.g` | `0.2` | `0` à `1` | Vert de la seconde couleur, de 0 à 1. |
| `second.r` | `1` | `0` à `1` | Rouge de la seconde couleur, de 0 à 1. |
| `size` | `80` | `1` à `400` | Longueur de la ligne, largeur du cercle ou de la grille. |
| `softness` | `0.4` | `0` à `1` | Douceur du bord. |
| `speed` | `0.25` | `0` à `4` | Vitesse du balancement et de la course, en tours par battement. |
| `spread` | `1` | `0` à `4` | Décalage d'une lampe à la suivante. 0 = toutes font la même chose en même temps. |
| `sweep` | `0` | `0` à `90` | Amplitude du balancement, en degrés. |
| `target` | aucun lien | lien | Lien vers un objet : toutes les lampes le visent. |
| `tilt` | `0` | `-120` à `120` | Inclinaison : 0 = vers le bas, 90 = vers l'avant. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages de LightRigNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `layout` | Layout | choix : `line`, `circle`, `grid` | `line` | En ligne (line), en cercle (circle) ou en grille (grid). |
| `count` | Lamps | entier de `1` à `16` | `8` | Nombre de lampes. |
| `size` | Size | nombre de `1` à `400` | `80` | Longueur de la ligne, largeur du cercle ou de la grille. |
| `power` | Power | nombre de `0` à `10` | `2` | Puissance. |
| `color` | Color | couleur | `0.2 0.6 1 1` | Couleur. |
| `second` | Second color | couleur | `1 0.2 0.6 1` | Seconde couleur. |
| `gradient` | Gradient | nombre de `0` à `1` | `1` | Dégradé de la première couleur à la seconde. 0 = toutes de la première. |
| `angle` | Beam angle | nombre de `1` à `120` | `14` | Largeur de chaque faisceau, en degrés. |
| `softness` | Softness | nombre de `0` à `1` | `0.4` | Douceur du bord. |
| `reach` | Reach | nombre de `1` à `1000` | `160` | Distance où la lumière s'arrête. |
| `beam` | Beam | nombre de `0` à `4` | `1` | Force du faisceau dans l'air. Rendu à grande dynamique seulement. |
| `pattern` | Pattern | choix : `none`, `bars`, `dots`, `foliage`, `rose`, `spiral`, `rays` | `none` | Motif découpé dans chaque faisceau. Rendu à grande dynamique seulement. |
| `shadow` | Shadows | case | décoché | Les quatre premières lampes font des ombres. Rendu à grande dynamique seulement. |
| `pan` | Pan | nombre de `-180` à `180` | `0` | Orientation de gauche à droite, en degrés. |
| `tilt` | Tilt | nombre de `-120` à `120` | `0` | Inclinaison : 0 = vers le bas, 90 = vers l'avant. |
| `fan` | Fan | nombre de `-120` à `120` | `0` | Ouvre les faisceaux en éventail, de la première lampe à la dernière. |
| `sweep` | Sweep | nombre de `0` à `90` | `0` | Amplitude du balancement, en degrés. |
| `chase` | Chase | nombre de `0` à `1` | `0` | 0 = toutes allumées, 1 = la lumière court de lampe en lampe. |
| `chase_width` | Chase width | nombre de `0.05` à `1` | `0.35` | Largeur de cette lumière qui court. |
| `spread` | Offset per lamp | nombre de `0` à `4` | `1` | Décalage d'une lampe à la suivante. 0 = toutes font la même chose en même temps. |
| `speed` | Speed | nombre de `0` à `4` | `0.25` | Vitesse du balancement et de la course, en tours par battement. |
| `phase` | Phase | nombre de `0` à `1` | `0` | S'ajoute à la vitesse : relie un LFO ou un séquenceur. |
| `lamp_size` | Lamp size | nombre de `0` à `20` | `3` | Taille du point lumineux de chaque lampe. 0 = caché. |

## MaterialAnimNode

Fait défiler, tourner ou changer de taille la texture d'une matière, sur tous les objets 3D qui la portent. Il règle aussi sa transparence. La matière reprend son allure quand tu éteins ou supprimes le nœud.

> **Astuce.** Il n'agit pas sur la matière choisie dans **Material** d'un FullscreenOverlayNode ou d'un BillboardLayerNode : ils en affichent une copie.

### Entrées de MaterialAnimNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `alpha` | `1` | `0` à `2` | Opacité : 1 = opaque, 0 = invisible. |
| `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| `rotate_speed` | `0` | `0` à `1` | Vitesse de rotation, en radians par seconde. |
| `scroll_u_speed` | `0` | `0` à `1` | Vitesse de défilement horizontal : 1 = toute la largeur de la texture en une seconde. Une valeur négative inverse le sens. |
| `scroll_v_speed` | `0` | `0` à `1` | Vitesse de défilement vertical : 1 = toute la hauteur de la texture en une seconde. Une valeur négative inverse le sens. |
| `tex_scale_u` | `1` | `0` à `2` | Multiplie la taille horizontale de la texture. |
| `tex_scale_v` | `1` | `0` à `2` | Multiplie la taille verticale de la texture. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages de MaterialAnimNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `target_material` | Target Material | matière | (vide) | Matière à animer. |
| `layer_index` | Layer (TUS) Index | entier de `0` à `7` | `0` | Numéro de la couche de texture, à partir de 0. Si la matière n'a pas de texture à ce numéro, le nœud ne fait rien, pas même la transparence. |

## MaterialBridgeNode

Relie un nœud qui produit une image (vidéo, mélange, bruit, spectrogramme…) à un objet 3D, un panneau ou un plein écran.

### Entrées de MaterialBridgeNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `entity` | aucun lien | lien | Lien vers l'objet, le panneau ou le plein écran à habiller. |
| `material_source` | aucun lien | lien | Lien vers un nœud qui produit une matière ou une texture : son résultat est affiché ici. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages de MaterialBridgeNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `material_in` | Material (in, static) | texte | (vide) | Nom d'une matière ou d'une texture, quand `material_source` n'est pas relié. |
| `target_entity` | Target Entity (mirror) | texte | *(lecture seule)* | Les objets reliés, affichés pour information. |
| `lighting_mode` | Lighting | choix : `unlit`, `lit`, `emissive` | `unlit` | Éclairage d'une texture (bruit, spectrogramme, image en gris…) : unlit (image pure), lit (éclairée), emissive (brille dans le noir). Sans effet sur une vidéo ou un mélange, qui gardent leur propre éclairage. |

## MaterialNode

Pose une matière existante sur un objet 3D. Si plusieurs textures ou matières sont reliées au même objet, la dernière reliée l'emporte.

### Entrées de MaterialNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `color.b` | `0.8` | `0` à `1` | Bleu de la couleur, de 0 à 1. |
| `color.g` | `0.8` | `0` à `1` | Vert de la couleur, de 0 à 1. |
| `color.r` | `0.8` | `0` à `1` | Rouge de la couleur, de 0 à 1. |
| `entity` | aucun lien | lien | Lien vers un objet : relie la sortie `entity` d'un SceneObjectNode. Ne porte pas de nombre. |
| `film` | `0` | `0` à `1` | Couleurs qui glissent avec l'angle, comme l'huile ou le savon. |
| `glass` | `0` | `0` à `1` | Montre le lieu à travers l'objet. |
| `glow` | `0` | `0` à `30` | Lumière donnée par la matière. |
| `glow_color.b` | `1` | `0` à `1` | Bleu de cette lumière, de 0 à 1. |
| `glow_color.g` | `1` | `0` à `1` | Vert de cette lumière, de 0 à 1. |
| `glow_color.r` | `1` | `0` à `1` | Rouge de cette lumière, de 0 à 1. |
| `grain` | `10` | `0.5` à `60` | Taille des veines, des plaques ou des craquelures. |
| `metal` | `0` | `0` à `1` | 0 = pierre, plastique, verre. 1 = métal nu. |
| `opacity` | `1` | `0` à `1` | Montre la scène à travers l'objet : 1 = opaque. |
| `relief` | `1` | `0` à `3` | Profondeur apparente des bosses. |
| `roughness` | `0.5` | `0` à `1` | 0 = miroir, 1 = craie. |
| `tile_x` | `1` | `0.1` à `20` | Répétitions des images, en largeur. |
| `tile_y` | `1` | `0.1` à `20` | Répétitions des images, en hauteur. |
| `varnish` | `0` | `0` à `1` | Couche de vernis par-dessus. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages de MaterialNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `material` | Material | matière | (vide) | Matière à poser. Les réglages qui suivent n'agissent que sur les matières physiques `Matter/…`. |
| `target_entity` | Target Entity | texte | *(lecture seule)* | Les objets reliés, affichés pour information. |
| `color` | Color | couleur | `0.8 0.8 0.8 1` | Couleur de la matière. |
| `metal` | Metal | nombre de `0` à `1` | `0` | 0 = pierre, plastique, verre. 1 = métal nu. |
| `roughness` | Roughness | nombre de `0` à `1` | `0.5` | 0 = miroir, 1 = craie. |
| `relief` | Relief | nombre de `0` à `3` | `1` | Profondeur apparente des bosses. |
| `glow` | Glow | nombre de `0` à `30` | `0` | Lumière donnée par la matière. |
| `varnish` | Varnish | nombre de `0` à `1` | `0` | Couche de vernis par-dessus. |
| `film` | Film | nombre de `0` à `1` | `0` | Couleurs qui glissent avec l'angle, comme l'huile ou le savon. |
| `glass` | Glass | nombre de `0` à `1` | `0` | Montre le lieu à travers l'objet. |
| `opacity` | Opacity | nombre de `0` à `1` | `1` | Montre la scène à travers l'objet : 1 = opaque. |
| `grain` | Pattern size | nombre de `0.5` à `60` | `10` | Taille des veines, des plaques ou des craquelures. |
| `tile_x` | Tiles across | nombre de `0.1` à `20` | `1` | Répétitions des images, en largeur. |
| `tile_y` | Tiles up | nombre de `0.1` à `20` | `1` | Répétitions des images, en hauteur. |
| `glow_color` | Glow color | couleur | `1 1 1 1` | Couleur de cette lumière. |
| `color_picture` | Color picture | texture | (vide) | Image de la couleur. |
| `relief_picture` | Relief picture | texture | (vide) | Image du relief. |
| `parts_picture` | Parts picture | texture | (vide) | Image qui dit, point par point, l'ombre des creux, la rugosité et le métal. |
| `glow_picture` | Glow picture | texture | (vide) | Image de ce qui brille. |

## MultiTextureBankNode

Plusieurs bancs de 1 à 4 textures, dont on change d'un coup. Chaque place a sa sortie, à relier à un nœud qui prend une image.

> **Astuce.** Relie `slot_0` et `slot_1` à `tex_a_source` et `tex_b_source` d'un TextureBlendNode : changer de banc change les deux images à la fois.

### Entrées de MultiTextureBankNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| `goto_index` | `-1` | `-1` à `2` | Va à ce banc ; -1 = sans effet. |
| `next_preset` | `0` | `0` à `1` | Le passage de 0 à 1 passe au banc suivant. |
| `preset_index` | `0` | `0` à `1` | Numéro du banc choisi, à partir de 0. |
| `prev_preset` | `0` | `0` à `1` | Le passage de 0 à 1 revient au banc précédent. En mode random, il en tire un au hasard. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de MultiTextureBankNode

| Sortie | Rôle |
|---|---|
| `current_preset_index` | Numéro du banc en cours. |
| `slot_0` | Texture de la place 1, à relier à `material_source`, `tex_a_source`… Vaut 1 quand la place a une texture. |
| `slot_1` | Texture de la place 2, de la même façon. |
| `slot_2` | Texture de la place 3, de la même façon. |
| `slot_3` | Texture de la place 4, de la même façon. |

### Réglages de MultiTextureBankNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `presets` | Presets ('\|'-cols, ';'-rows) | texte | (vide) | Bancs séparés par `;`, textures d'un banc séparées par `\|`. Exemple : `a.jpg\|b.jpg;c.jpg\|d.jpg`. |
| `slot_count` | Slot Count | entier de `1` à `4` | `2` | Nombre de textures par banc. |
| `mode` | Mode | choix : `sequential`, `random`, `bpm_synced` | `sequential` | Ordre des bancs : sequential (à la suite), random (au hasard), bpm_synced (un banc par battement). |
| `slot_0_texture` | slot_0_texture | texte | *(lecture seule)* | Texture en cours dans la place 1. |
| `slot_1_texture` | slot_1_texture | texte | *(lecture seule)* | Texture en cours dans la place 2. |
| `slot_2_texture` | slot_2_texture | texte | *(lecture seule)* | Texture en cours dans la place 3. |
| `slot_3_texture` | slot_3_texture | texte | *(lecture seule)* | Texture en cours dans la place 4. |
| `texture_out` | Texture (out) | texte | *(lecture seule)* | Texture de la place 1, pour un lien parti d'une autre sortie. |

## ParticleNode

Un petit système de particules : fumée, feu, neige, étincelles… Pour de grandes quantités, prends un [GpuParticleNode](noeuds-scene.md#gpuparticlenode). Une entrée à -1 prend la valeur du modèle : voir [les particules](../guide/particules.md#les-régler-en-direct).

> **Astuce.** Pour un jet à chaque battement, relie l'`envelope` d'un BeatTriggerNode à un MapperNode, puis à `emission_rate`.

### Entrées de ParticleNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `color.a` | `-1` | `-1` à `2` | Opacité, de 0 à 1 ; -1 = celle du modèle. Règle aussi les trois couleurs, sinon les particules deviennent noires. |
| `color.b` | `-1` | `-1` à `2` | Bleu, de 0 à 1 ; -1 = couleur du modèle. Règle les trois couleurs ensemble : celles qui restent à -1 comptent pour 0. |
| `color.g` | `-1` | `-1` à `2` | Vert, de 0 à 1 ; -1 = couleur du modèle. |
| `color.r` | `-1` | `-1` à `2` | Rouge, de 0 à 1 ; -1 = couleur du modèle. |
| `emission_rate` | `-1` | `-1` à `2` | Particules émises par seconde ; -1 = débit du modèle, 0 = plus aucune nouvelle particule, sauf si `rate_zero` vaut `ignored`. |
| `entity` | aucun lien | lien | Lien vers un objet : relie la sortie `entity` d'un SceneObjectNode. Ne porte pas de nombre. |
| `lifetime` | `-1` | `-1` à `2` | Durée de vie de chaque particule, en secondes ; -1 = celle du modèle. |
| `particle_size` | `-1` | `-1` à `2` | Multiplie la taille des particules ; -1 = taille du modèle. |
| `position.x` | `0` | `-100` à `100` | Position sur l'axe horizontal. |
| `position.y` | `0` | `-100` à `100` | Position en hauteur. |
| `position.z` | `0` | `-100` à `100` | Position en profondeur (positif = vers la caméra). |
| `speed` | `1` | `0` à `2` | Vitesse du temps pour les particules : 0 = figées, 2 = deux fois plus vite. |
| `velocity` | `-1` | `-1` à `2` | Multiplie la vitesse de départ ; -1 = vitesse du modèle. |
| `enabled` | `1` | `0` ou `1` | Allume ou éteint le nœud. |

### Réglages de ParticleNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `template` | Template | particules | `Examples/Smoke` | Modèle de particules. |
| `enabled` | Enabled | case | coché | Allume ou éteint les particules. |
| `rate_zero` | Rate 0 | choix : `stops`, `ignored` | `stops` | Ce que fait `emission_rate` à 0 : stops (plus aucune nouvelle particule) ou ignored (le dernier débit continue). Un projet d'avant la 3.6.1 garde ignored, pour montrer la même image. |
| `target_entity` | Target Entity | texte | *(lecture seule)* | Les objets reliés, affichés pour information. |

## RibbonNode

Des rubans de lumière qui suivent un chemin, un objet ou des particules. Voir [des rubans](../guide/essaims-formes.md#des-rubans).

### Entrées de RibbonNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `color.b` | `1` | `0` à `1` | Bleu de la couleur, de 0 à 1. |
| `color.g` | `0.8` | `0` à `1` | Vert de la couleur, de 0 à 1. |
| `color.r` | `0.2` | `0` à `1` | Rouge de la couleur, de 0 à 1. |
| `follow` | aucun lien | lien | Lien vers un objet ou des particules : les rubans les suivent. |
| `glow` | `1.5` | `0` à `10` | Force de leur lumière. |
| `length` | `2` | `0.05` à `16` | Longueur, en battements, de la tête à la queue. |
| `opacity` | `0.8` | `0` à `1` | Opacité. |
| `position.x` | `0` | `-100` à `100` | Position sur l'axe horizontal. |
| `position.y` | `0` | `-100` à `100` | Position en hauteur. |
| `position.z` | `0` | `-100` à `100` | Position en profondeur (positif = vers la caméra). |
| `pulse` | `0` | `0` à `1` | Des grains de lumière courent le long des rubans. |
| `rotation.x` | `0` | `-360` à `360` | Rotation autour de l'axe horizontal, en degrés. |
| `rotation.y` | `0` | `-360` à `360` | Rotation autour de l'axe vertical, en degrés. |
| `rotation.z` | `0` | `-360` à `360` | Rotation autour de l'axe de profondeur, en degrés. |
| `second.b` | `0.7` | `0` à `1` | Bleu de la seconde couleur, de 0 à 1. |
| `second.g` | `0.2` | `0` à `1` | Vert de la seconde couleur, de 0 à 1. |
| `second.r` | `1` | `0` à `1` | Rouge de la seconde couleur, de 0 à 1. |
| `size` | `60` | `0.1` à `500` | Taille du chemin. |
| `sound` | `0` | `0` à `5` | Les rubans s'élargissent avec le son, chacun avec sa note. |
| `speed` | `0.25` | `-4` à `4` | Vitesse le long du chemin, en tours par battement. |
| `spread` | `0.35` | `0` à `2` | Écart entre les rubans. |
| `taper` | `1` | `0` à `1` | 1 = la queue finit en pointe, 0 = même largeur partout. |
| `width` | `0.8` | `0.01` à `200` | Largeur d'un ruban. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de RibbonNode

| Sortie | Rôle |
|---|---|
| `entity` | Les rubans eux-mêmes. |

### Réglages de RibbonNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `path` | Path | choix : `drift`, `knot`, `spiral`, `orbit`, `wave` | `drift` | Chemin suivi quand rien n'est relié à `follow` : drift (au fil de l'air), knot (nœud), spiral, orbit ou wave. |
| `count` | Ribbons | entier de `1` à `128` | `12` | Nombre de rubans. |
| `size` | Size | nombre de `0.1` à `500` | `60` | Taille du chemin. |
| `spread` | Spread | nombre de `0` à `2` | `0.35` | Écart entre les rubans. |
| `speed` | Speed | nombre de `-4` à `4` | `0.25` | Vitesse le long du chemin, en tours par battement. |
| `length` | Length | nombre de `0.05` à `16` | `2` | Longueur, en battements, de la tête à la queue. |
| `width` | Width | nombre de `0.01` à `200` | `0.8` | Largeur d'un ruban. |
| `taper` | Taper | nombre de `0` à `1` | `1` | 1 = la queue finit en pointe, 0 = même largeur partout. |
| `color` | Color | couleur | `0.2 0.8 1 1` | Couleur. |
| `second` | Second color | couleur | `1 0.2 0.7 1` | Seconde couleur. |
| `glow` | Glow | nombre de `0` à `10` | `1.5` | Force de leur lumière. |
| `opacity` | Opacity | nombre de `0` à `1` | `0.8` | Opacité. |
| `pulse` | Pulse | nombre de `0` à `1` | `0` | Des grains de lumière courent le long des rubans. |
| `sound` | Sound | nombre de `0` à `5` | `0` | Les rubans s'élargissent avec le son, chacun avec sa note. |

## SceneNode

Une scène : un monde à part, avec ses objets, ses lumières et sa caméra. Voir [les scènes](../guide/scenes-partition.md#créer-une-scène).

> **Astuce.** Ne le crée pas à la main : choisis des nœuds, puis clic droit, **Scene > Make a scene of the selection**.

### Entrées de SceneNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `activate` | `0` | `0` à `1` | Le passage de 0 à 1 met la scène à l'écran. |
| `mask_source` | aucun lien | lien | Lien vers un nœud qui donne une image ou une vidéo : ses parties sombres changent d'abord, avec la transition `mask`. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de SceneNode

| Sortie | Rôle |
|---|---|
| `active` | Vaut 1 quand la scène est à l'écran. |
| `beat` | Battements écoulés depuis son entrée. |
| `entered` | Vaut 1 pendant une image, quand la scène entre. |
| `presence` | Part de l'image prise par la scène, de 0 à 1. Change pendant une transition. |

### Réglages de SceneNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `transition` | Transition | choix : `cut`, `crossfade`, `fade_black`, `flash`, `wipe`, `zoom`, `glitch`, `mask` | `cut` | Façon d'entrer quand la scène est lancée à la main, par un pad ou par un lien. Une section de la partition a la sienne. |
| `beats` | Transition length (beats) | nombre de `0` à `32` | `2` | Durée de cette transition, en battements. |
| `mask` | Mask | texture | (vide) | Image de la transition `mask`. Vide : une tache d'encre part du centre. |
| `background` | Background | couleur | `0 0 0 1` | Couleur du fond. |

## SceneObjectNode

Un objet 3D dans la scène. C'est à lui que l'on relie les effets, les textures et les matières, par sa sortie `entity`.

> **Astuce.** À la création, l'objet est mis à une taille d'environ 40 unités, quel que soit son fichier.

### Entrées de SceneObjectNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `material_source` | aucun lien | lien | Lien vers une vidéo, une texture ou un mélange : il habille l'objet. |
| `mesh_source` | aucun lien | lien | Lien vers un nœud qui fabrique une forme : elle remplace `mesh_file`. |
| `picture_repeat` | `1` | `0.1` à `20` | Nombre de fois où l'image se répète. |
| `picture_size` | `0` | `0` à `500` | Taille de l'image projetée ou enroulée. 0 = celle de l'objet. |
| `position.x` | `0` | `-100` à `100` | Position sur l'axe horizontal. |
| `position.y` | `0` | `-100` à `100` | Position en hauteur. |
| `position.z` | `0` | `-100` à `100` | Position en profondeur (positif = vers la caméra). |
| `projector` | aucun lien | lien | Lien vers un objet ou une lampe : l'image projetée part de là. |
| `rotation.x` | `0` | `-360` à `360` | Rotation autour de l'axe horizontal, en degrés. |
| `rotation.y` | `0` | `-360` à `360` | Rotation autour de l'axe vertical, en degrés. |
| `rotation.z` | `0` | `-360` à `360` | Rotation autour de l'axe de profondeur, en degrés. |
| `scale.x` | calculée selon l'objet | libre | Taille sur l'axe horizontal (1 = taille du fichier). Si l'une des trois tailles est nulle ou négative, les trois sont ignorées. |
| `scale.y` | calculée selon l'objet | libre | Taille en hauteur. |
| `scale.z` | calculée selon l'objet | libre | Taille en profondeur. |
| `screen` | `1.2` | `0` à `10` | Lumière de l'image : 0 = peinte sur l'objet, plus haut = il brille comme un écran. |
| `visible` | `1` | `0` à `2` | Affiche ou cache l'objet. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de SceneObjectNode

| Sortie | Rôle |
|---|---|
| `entity` | L'objet lui-même, à relier aux nœuds qui agissent sur lui. |

### Réglages de SceneObjectNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `mesh_file` | Mesh | objet 3D | `geosphere4500.mesh` | Fichier 3D affiché. |
| `material` | Material | matière | (vide) | Matière posée sur l'objet ; vide = celle du fichier. |
| `visible` | Visible | case | coché | Affiche ou cache l'objet. |
| `parent_node` | Parent | texte | (vide) | Nom de l'objet auquel celui-ci est attaché. L'écrire ici ne suffit pas : attache l'objet dans [la liste des objets](../guide/objets-3d.md#la-liste-des-objets). |
| `picture_part` | Picture on part | entier de `0` à `32` | `0` | Partie de l'objet qui reçoit l'image : 0 = tout l'objet, 1, 2… = cette partie seulement, comme l'écran d'une télévision. |
| `picture_place` | Picture on | choix : `model`, `projected`, `wrapped` | `model` | Pose de l'image : model (comme le veut le fichier 3D), projected (projetée, comme par un projecteur) ou wrapped (enroulée autour). |
| `picture_size` | Picture size | nombre de `0` à `500` | `0` | Taille de l'image projetée ou enroulée. 0 = celle de l'objet. |
| `picture_repeat` | Picture repeat | nombre de `0.1` à `20` | `1` | Nombre de fois où l'image se répète. |
| `screen` | Screen light | nombre de `0` à `10` | `1.2` | Lumière de l'image : 0 = peinte sur l'objet, plus haut = il brille comme un écran. |

## SculptNode

Une forme calculée, qui n'existe dans aucun fichier : gouttes de métal, corail, fractale. Voir [des formes sculptées](../guide/essaims-formes.md#des-formes-sculptées).

> **Astuce.** C'est le nœud le plus lourd. Si l'image ralentit, baisse `quality`.

### Entrées de SculptNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `detail` | `0.5` | `0` à `1` | Finesse de la découpe. |
| `form` | `0.3` | `0` à `1` | Change la forme : épaisseur, torsion, ouverture. |
| `glow` | `1` | `0` à `10` | Multiplie la lumière de la matière. |
| `gradient` | `0` | `0` à `1` | Donne la seconde couleur aux creux. |
| `hits` | `0` | `0` à `1` | La forme saute à chaque grosse caisse. |
| `material_source` | aucun lien | lien | Lien vers un nœud qui produit une matière ou une texture : son résultat est affiché ici. |
| `melting` | `0.5` | `0` à `1` | Fait fondre les gouttes les unes dans les autres. |
| `position.x` | `0` | `-100` à `100` | Position sur l'axe horizontal. |
| `position.y` | `0` | `-100` à `100` | Position en hauteur. |
| `position.z` | `0` | `-100` à `100` | Position en profondeur (positif = vers la caméra). |
| `quality` | `0.6` | `0.1` à `1` | Précision du dessin : plus bas = plus rapide, moins exact. |
| `rotation.x` | `0` | `-360` à `360` | Rotation autour de l'axe horizontal, en degrés. |
| `rotation.y` | `0` | `-360` à `360` | Rotation autour de l'axe vertical, en degrés. |
| `rotation.z` | `0` | `-360` à `360` | Rotation autour de l'axe de profondeur, en degrés. |
| `screen` | `0` | `0` à `10` | Lumière de l'image reliée : 0 = peinte sur la forme, plus haut = elle brille comme un écran. |
| `second.b` | `0.1` | `0` à `1` | Bleu de la seconde couleur, de 0 à 1. |
| `second.g` | `0.35` | `0` à `1` | Vert de la seconde couleur, de 0 à 1. |
| `second.r` | `1` | `0` à `1` | Rouge de la seconde couleur, de 0 à 1. |
| `size` | `60` | `0.1` à `1000` | Taille. |
| `sound` | `0` | `0` à `3` | La forme gonfle avec la musique, note par note. |
| `speed` | `1` | `-8` à `8` | Vitesse de son propre mouvement, calé sur le tempo. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de SculptNode

| Sortie | Rôle |
|---|---|
| `entity` | La forme elle-même. |

### Réglages de SculptNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `shape` | Shape | choix : `drops`, `spikes`, `maze`, `knot`, `tower`, `rings`, `lattice`, `coral`, `bulb`, `sponge`, `tunnel`, `gem` | `drops` | La forme : drops (gouttes), spikes (pointes), maze (labyrinthe), knot (nœud), tower (tour), rings (anneaux), lattice (treillis), coral (corail), bulb (bulbe), sponge (éponge), tunnel ou gem (pierre taillée). |
| `size` | Size | nombre de `0.1` à `1000` | `60` | Taille. |
| `form` | Form | nombre de `0` à `1` | `0.3` | Change la forme : épaisseur, torsion, ouverture. |
| `detail` | Detail | nombre de `0` à `1` | `0.5` | Finesse de la découpe. |
| `melting` | Melting | nombre de `0` à `1` | `0.5` | Fait fondre les gouttes les unes dans les autres. |
| `speed` | Speed | nombre de `-8` à `8` | `1` | Vitesse de son propre mouvement, calé sur le tempo. |
| `sound` | Sound | nombre de `0` à `3` | `0` | La forme gonfle avec la musique, note par note. |
| `hits` | Hits | nombre de `0` à `1` | `0` | La forme saute à chaque grosse caisse. |
| `material` | Material | matière | `Matter/Chrome` | Matière de la forme. |
| `screen` | Screen light | nombre de `0` à `10` | `0` | Lumière de l'image reliée : 0 = peinte sur la forme, plus haut = elle brille comme un écran. |
| `second` | Second color | couleur | `1 0.35 0.1 1` | Seconde couleur. |
| `gradient` | Gradient | nombre de `0` à `1` | `0` | Donne la seconde couleur aux creux. |
| `glow` | Glow | nombre de `0` à `10` | `1` | Multiplie la lumière de la matière. |
| `quality` | Quality | nombre de `0.1` à `1` | `0.6` | Précision du dessin : plus bas = plus rapide, moins exact. |

## ShotNode

Un plan de caméra : une place, un mouvement et une durée calée sur la musique. Voir [les plans](../guide/cameras.md#les-plans).

> **Astuce.** Place-toi dans la vue 3D, puis clique sur **Take this view** dans l'Inspector.

### Entrées de ShotNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `activate` | `0` | `0` à `1` | Au-dessus de 0,5, ce plan passe à l'image. |
| `angle` | `0` | `-360` à `360` | Angle de départ autour de ce point, en degrés. |
| `aperture` | `0` | `0` à `1` | Flou de ce qui est loin du point regardé. 0 = tout est net. |
| `beats` | `16` | `0.25` à `128` | Durée du mouvement, en battements. |
| `blend` | `0` | `0` à `32` | Durée du glissement depuis le plan d'avant, en battements. 0 = coupe nette. |
| `focus` | `0` | `-300` à `300` | Déplace le point net, devant ou derrière la cible. |
| `from.x` | `-80` | `-80` à `160` | Place au départ, sur l'axe horizontal. |
| `from.y` | `25` | `0` à `50` | Place au départ, en hauteur. |
| `from.z` | `140` | `0` à `280` | Place au départ, en profondeur. |
| `height` | `25` | `-500` à `500` | Hauteur au-dessus du point regardé. |
| `height_end` | `25` | `-500` à `500` | Hauteur à la fin, pour orbit et crane. |
| `lens` | `45` | `10` à `100` | Angle de vue vertical, en degrés : petit = rapproche, grand = montre plus large. |
| `lens_end` | `0` | `0` à `100` | Angle à la fin du mouvement. 0 = ne change pas. |
| `look.x` | `0` | `0` à `1` | Point regardé, sur l'axe horizontal. Avec une cible reliée : décalage par rapport à elle. |
| `look.y` | `0` | `0` à `1` | Point regardé, en hauteur. Avec une cible reliée : décalage par rapport à elle. |
| `look.z` | `0` | `0` à `1` | Point regardé, en profondeur. Avec une cible reliée : décalage par rapport à elle. |
| `punch` | `0` | `0` à `1` | Coup de zoom : relie une grosse caisse. Il revient tout seul. |
| `punch_fall` | `0.25` | `0.02` à `3` | Durée du retour, en secondes. |
| `punch_size` | `0.18` | `0` à `0.8` | Force d'un coup entier, en proportion de l'angle. |
| `radius` | `150` | `5` à `1000` | Distance au point regardé. |
| `roll` | `0` | `-180` à `180` | Penche l'horizon, en degrés. |
| `shake` | `0` | `0` à `1` | Secousse : relie une grosse caisse ou un niveau. |
| `shake_fall` | `0.35` | `0.02` à `3` | Durée du retour au calme, en secondes. |
| `shake_size` | `1.5` | `0` à `10` | Force d'une secousse entière, en degrés. |
| `shake_speed` | `14` | `1` à `40` | Vitesse du tremblement. |
| `shutter` | `0` | `0` à `1` | Flou de mouvement. |
| `target` | aucun lien | lien | Lien vers l'objet à regarder. |
| `to.x` | `80` | `0` à `160` | Place à l'arrivée, sur l'axe horizontal. |
| `to.y` | `25` | `0` à `50` | Place à l'arrivée, en hauteur. |
| `to.z` | `140` | `0` à `280` | Place à l'arrivée, en profondeur. |
| `turn` | `90` | `-720` à `720` | Degrés parcourus pendant le mouvement. |
| `wobble` | `0` | `0` à `1` | Fait bouger la caméra comme à la main. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de ShotNode

| Sortie | Rôle |
|---|---|
| `live` | Vaut 1 quand ce plan est à l'image. |
| `position.x` | Position sur l'axe horizontal. |
| `position.y` | Position en hauteur. |
| `position.z` | Position en profondeur (positif = vers la caméra). |

### Réglages de ShotNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `kind` | Shot | choix : `fixed`, `orbit`, `travel`, `crane`, `shoulder`, `top`, `path` | `orbit` | Le mouvement : fixed (fixe), orbit (tourne autour), travel (va d'un endroit à un autre), crane (monte ou descend), shoulder (à l'épaule), top (d'en haut) ou path (suit un chemin). |
| `lens` | Lens | nombre de `10` à `100` | `45` | Angle de vue vertical, en degrés : petit = rapproche, grand = montre plus large. |
| `lens_end` | Lens at end | nombre de `0` à `100` | `0` | Angle à la fin du mouvement. 0 = ne change pas. |
| `beats` | Length (beats) | nombre de `0.25` à `128` | `16` | Durée du mouvement, en battements. |
| `ease` | Pace | choix : `even`, `smooth`, `start slow`, `end slow` | `smooth` | Allure : even (régulière), smooth (douce aux deux bouts), start slow (départ lent), end slow (arrivée lente). |
| `after` | At the end | choix : `stay`, `again`, `back and forth`, `go on` | `stay` | À la fin : stay (reste là), again (recommence), back and forth (allers-retours), go on (continue). |
| `blend` | Glide (beats) | nombre de `0` à `32` | `0` | Durée du glissement depuis le plan d'avant, en battements. 0 = coupe nette. |
| `radius` | Distance | nombre de `5` à `1000` | `150` | Distance au point regardé. |
| `angle` | Angle | nombre de `-360` à `360` | `0` | Angle de départ autour de ce point, en degrés. |
| `turn` | Turn | nombre de `-720` à `720` | `90` | Degrés parcourus pendant le mouvement. |
| `height` | Height | nombre de `-500` à `500` | `25` | Hauteur au-dessus du point regardé. |
| `height_end` | Height at end | nombre de `-500` à `500` | `25` | Hauteur à la fin, pour orbit et crane. |
| `roll` | Tilt | nombre de `-180` à `180` | `0` | Penche l'horizon, en degrés. |
| `wobble` | Hand | nombre de `0` à `1` | `0` | Fait bouger la caméra comme à la main. |
| `avoid` | Stay out of objects | case | coché | Avance la caméra quand un objet allait l'avaler. |
| `punch` | Punch | nombre de `0` à `1` | `0` | Coup de zoom : relie une grosse caisse. Il revient tout seul. |
| `punch_size` | Punch size | nombre de `0` à `0.8` | `0.18` | Force d'un coup entier, en proportion de l'angle. |
| `punch_fall` | Punch return (s) | nombre de `0.02` à `3` | `0.25` | Durée du retour, en secondes. |
| `shake` | Shake | nombre de `0` à `1` | `0` | Secousse : relie une grosse caisse ou un niveau. |
| `shake_size` | Shake size | nombre de `0` à `10` | `1.5` | Force d'une secousse entière, en degrés. |
| `shake_speed` | Shake speed | nombre de `1` à `40` | `14` | Vitesse du tremblement. |
| `shake_fall` | Shake return (s) | nombre de `0.02` à `3` | `0.35` | Durée du retour au calme, en secondes. |
| `aperture` | Blur of the distance | nombre de `0` à `1` | `0` | Flou de ce qui est loin du point regardé. 0 = tout est net. |
| `focus` | Focus shift | nombre de `-300` à `300` | `0` | Déplace le point net, devant ou derrière la cible. |
| `shutter` | Motion blur | nombre de `0` à `1` | `0` | Flou de mouvement. |

## SwarmNode

Des milliers de copies d'un même objet, rangées en grille, en sphère, en tunnel ou en mot, qui bougent avec la musique. Voir [les essaims](../guide/essaims-formes.md#un-essaim).

> **Astuce.** Monte `sound` : chaque copie suit sa propre note, sans aucun lien.

### Entrées de SwarmNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `appeared` | `1` | `0` à `1` | Arrivée des copies, l'une après l'autre : 0 = aucune, 1 = toutes. |
| `burst` | `0` | `0` à `300` | Projette les copies loin du centre. |
| `color.b` | `1` | `0` à `1` | Bleu de la couleur, de 0 à 1. |
| `color.g` | `1` | `0` à `1` | Vert de la couleur, de 0 à 1. |
| `color.r` | `1` | `0` à `1` | Rouge de la couleur, de 0 à 1. |
| `copy_height` | `0` | `0` à `200` | Hauteur d'une copie au repos. 0 = les proportions de l'objet. |
| `copy_size` | `2` | `0.01` à `60` | Taille d'une copie. |
| `copy_turn.x` | `0` | `0` à `1` | Inclinaison de chaque copie autour de l'axe horizontal, en degrés. |
| `copy_turn.y` | `0` | `0` à `1` | Rotation de chaque copie autour de l'axe vertical, en degrés. |
| `copy_turn.z` | `0` | `0` à `1` | Rotation de chaque copie autour de l'axe de profondeur, en degrés. |
| `glow` | `1` | `0` à `10` | Lumière des copies : 1 = celle de la matière. Au-dessus, toute matière brille. |
| `glow_moves` | `0` | `0` à `10` | Allume les copies là où elles bougent. |
| `length` | `80` | `0` à `1000` | Hauteur de la spirale et de l'anneau, profondeur du tunnel. |
| `material_source` | aucun lien | lien | Lien vers un nœud qui produit une matière ou une texture : son résultat est affiché ici. |
| `noise` | `0` | `0` à `40` | Force d'un mouvement irrégulier. |
| `noise_size` | `20` | `1` à `200` | Largeur de ce mouvement. |
| `noise_speed` | `0.5` | `0` à `4` | Vitesse de ce mouvement. |
| `passage` | `0` | `0` à `1` | Passage de la première disposition (0) à la seconde (1). |
| `position.x` | `0` | `-100` à `100` | Position sur l'axe horizontal. |
| `position.y` | `0` | `-100` à `100` | Position en hauteur. |
| `position.z` | `0` | `-100` à `100` | Position en profondeur (positif = vers la caméra). |
| `rotation.x` | `0` | `-360` à `360` | Rotation autour de l'axe horizontal, en degrés. |
| `rotation.y` | `0` | `-360` à `360` | Rotation autour de l'axe vertical, en degrés. |
| `rotation.z` | `0` | `-360` à `360` | Rotation autour de l'axe de profondeur, en degrés. |
| `scale` | `1` | `0` à `10` | Taille de l'ensemble, copies comprises. |
| `screen` | `1.5` | `0` à `10` | Lumière de l'image reliée : 0 = peinte sur les copies, plus haut = elles brillent comme des écrans. |
| `second.b` | `1` | `0` à `1` | Bleu de la seconde couleur, de 0 à 1. |
| `second.g` | `1` | `0` à `1` | Vert de la seconde couleur, de 0 à 1. |
| `second.r` | `1` | `0` à `1` | Rouge de la seconde couleur, de 0 à 1. |
| `size` | `80` | `1` à `500` | Largeur de l'ensemble. |
| `sound` | `0` | `0` à `40` | Force du mouvement donné par le son. Chaque copie suit sa propre note. |
| `spin` | `0` | `-4` à `4` | Tours par battement de chaque copie sur elle-même. |
| `spin_offset` | `0` | `0` à `4` | Décalage entre la première copie et la dernière, en tours. |
| `spin_sound` | `0` | `0` à `2` | Rotation ajoutée par le son. |
| `turns` | `4` | `0.5` à `40` | Nombre de tours de la spirale. |
| `variety` | `0` | `0` à `1` | Différence de taille entre les copies. |
| `wave` | `0` | `0` à `40` | Force d'une vague qui traverse les copies. |
| `wave_repeats` | `2` | `0` à `20` | Nombre de vagues à la fois. |
| `wave_speed` | `0.5` | `-4` à `4` | Vagues par battement. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de SwarmNode

| Sortie | Rôle |
|---|---|
| `entity` | L'essaim lui-même, à relier aux nœuds qui agissent sur un objet. |

### Réglages de SwarmNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `mesh` | Model | objet 3D | `cube.mesh` | Objet copié. |
| `count` | Copies | entier de `1` à `20000` | `1024` | Nombre de copies. |
| `columns` | Per row | entier de `0` à `1000` | `0` | Copies par rangée, ou par tour. 0 = BBFx choisit. |
| `layout` | Layout | choix : `grid`, `wall`, `sphere`, `helix`, `tunnel`, `ring`, `cloud`, `model`, `text`, `picture` | `grid` | Disposition des copies. |
| `second_layout` | Second layout | choix : `grid`, `wall`, `sphere`, `helix`, `tunnel`, `ring`, `cloud`, `model`, `text`, `picture` | `sphere` | Disposition où vont les copies quand `passage` monte. |
| `passage` | Passage | nombre de `0` à `1` | `0` | Passage de la première disposition (0) à la seconde (1). |
| `size` | Size | nombre de `1` à `500` | `80` | Largeur de l'ensemble. |
| `length` | Length | nombre de `0` à `1000` | `80` | Hauteur de la spirale et de l'anneau, profondeur du tunnel. |
| `turns` | Turns | nombre de `0.5` à `40` | `4` | Nombre de tours de la spirale. |
| `surface` | Shape model | objet 3D | `knot.mesh` | Avec la disposition `model` : objet dont les copies couvrent la surface. |
| `words` | Text | texte | `BBFX` | Avec la disposition `text` : le mot que forment les copies. |
| `font` | Font | texte | `Anton-Regular.ttf` | Police du mot : une police du pack, ou le chemin d'un fichier .ttf ou .otf. |
| `shape_picture` | Shape picture | texture | (vide) | Avec la disposition `picture` : image dont les copies occupent les parties claires. |
| `scale` | Scale | nombre de `0` à `10` | `1` | Taille de l'ensemble, copies comprises. |
| `copy_size` | Copy size | nombre de `0.01` à `60` | `2` | Taille d'une copie. |
| `copy_height` | Copy height | nombre de `0` à `200` | `0` | Hauteur d'une copie au repos. 0 = les proportions de l'objet. |
| `variety` | Variety | nombre de `0` à `1` | `0` | Différence de taille entre les copies. |
| `spin` | Spin | nombre de `-4` à `4` | `0` | Tours par battement de chaque copie sur elle-même. |
| `spin_around` | Spin around | choix : `height`, `front` | `height` | Axe de cette rotation : height (sa hauteur) ou front (ce qui sort de sa face avant). |
| `spin_offset` | Spin offset | nombre de `0` à `4` | `0` | Décalage entre la première copie et la dernière, en tours. |
| `spin_sound` | Spin with the sound | nombre de `0` à `2` | `0` | Rotation ajoutée par le son. |
| `order` | Order | choix : `columns`, `rows`, `centre`, `one by one`, `random` | `columns` | Qui entend les graves, qui les aigus, et qui bouge en premier : columns (par colonne), rows (par rangée), centre (depuis le milieu), one by one (une par une), random (au hasard). |
| `moves` | Moves | choix : `height`, `lift`, `size` | `height` | Ce que le son, la vague et le bruit changent : height (la hauteur), lift (la position) ou size (la taille). |
| `sound` | Sound | nombre de `0` à `40` | `0` | Force du mouvement donné par le son. Chaque copie suit sa propre note. |
| `wave` | Wave | nombre de `0` à `40` | `0` | Force d'une vague qui traverse les copies. |
| `wave_repeats` | Waves | nombre de `0` à `20` | `2` | Nombre de vagues à la fois. |
| `wave_speed` | Wave speed | nombre de `-4` à `4` | `0.5` | Vagues par battement. |
| `noise` | Noise | nombre de `0` à `40` | `0` | Force d'un mouvement irrégulier. |
| `noise_size` | Noise size | nombre de `1` à `200` | `20` | Largeur de ce mouvement. |
| `noise_speed` | Noise speed | nombre de `0` à `4` | `0.5` | Vitesse de ce mouvement. |
| `appeared` | Appeared | nombre de `0` à `1` | `1` | Arrivée des copies, l'une après l'autre : 0 = aucune, 1 = toutes. |
| `burst` | Burst | nombre de `0` à `300` | `0` | Projette les copies loin du centre. |
| `material` | Material | matière | `Matter/Brushed Steel` | Matière des copies. |
| `picture_place` | Picture on | choix : `every copy`, `the swarm` | `every copy` | L'image ou la vidéo reliée va sur chaque copie (every copy) ou se partage entre toutes (the swarm). |
| `screen` | Screen light | nombre de `0` à `10` | `1.5` | Lumière de l'image reliée : 0 = peinte sur les copies, plus haut = elles brillent comme des écrans. |
| `color` | Color | couleur | `1 1 1 1` | Couleur. |
| `second` | Second color | couleur | `1 1 1 1` | Seconde couleur. |
| `gradient` | Gradient by | choix : `order`, `movement` | `order` | La seconde couleur suit l'ordre des copies (order) ou leur mouvement (movement). |
| `glow` | Glow | nombre de `0` à `10` | `1` | Lumière des copies : 1 = celle de la matière. Au-dessus, toute matière brille. |
| `glow_moves` | Light with movement | nombre de `0` à `10` | `0` | Allume les copies là où elles bougent. |
| `glow_place` | That light on | choix : `whole copies`, `their tips` | `whole copies` | Cette lumière prend toute la copie (whole copies) ou seulement le bout (their tips). |
| `shadow` | Shadow | case | coché | Les copies font de l'ombre. |
| `drawn` | Copies drawn | entier de `0` à `1` | *(lecture seule)* | Nombre de copies dessinées, plus petit que demandé quand l'objet est lourd. |

## TextNode

Un titre en lettres solides, que l'on éclaire et que l'on anime. Voir [un titre en relief](../guide/essaims-formes.md#un-titre-en-relief).

> **Astuce.** Fais monter `appeared` de 0 à 1 par une courbe : les lettres entrent une à une.

### Entrées de TextNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `appeared` | `1` | `0` à `1` | Arrivée des lettres, l'une après l'autre : 0 = aucune, 1 = toutes. |
| `bevel` | `0.025` | `0` à `0.1` | Largeur des bords taillés, qui accrochent la lumière. |
| `burst` | `0` | `0` à `20` | Projette les lettres. |
| `depth` | `0.35` | `0` à `3` | Épaisseur, en proportion de cette hauteur. 0 = plat. |
| `glow` | `1` | `0` à `10` | Multiplie la lumière de la matière. |
| `line_height` | `1.45` | `0.5` à `4` | Espace entre les lignes. |
| `material_source` | aucun lien | lien | Lien vers un nœud qui produit une matière ou une texture : son résultat est affiché ici. |
| `position.x` | `0` | `-100` à `100` | Position sur l'axe horizontal. |
| `position.y` | `0` | `-100` à `100` | Position en hauteur. |
| `position.z` | `0` | `-100` à `100` | Position en profondeur (positif = vers la caméra). |
| `rotation.x` | `0` | `-360` à `360` | Rotation autour de l'axe horizontal, en degrés. |
| `rotation.y` | `0` | `-360` à `360` | Rotation autour de l'axe vertical, en degrés. |
| `rotation.z` | `0` | `-360` à `360` | Rotation autour de l'axe de profondeur, en degrés. |
| `screen` | `1.5` | `0` à `10` | Lumière de l'image reliée : 0 = peinte sur les lettres, plus haut = elles brillent comme un écran. |
| `size` | `14` | `0.1` à `200` | Hauteur d'une majuscule. |
| `sound` | `0` | `0` à `3` | Chaque lettre grandit avec sa propre note. |
| `spacing` | `0.06` | `-0.3` à `3` | Espace entre les lettres. |
| `sway` | `0` | `0` à `90` | Les lettres pivotent sur elles-mêmes, de tant de degrés. |
| `wave` | `0` | `0` à `3` | Les lettres montent et descendent tour à tour. |
| `wave_speed` | `0.5` | `-4` à `4` | Vagues par battement. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de TextNode

| Sortie | Rôle |
|---|---|
| `entity` | Le texte lui-même, à relier aux nœuds qui agissent sur un objet. |

### Réglages de TextNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `text` | Text | texte | `BBFX` | Le texte. `\n` passe à la ligne. |
| `font` | Font | texte | `Anton-Regular.ttf` | Police : une police du pack, ou le chemin d'un fichier .ttf ou .otf. |
| `size` | Size | nombre de `0.1` à `200` | `14` | Hauteur d'une majuscule. |
| `depth` | Depth | nombre de `0` à `3` | `0.35` | Épaisseur, en proportion de cette hauteur. 0 = plat. |
| `bevel` | Bevel | nombre de `0` à `0.1` | `0.025` | Largeur des bords taillés, qui accrochent la lumière. |
| `spacing` | Spacing | nombre de `-0.3` à `3` | `0.06` | Espace entre les lettres. |
| `line_height` | Line height | nombre de `0.5` à `4` | `1.45` | Espace entre les lignes. |
| `entrance` | Entrance | choix : `rise`, `fall`, `grow`, `spin`, `gather`, `type` | `rise` | Entrée des lettres : rise (elles montent), fall (elles tombent), grow (elles grandissent), spin (elles tournent), gather (elles se rassemblent) ou type (à la machine à écrire). |
| `appeared` | Appeared | nombre de `0` à `1` | `1` | Arrivée des lettres, l'une après l'autre : 0 = aucune, 1 = toutes. |
| `wave` | Wave | nombre de `0` à `3` | `0` | Les lettres montent et descendent tour à tour. |
| `wave_speed` | Wave speed | nombre de `-4` à `4` | `0.5` | Vagues par battement. |
| `sway` | Sway | nombre de `0` à `90` | `0` | Les lettres pivotent sur elles-mêmes, de tant de degrés. |
| `sound` | Sound | nombre de `0` à `3` | `0` | Chaque lettre grandit avec sa propre note. |
| `burst` | Burst | nombre de `0` à `20` | `0` | Projette les lettres. |
| `material` | Material | matière | `Matter/Chrome` | Matière des lettres. |
| `screen` | Screen light | nombre de `0` à `10` | `1.5` | Lumière de l'image reliée : 0 = peinte sur les lettres, plus haut = elles brillent comme un écran. |
| `glow` | Glow | nombre de `0` à `10` | `1` | Multiplie la lumière de la matière. |

## TextureCycleNode

Une liste de textures qui défile, à la main, au tempo ou au son.

### Entrées de TextureCycleNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `beat` | `0` | `0` à `1` | Impulsion qui fait avancer, en mode audio_triggered. |
| `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| `goto_index` | `-1` | `-1` à `2` | Va à cette texture, avec le passage en douceur ; -1 = sans effet. |
| `index` | `0` | `0` à `1` | Numéro de la texture choisie, à partir de 0. Le changement est immédiat. |
| `next` | `0` | `0` à `1` | Le passage de 0 à 1 passe à la suivante. |
| `prev` | `0` | `0` à `1` | Le passage de 0 à 1 revient à la précédente. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de TextureCycleNode

| Sortie | Rôle |
|---|---|
| `current_index` | Numéro de la texture affichée. |
| `next_index` | Numéro de la prochaine texture. |
| `texture_ready` | Vaut 1 quand la texture choisie est chargée et affichée. |
| `transition_progress` | Avancement du passage, de 0 à 1. |

### Réglages de TextureCycleNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `textures` | Textures (CSV) | texte | (vide) | Fichiers image, séparés par des points-virgules. |
| `mode` | Mode | choix : `sequential`, `random`, `bpm_synced`, `audio_triggered` | `sequential` | Avance : sequential (à la suite), random (au hasard), bpm_synced (au tempo), audio_triggered (à chaque impulsion sur `beat`). |
| `transition_time` | Transition Time (s) | nombre de `0` à `10` | `1` | Durée du passage d'une texture à l'autre, en secondes. |
| `auto_advance_bpm` | Auto-Advance (xBPM) | nombre de `0` à `4` | `0` | En mode bpm_synced, nombre de textures par battement ; 0 = pas d'avance automatique. |
| `random_seed` | Random Seed | entier de `0` à `1000000` | `0` | Numéro du tirage au hasard. |
| `current_texture` | Current Texture | texte | *(lecture seule)* | Texture affichée. |
| `next_texture` | Next Texture | texte | *(lecture seule)* | Prochaine texture. |

## TextureNode

Pose une texture sur un objet 3D. Si plusieurs textures ou matières sont reliées au même objet, la dernière reliée l'emporte.

### Entrées de TextureNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `entity` | aucun lien | lien | Lien vers un objet : relie la sortie `entity` d'un SceneObjectNode. Ne porte pas de nombre. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages de TextureNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `texture` | Texture | texture | (vide) | Image à poser. |
| `lighting_mode` | Lighting | choix : `unlit`, `lit`, `emissive` | `lit` | Éclairage : unlit (image pure), lit (éclairée par les lumières), emissive (brille dans le noir). |
| `target_entity` | Target Entity | texte | *(lecture seule)* | Les objets reliés, affichés pour information. |

## TextureSetNode

Des couples « image grise + image couleur + facteur », faits pour nourrir un TextureBlendNode. Reproduit les « Fanions » de 2006.

### Entrées de TextureSetNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| `goto_index` | `-1` | `-1` à `2` | Va à ce couple ; -1 = sans effet. |
| `next` | `0` | `0` à `1` | Le passage de 0 à 1 passe au couple suivant. |
| `prev` | `0` | `0` à `1` | Le passage de 0 à 1 revient au couple précédent. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de TextureSetNode

| Sortie | Rôle |
|---|---|
| `current_index` | Numéro du couple en cours. |
| `factor` | Facteur en cours, à relier à `factor` d'un TextureBlendNode. |
| `texture_a_ready` | Vaut 1 quand l'image grise est chargée et affichée. À relier à `tex_a_source` d'un TextureBlendNode. |
| `texture_b_ready` | Vaut 1 quand l'image couleur est chargée et affichée. À relier à `tex_b_source`. |
| `transition_progress` | Avancement du fondu, de 0 à 1. |

### Réglages de TextureSetNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `presets` | Presets (CSV) | texte | (vide) | Couples `gris\|couleur\|facteur` séparés par `;`. Le facteur multiplie la vitesse de la couche B ; négatif = sens opposé. |
| `transition_time` | Transition Time (s) | nombre de `0` à `10` | `1` | Durée du fondu entre deux couples, en secondes. |
| `current_index_param` | Current Index | entier de `0` à `999` | *(lecture seule)* | Numéro du couple en cours. |
| `current_texture_a` | Current A (gray) | texte | *(lecture seule)* | Image grise en cours. |
| `current_texture_b` | Current B (color) | texte | *(lecture seule)* | Image couleur en cours. |
| `current_factor` | Current Factor | nombre de `0` à `1` | *(lecture seule)* | Facteur en cours. |
