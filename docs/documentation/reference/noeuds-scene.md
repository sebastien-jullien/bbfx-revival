# Nœuds : la scène

Catégorie **Scène** du menu **Créer un nœud**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [Animation de matière](#animation-de-matière-materialanimnode), [Banque de textures](#banque-de-textures-multitexturebanknode), [Billboard](#billboard-billboardlayernode), [Caméra](#caméra-cameranode), [Essaim](#essaim-swarmnode), [Forme sculptée](#forme-sculptée-sculptnode), [Grains](#grains-gpuparticlenode), [Image plein écran](#image-plein-écran-fullscreenoverlaynode), [Lumière](#lumière-lightnode), [Matière](#matière-materialnode), [Objet 3D](#objet-3d-sceneobjectnode), [Particules](#particules-particlenode), [Plan de caméra](#plan-de-caméra-shotnode), [Pose d'une matière](#pose-dune-matière-materialbridgenode), [Rampe de lampes](#rampe-de-lampes-lightrignode), [Rubans](#rubans-ribbonnode), [Scène](#scène-scenenode), [Set de textures](#set-de-textures-texturesetnode), [Suite de textures](#suite-de-textures-texturecyclenode), [Texte 3D](#texte-3d-textnode), [Texture](#texture-texturenode).

## Animation de matière (MaterialAnimNode)

Fait défiler, tourner ou changer de taille la texture d'une matière, sur tous les objets 3D qui la portent. Il règle aussi sa transparence. La matière reprend son allure quand tu éteins ou supprimes le nœud.

> **Astuce.** Il n'agit pas sur la matière choisie dans **Matière** d'un FullscreenOverlayNode ou d'un BillboardLayerNode : ils en affichent une copie.

### Entrées du nœud Animation de matière

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Opacité | `alpha` | `1` | `0` à `2` | Opacité : 1 = opaque, 0 = invisible. |
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Vitesse de rotation | `rotate_speed` | `0` | `0` à `1` | Vitesse de rotation, en radians par seconde. |
| Vitesse X | `scroll_u_speed` | `0` | `0` à `1` | Vitesse de défilement horizontal : 1 = toute la largeur de la texture en une seconde. Une valeur négative inverse le sens. |
| Vitesse Y | `scroll_v_speed` | `0` | `0` à `1` | Vitesse de défilement vertical : 1 = toute la hauteur de la texture en une seconde. Une valeur négative inverse le sens. |
| Échelle X | `tex_scale_u` | `1` | `0` à `2` | Multiplie la taille horizontale de la texture. |
| Échelle Y | `tex_scale_v` | `1` | `0` à `2` | Multiplie la taille verticale de la texture. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages du nœud Animation de matière

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Matière animée | `target_material` | matière | (vide) | Matière à animer. |
| Couche | `layer_index` | entier de `0` à `7` | `0` | Numéro de la couche de texture, à partir de 0. Si la matière n'a pas de texture à ce numéro, le nœud ne fait rien, pas même la transparence. |

## Banque de textures (MultiTextureBankNode)

Plusieurs bancs de 1 à 4 textures, dont on change d'un coup. Chaque place a sa sortie, à relier à un nœud qui prend une image.

> **Astuce.** Relie `slot_0` et `slot_1` à `tex_a_source` et `tex_b_source` d'un TextureBlendNode : changer de banc change les deux images à la fois.

### Entrées du nœud Banque de textures

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Aller au numéro | `goto_index` | `-1` | `-1` à `2` | Va à ce banc ; -1 = sans effet. |
| Jeu suivant | `next_preset` | `0` | `0` à `1` | Le passage de 0 à 1 passe au banc suivant. |
| Numéro du jeu | `preset_index` | `0` | `0` à `1` | Numéro du banc choisi, à partir de 0. |
| Jeu précédent | `prev_preset` | `0` | `0` à `1` | Le passage de 0 à 1 revient au banc précédent. En mode random, il en tire un au hasard. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Banque de textures

| Sortie | Nom technique | Rôle |
|---|---|---|
| Jeu en cours | `current_preset_index` | Numéro du banc en cours. |
| Place 0 | `slot_0` | Texture de la place 1, à relier à `material_source`, `tex_a_source`… Vaut 1 quand la place a une texture. |
| Place 1 | `slot_1` | Texture de la place 2, de la même façon. |
| Place 2 | `slot_2` | Texture de la place 3, de la même façon. |
| Place 3 | `slot_3` | Texture de la place 4, de la même façon. |

### Réglages du nœud Banque de textures

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Presets | `presets` | texte | (vide) | Bancs séparés par `;`, textures d'un banc séparées par `\|`. Exemple : `a.jpg\|b.jpg;c.jpg\|d.jpg`. |
| Nombre de places | `slot_count` | entier de `1` à `4` | `2` | Nombre de textures par banc. |
| Mode | `mode` | choix : À la suite (`sequential`), Au hasard (`random`), Au tempo (`bpm_synced`) | À la suite | Ordre des bancs : sequential (à la suite), random (au hasard), bpm_synced (un banc par battement). |
| Texture de la place 0 | `slot_0_texture` | texte | *(lecture seule)* | Texture en cours dans la place 1. |
| Texture de la place 1 | `slot_1_texture` | texte | *(lecture seule)* | Texture en cours dans la place 2. |
| Texture de la place 2 | `slot_2_texture` | texte | *(lecture seule)* | Texture en cours dans la place 3. |
| Texture de la place 3 | `slot_3_texture` | texte | *(lecture seule)* | Texture en cours dans la place 4. |
| Texture produite | `texture_out` | texte | *(lecture seule)* | Texture de la place 1, pour un lien parti d'une autre sortie. |

## Billboard (BillboardLayerNode)

Un panneau plat dans la scène 3D, qui peut rester tourné vers la caméra.

### Entrées du nœud Billboard

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Opacité | `alpha` | `1` | `0` à `2` | Opacité : 1 = opaque, 0 = invisible. |
| Source de la matière | `material_source` | aucun lien | lien | Lien vers un nœud qui produit une matière ou une texture : son résultat est affiché ici. |
| Place X | `position.x` | `0` | `-100` à `100` | Position sur l'axe horizontal. |
| Place Y | `position.y` | `0` | `-100` à `100` | Position en hauteur. |
| Place Z | `position.z` | `0` | `-100` à `100` | Position en profondeur (positif = vers la caméra). |
| Rotation X | `rotation.x` | `0` | `-6.283` à `6.283` | Rotation autour de l'axe horizontal, en radians. Demande **Face à la caméra** décoché. |
| Rotation Y | `rotation.y` | `0` | `-6.283` à `6.283` | Rotation autour de l'axe vertical, en radians. Demande **Face à la caméra** décoché. |
| Rotation Z | `rotation.z` | `0` | `-6.283` à `6.283` | Rotation autour de l'axe de profondeur, en radians (1,57 = un quart de tour). Demande **Face à la caméra** décoché. |
| Échelle X | `scale.x` | `1` | `0` à `2` | Largeur, multipliée par `width` (1 = `width`). |
| Échelle Y | `scale.y` | `1` | `0` à `2` | Hauteur, multipliée par `height` (1 = `height`). |
| Échelle Z | `scale.z` | `1` | `0` à `2` | Taille en profondeur. |
| Visible | `visible` | `1` | `0` à `2` | Affiche (1) ou cache (0). |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Billboard

| Sortie | Nom technique | Rôle |
|---|---|---|
| Objet | `entity` | Lien à relier à un MaterialBridgeNode. |

### Réglages du nœud Billboard

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Matière | `material` | matière | `BaseWhite` | Matière affichée quand `material_source` n'est pas relié. |
| Largeur | `width` | nombre de `1` à `4096` | `720` | Largeur du panneau, en unités de la scène. D'office, il déborde de la vue : mets par exemple 60, et 48 pour **Hauteur**. |
| Hauteur | `height` | nombre de `1` à `4096` | `576` | Hauteur du panneau, en unités de la scène. |
| Face à la caméra | `face_camera` | case | coché | Le panneau reste tourné vers la caméra. Décoche-la pour que les entrées `rotation` agissent. |

## Caméra (CameraNode)

Une caméra animée. Elle n'agit que si **Affichage > Caméra de l'éditeur** est décoché.

> **Astuce.** Pour un mouvement avec un début et une fin, prends plutôt un nœud [Plan de caméra](#plan-de-caméra-shotnode).

### Entrées du nœud Caméra

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Grue : amplitude | `crane_amplitude` | `60` | `0` à `500` | Hauteur de la montée et de la descente, pour crane. |
| Grue : rayon | `crane_radius` | `200` | `1` à `1000` | Distance à ce qu'elle regarde, pour crane. |
| Grue : vitesse | `crane_speed` | `0.6` | `0` à `3` | Vitesse du mouvement, pour crane. |
| Amorti | `damping` | `0.01` | `0` à `1` | Retard du suivi, pour track : 0 = colle à l'objet. Le retard ne se voit qu'à partir de 0,9 environ ; à 1, la caméra ne suit plus. |
| Travelling : vitesse | `dolly_speed` | `4` | `0` à `10` | Vitesse du dolly_zoom. |
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Vol : vitesse | `fly_speed` | `10` | `0` à `50` | Vitesse d'avance, en unités par seconde, pour fly_through. |
| Champ de vision | `fov` | `45` | `10` à `120` | Angle de vue, en degrés : petit = zoom, grand = grand-angle. |
| Orbite : hauteur | `orbit_height` | `40` | `-200` à `200` | Hauteur, pour orbit et shake. |
| Orbite : rayon | `orbit_radius` | `220` | `1` à `1000` | Distance à ce qu'elle regarde, pour orbit et shake. Un objet fait environ 80 de large. |
| Orbite : vitesse | `orbit_speed` | `0.5` | `0` à `5` | Vitesse de rotation, pour orbit et shake, en radians par seconde : à 0,5, un tour prend environ 13 secondes. |
| Secousse | `shake_intensity` | `0` | `0` à `1` | Force du tremblement, pour shake. À 0, la caméra tourne sans trembler. |
| Suivi : distance | `track_distance` | `200` | `1` à `1000` | Distance gardée derrière l'objet suivi, pour track. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages du nœud Caméra

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Mode | `mode` | choix : Orbite (`orbit`), Vol (`fly_through`), Secousse (`shake`), Travelling et zoom inverse (`dolly_zoom`), Suivi (`track`), Grue (`crane`) | Orbite | Mouvement : orbit (tourne autour), fly_through (traverse), shake (tremble), dolly_zoom (avance et recule), track (suit un objet), crane (tourne en montant et descendant). |
| Champ de vision | `fov` | nombre de `10` à `120` | `45` | Angle de vue, en degrés : petit = zoom, grand = grand-angle. |
| Regarde | `look_at` | choix : L'objet (`object`), La scène (`scene`) | L'objet | Ce que la caméra regarde : object (le milieu du premier objet visible) ou scene (le centre de la scène). |
| Orbite : rayon | `orbit_radius` | nombre de `1` à `1000` | `220` | Distance à ce qu'elle regarde, pour orbit et shake. Un objet fait environ 80 de large. |
| Orbite : vitesse | `orbit_speed` | nombre de `0` à `5` | `0.5` | Vitesse de rotation, pour orbit et shake, en radians par seconde : à 0,5, un tour prend environ 13 secondes. |
| Orbite : hauteur | `orbit_height` | nombre de `-200` à `200` | `40` | Hauteur, pour orbit et shake. |
| Vol : vitesse | `fly_speed` | nombre de `0` à `50` | `10` | Vitesse d'avance, en unités par seconde, pour fly_through. |
| Vol : axe | `fly_axis` | entier de `0` à `2` | `2` | Axe de la traversée : 0 = X, 1 = Y, 2 = Z. |
| Secousse | `shake_intensity` | nombre de `0` à `1` | `0` | Force du tremblement, pour shake. À 0, la caméra tourne sans trembler. |
| Travelling : vitesse | `dolly_speed` | nombre de `0` à `10` | `4` | Vitesse du dolly_zoom. |
| Distance de la cible | `target_distance` | nombre de `1` à `1000` | `250` | Distance moyenne, pour dolly_zoom : la caméra va de la moitié à une fois et demie. |
| Amorti | `damping` | nombre de `0` à `1` | `0.01` | Retard du suivi, pour track : 0 = colle à l'objet. Le retard ne se voit qu'à partir de 0,9 environ ; à 1, la caméra ne suit plus. |
| Suivi : distance | `track_distance` | nombre de `1` à `1000` | `200` | Distance gardée derrière l'objet suivi, pour track. |
| Grue : rayon | `crane_radius` | nombre de `1` à `1000` | `200` | Distance à ce qu'elle regarde, pour crane. |
| Grue : amplitude | `crane_amplitude` | nombre de `0` à `500` | `60` | Hauteur de la montée et de la descente, pour crane. |
| Grue : vitesse | `crane_speed` | nombre de `0` à `3` | `0.6` | Vitesse du mouvement, pour crane. |
| Durée de la transition | `transition_time` | nombre de `0.1` à `10` | `1` | Durée du passage d'un mode à l'autre, en secondes. |

## Essaim (SwarmNode)

Des milliers de copies d'un même objet, rangées en grille, en sphère, en tunnel ou en mot, qui bougent avec la musique. Voir [les essaims](../guide/essaims-formes.md#un-essaim).

> **Astuce.** Monte `sound` : chaque copie suit sa propre note, sans aucun lien.

### Entrées du nœud Essaim

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Part apparue | `appeared` | `1` | `0` à `1` | Arrivée des copies, l'une après l'autre : 0 = aucune, 1 = toutes. |
| Éclatement | `burst` | `0` | `0` à `300` | Projette les copies loin du centre. |
| Couleur : bleu | `color.b` | `1` | `0` à `1` | Bleu de la couleur, de 0 à 1. |
| Couleur : vert | `color.g` | `1` | `0` à `1` | Vert de la couleur, de 0 à 1. |
| Couleur : rouge | `color.r` | `1` | `0` à `1` | Rouge de la couleur, de 0 à 1. |
| Hauteur des copies | `copy_height` | `0` | `0` à `200` | Hauteur d'une copie au repos. 0 = les proportions de l'objet. |
| Taille des copies | `copy_size` | `2` | `0.01` à `60` | Taille d'une copie. |
| Rotation des copies X | `copy_turn.x` | `0` | `0` à `1` | Inclinaison de chaque copie autour de l'axe horizontal, en degrés. |
| Rotation des copies Y | `copy_turn.y` | `0` | `0` à `1` | Rotation de chaque copie autour de l'axe vertical, en degrés. |
| Rotation des copies Z | `copy_turn.z` | `0` | `0` à `1` | Rotation de chaque copie autour de l'axe de profondeur, en degrés. |
| Halo | `glow` | `1` | `0` à `10` | Lumière des copies : 1 = celle de la matière. Au-dessus, toute matière brille. |
| Halo selon le mouvement | `glow_moves` | `0` | `0` à `10` | Allume les copies là où elles bougent. |
| Longueur | `length` | `80` | `0` à `1000` | Hauteur de la spirale et de l'anneau, profondeur du tunnel. |
| Source de la matière | `material_source` | aucun lien | lien | Lien vers un nœud qui produit une matière ou une texture : son résultat est affiché ici. |
| Bruit | `noise` | `0` | `0` à `40` | Force d'un mouvement irrégulier. |
| Taille du bruit | `noise_size` | `20` | `1` à `200` | Largeur de ce mouvement. |
| Vitesse du bruit | `noise_speed` | `0.5` | `0` à `4` | Vitesse de ce mouvement. |
| Passage | `passage` | `0` | `0` à `1` | Passage de la première disposition (0) à la seconde (1). |
| Place X | `position.x` | `0` | `-100` à `100` | Position sur l'axe horizontal. |
| Place Y | `position.y` | `0` | `-100` à `100` | Position en hauteur. |
| Place Z | `position.z` | `0` | `-100` à `100` | Position en profondeur (positif = vers la caméra). |
| Rotation X | `rotation.x` | `0` | `-360` à `360` | Rotation autour de l'axe horizontal, en degrés. |
| Rotation Y | `rotation.y` | `0` | `-360` à `360` | Rotation autour de l'axe vertical, en degrés. |
| Rotation Z | `rotation.z` | `0` | `-360` à `360` | Rotation autour de l'axe de profondeur, en degrés. |
| Échelle | `scale` | `1` | `0` à `10` | Taille de l'ensemble, copies comprises. |
| Écran | `screen` | `1.5` | `0` à `10` | Lumière de l'image reliée : 0 = peinte sur les copies, plus haut = elles brillent comme des écrans. |
| Seconde couleur : bleu | `second.b` | `1` | `0` à `1` | Bleu de la seconde couleur, de 0 à 1. |
| Seconde couleur : vert | `second.g` | `1` | `0` à `1` | Vert de la seconde couleur, de 0 à 1. |
| Seconde couleur : rouge | `second.r` | `1` | `0` à `1` | Rouge de la seconde couleur, de 0 à 1. |
| Taille | `size` | `80` | `1` à `500` | Largeur de l'ensemble. |
| Son | `sound` | `0` | `0` à `40` | Force du mouvement donné par le son. Chaque copie suit sa propre note. |
| Rotation | `spin` | `0` | `-4` à `4` | Tours par battement de chaque copie sur elle-même. |
| Décalage de la rotation | `spin_offset` | `0` | `0` à `4` | Décalage entre la première copie et la dernière, en tours. |
| Rotation au son | `spin_sound` | `0` | `0` à `2` | Rotation ajoutée par le son. |
| Tours | `turns` | `4` | `0.5` à `40` | Nombre de tours de la spirale. |
| Variété | `variety` | `0` | `0` à `1` | Différence de taille entre les copies. |
| Vague | `wave` | `0` | `0` à `40` | Force d'une vague qui traverse les copies. |
| Répétitions de la vague | `wave_repeats` | `2` | `0` à `20` | Nombre de vagues à la fois. |
| Vitesse de la vague | `wave_speed` | `0.5` | `-4` à `4` | Vagues par battement. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Essaim

| Sortie | Nom technique | Rôle |
|---|---|---|
| Objet | `entity` | L'essaim lui-même, à relier aux nœuds qui agissent sur un objet. |

### Réglages du nœud Essaim

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Modèle 3D | `mesh` | objet 3D | `cube.mesh` | Objet copié. |
| Nombre | `count` | entier de `1` à `20000` | `1024` | Nombre de copies. |
| Colonnes | `columns` | entier de `0` à `1000` | `0` | Copies par rangée, ou par tour. 0 = BBFx choisit. |
| Disposition | `layout` | choix : Grille (`grid`), Mur (`wall`), Sphère (`sphere`), Hélice (`helix`), Tunnel (`tunnel`), Anneau (`ring`), Nuage (`cloud`), Modèle 3D (`model`), Texte (`text`), Image (`picture`) | Grille | Disposition des copies. |
| Seconde disposition | `second_layout` | choix : Grille (`grid`), Mur (`wall`), Sphère (`sphere`), Hélice (`helix`), Tunnel (`tunnel`), Anneau (`ring`), Nuage (`cloud`), Modèle 3D (`model`), Texte (`text`), Image (`picture`) | Sphère | Disposition où vont les copies quand `passage` monte. |
| Passage | `passage` | nombre de `0` à `1` | `0` | Passage de la première disposition (0) à la seconde (1). |
| Taille | `size` | nombre de `1` à `500` | `80` | Largeur de l'ensemble. |
| Longueur | `length` | nombre de `0` à `1000` | `80` | Hauteur de la spirale et de l'anneau, profondeur du tunnel. |
| Tours | `turns` | nombre de `0.5` à `40` | `4` | Nombre de tours de la spirale. |
| Surface | `surface` | objet 3D | `knot.mesh` | Avec la disposition `model` : objet dont les copies couvrent la surface. |
| Mots | `words` | texte | `BBFX` | Avec la disposition `text` : le mot que forment les copies. |
| Police | `font` | texte | `Anton-Regular.ttf` | Police du mot : une police du pack, ou le chemin d'un fichier .ttf ou .otf. |
| Image de la forme | `shape_picture` | texture | (vide) | Avec la disposition `picture` : image dont les copies occupent les parties claires. |
| Échelle | `scale` | nombre de `0` à `10` | `1` | Taille de l'ensemble, copies comprises. |
| Taille des copies | `copy_size` | nombre de `0.01` à `60` | `2` | Taille d'une copie. |
| Hauteur des copies | `copy_height` | nombre de `0` à `200` | `0` | Hauteur d'une copie au repos. 0 = les proportions de l'objet. |
| Variété | `variety` | nombre de `0` à `1` | `0` | Différence de taille entre les copies. |
| Rotation | `spin` | nombre de `-4` à `4` | `0` | Tours par battement de chaque copie sur elle-même. |
| Axe de rotation | `spin_around` | choix : Hauteur (`height`), Profondeur (`front`) | Hauteur | Axe de cette rotation : height (sa hauteur) ou front (ce qui sort de sa face avant). |
| Décalage de la rotation | `spin_offset` | nombre de `0` à `4` | `0` | Décalage entre la première copie et la dernière, en tours. |
| Rotation au son | `spin_sound` | nombre de `0` à `2` | `0` | Rotation ajoutée par le son. |
| Ordre | `order` | choix : Par colonnes (`columns`), Par rangées (`rows`), Depuis le centre (`centre`), Une par une (`one by one`), Au hasard (`random`) | Par colonnes | Qui entend les graves, qui les aigus, et qui bouge en premier : columns (par colonne), rows (par rangée), centre (depuis le milieu), one by one (une par une), random (au hasard). |
| Ce que le son bouge | `moves` | choix : Hauteur (`height`), Élévation (`lift`), Taille (`size`) | Hauteur | Ce que le son, la vague et le bruit changent : height (la hauteur), lift (la position) ou size (la taille). |
| Son | `sound` | nombre de `0` à `40` | `0` | Force du mouvement donné par le son. Chaque copie suit sa propre note. |
| Vague | `wave` | nombre de `0` à `40` | `0` | Force d'une vague qui traverse les copies. |
| Répétitions de la vague | `wave_repeats` | nombre de `0` à `20` | `2` | Nombre de vagues à la fois. |
| Vitesse de la vague | `wave_speed` | nombre de `-4` à `4` | `0.5` | Vagues par battement. |
| Bruit | `noise` | nombre de `0` à `40` | `0` | Force d'un mouvement irrégulier. |
| Taille du bruit | `noise_size` | nombre de `1` à `200` | `20` | Largeur de ce mouvement. |
| Vitesse du bruit | `noise_speed` | nombre de `0` à `4` | `0.5` | Vitesse de ce mouvement. |
| Part apparue | `appeared` | nombre de `0` à `1` | `1` | Arrivée des copies, l'une après l'autre : 0 = aucune, 1 = toutes. |
| Éclatement | `burst` | nombre de `0` à `300` | `0` | Projette les copies loin du centre. |
| Matière | `material` | matière | `Matter/Brushed Steel` | Matière des copies. |
| Pose de l'image | `picture_place` | choix : Sur chaque copie (`every copy`), Sur tout l'essaim (`the swarm`) | Sur chaque copie | L'image ou la vidéo reliée va sur chaque copie (every copy) ou se partage entre toutes (the swarm). |
| Écran | `screen` | nombre de `0` à `10` | `1.5` | Lumière de l'image reliée : 0 = peinte sur les copies, plus haut = elles brillent comme des écrans. |
| Couleur | `color` | couleur | `1 1 1 1` | Couleur. |
| Seconde couleur | `second` | couleur | `1 1 1 1` | Seconde couleur. |
| Dégradé | `gradient` | choix : Ordre (`order`), Mouvement (`movement`) | Ordre | La seconde couleur suit l'ordre des copies (order) ou leur mouvement (movement). |
| Halo | `glow` | nombre de `0` à `10` | `1` | Lumière des copies : 1 = celle de la matière. Au-dessus, toute matière brille. |
| Halo selon le mouvement | `glow_moves` | nombre de `0` à `10` | `0` | Allume les copies là où elles bougent. |
| Place du halo | `glow_place` | choix : Copies entières (`whole copies`), Leurs pointes (`their tips`) | Copies entières | Cette lumière prend toute la copie (whole copies) ou seulement le bout (their tips). |
| Ombre | `shadow` | case | coché | Les copies font de l'ombre. |
| Part affichée | `drawn` | entier de `0` à `1` | *(lecture seule)* | Nombre de copies dessinées, plus petit que demandé quand l'objet est lourd. |

## Forme sculptée (SculptNode)

Une forme calculée, qui n'existe dans aucun fichier : gouttes de métal, corail, fractale. Voir [des formes sculptées](../guide/essaims-formes.md#des-formes-sculptées).

> **Astuce.** C'est le nœud le plus lourd. Si l'image ralentit, baisse `quality`.

### Entrées du nœud Forme sculptée

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Détail | `detail` | `0.5` | `0` à `1` | Finesse de la découpe. |
| Forme variable | `form` | `0.3` | `0` à `1` | Change la forme : épaisseur, torsion, ouverture. |
| Halo | `glow` | `1` | `0` à `10` | Multiplie la lumière de la matière. |
| Dégradé | `gradient` | `0` | `0` à `1` | Donne la seconde couleur aux creux. |
| Coups | `hits` | `0` | `0` à `1` | La forme saute à chaque grosse caisse. |
| Source de la matière | `material_source` | aucun lien | lien | Lien vers un nœud qui produit une matière ou une texture : son résultat est affiché ici. |
| Fonte | `melting` | `0.5` | `0` à `1` | Fait fondre les gouttes les unes dans les autres. |
| Place X | `position.x` | `0` | `-100` à `100` | Position sur l'axe horizontal. |
| Place Y | `position.y` | `0` | `-100` à `100` | Position en hauteur. |
| Place Z | `position.z` | `0` | `-100` à `100` | Position en profondeur (positif = vers la caméra). |
| Qualité | `quality` | `0.6` | `0.1` à `1` | Précision du dessin : plus bas = plus rapide, moins exact. |
| Rotation X | `rotation.x` | `0` | `-360` à `360` | Rotation autour de l'axe horizontal, en degrés. |
| Rotation Y | `rotation.y` | `0` | `-360` à `360` | Rotation autour de l'axe vertical, en degrés. |
| Rotation Z | `rotation.z` | `0` | `-360` à `360` | Rotation autour de l'axe de profondeur, en degrés. |
| Écran | `screen` | `0` | `0` à `10` | Lumière de l'image reliée : 0 = peinte sur la forme, plus haut = elle brille comme un écran. |
| Seconde couleur : bleu | `second.b` | `0.1` | `0` à `1` | Bleu de la seconde couleur, de 0 à 1. |
| Seconde couleur : vert | `second.g` | `0.35` | `0` à `1` | Vert de la seconde couleur, de 0 à 1. |
| Seconde couleur : rouge | `second.r` | `1` | `0` à `1` | Rouge de la seconde couleur, de 0 à 1. |
| Taille | `size` | `60` | `0.1` à `1000` | Taille. |
| Son | `sound` | `0` | `0` à `3` | La forme gonfle avec la musique, note par note. |
| Vitesse | `speed` | `1` | `-8` à `8` | Vitesse de son propre mouvement, calé sur le tempo. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Forme sculptée

| Sortie | Nom technique | Rôle |
|---|---|---|
| Objet | `entity` | La forme elle-même. |

### Réglages du nœud Forme sculptée

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Forme | `shape` | choix : Gouttes (`drops`), Pointes (`spikes`), Labyrinthe (`maze`), Entrelacs (`knot`), Tour (`tower`), Anneaux (`rings`), Treillis (`lattice`), Corail (`coral`), Bulbe (`bulb`), Éponge (`sponge`), Tunnel (`tunnel`), Gemme (`gem`) | Gouttes | La forme : drops (gouttes), spikes (pointes), maze (labyrinthe), knot (nœud), tower (tour), rings (anneaux), lattice (treillis), coral (corail), bulb (bulbe), sponge (éponge), tunnel ou gem (pierre taillée). |
| Taille | `size` | nombre de `0.1` à `1000` | `60` | Taille. |
| Forme variable | `form` | nombre de `0` à `1` | `0.3` | Change la forme : épaisseur, torsion, ouverture. |
| Détail | `detail` | nombre de `0` à `1` | `0.5` | Finesse de la découpe. |
| Fonte | `melting` | nombre de `0` à `1` | `0.5` | Fait fondre les gouttes les unes dans les autres. |
| Vitesse | `speed` | nombre de `-8` à `8` | `1` | Vitesse de son propre mouvement, calé sur le tempo. |
| Son | `sound` | nombre de `0` à `3` | `0` | La forme gonfle avec la musique, note par note. |
| Coups | `hits` | nombre de `0` à `1` | `0` | La forme saute à chaque grosse caisse. |
| Matière | `material` | matière | `Matter/Chrome` | Matière de la forme. |
| Écran | `screen` | nombre de `0` à `10` | `0` | Lumière de l'image reliée : 0 = peinte sur la forme, plus haut = elle brille comme un écran. |
| Seconde couleur | `second` | couleur | `1 0.35 0.1 1` | Seconde couleur. |
| Dégradé | `gradient` | nombre de `0` à `1` | `0` | Donne la seconde couleur aux creux. |
| Halo | `glow` | nombre de `0` à `10` | `1` | Multiplie la lumière de la matière. |
| Qualité | `quality` | nombre de `0.1` à `1` | `0.6` | Précision du dessin : plus bas = plus rapide, moins exact. |

## Grains (GpuParticleNode)

Jusqu'à 500 000 particules, calculées par la carte graphique : fumée, étincelles, galaxie, ou une forme qui se compose et se défait. Voir [les particules par centaines de milliers](../guide/essaims-formes.md#des-particules-par-centaines-de-milliers).

### Entrées du nœud Grains

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Taille de départ | `birth_size` | `40` | `0` à `400` | Taille de cet endroit. |
| Souffle | `blow` | `0` | `0` à `1` | Chaque montée les souffle au loin : relie une grosse caisse. |
| Force du souffle | `blow_force` | `60` | `0` à `400` | Force de ce souffle. |
| Couleur : bleu | `color.b` | `1` | `0` à `1` | Bleu de la couleur, de 0 à 1. |
| Couleur : vert | `color.g` | `0.7` | `0` à `1` | Vert de la couleur, de 0 à 1. |
| Couleur : rouge | `color.r` | `0.4` | `0` à `1` | Rouge de la couleur, de 0 à 1. |
| Freinage | `drag` | `1` | `0` à `10` | Freinage : plus haut = elles s'arrêtent plus vite. |
| Courant | `flow` | `8` | `0` à `100` | Force d'un courant qui les emporte comme de la fumée. |
| Taille du courant | `flow_size` | `30` | `1` à `200` | Taille des tourbillons de ce courant. |
| Vitesse du courant | `flow_speed` | `0.3` | `0` à `4` | Vitesse à laquelle ce courant change. |
| Halo | `glow` | `1` | `0` à `10` | Force de leur lumière. |
| Grain | `grain` | `0.35` | `0.01` à `10` | Taille d'une particule. |
| Gravité | `gravity` | `0` | `-100` à `100` | Les fait tomber. Négatif : les fait monter. |
| Maintien | `hold` | `0.8` | `0` à `1` | Attache à la forme. 0 = elles s'échappent. |
| Durée de vie | `life` | `4` | `0` à `30` | Durée de vie, en secondes. 0 = elles ne meurent jamais. |
| Opacité | `opacity` | `0.6` | `0` à `1` | Opacité. |
| Passage | `passage` | `0` | `0` à `1` | Passage de la première forme (0) à la seconde (1). |
| Place X | `position.x` | `0` | `-100` à `100` | Position sur l'axe horizontal. |
| Place Y | `position.y` | `0` | `-100` à `100` | Position en hauteur. |
| Place Z | `position.z` | `0` | `-100` à `100` | Position en profondeur (positif = vers la caméra). |
| Attraction | `pull` | `0` | `-100` à `100` | Les attire vers le centre. Négatif : les repousse. |
| Point d'attraction | `pull_to` | aucun lien | lien | Lien vers un objet : `pull` et `swirl` agissent autour de lui. |
| Rotation X | `rotation.x` | `0` | `-360` à `360` | Rotation autour de l'axe horizontal, en degrés. |
| Rotation Y | `rotation.y` | `0` | `-360` à `360` | Rotation autour de l'axe vertical, en degrés. |
| Rotation Z | `rotation.z` | `0` | `-360` à `360` | Rotation autour de l'axe de profondeur, en degrés. |
| Seconde couleur : bleu | `second.b` | `0.6` | `0` à `1` | Bleu de la seconde couleur, de 0 à 1. |
| Seconde couleur : vert | `second.g` | `0.3` | `0` à `1` | Vert de la seconde couleur, de 0 à 1. |
| Seconde couleur : rouge | `second.r` | `1` | `0` à `1` | Rouge de la seconde couleur, de 0 à 1. |
| Taille de la forme | `shape_size` | `60` | `1` à `500` | Taille des formes. |
| Son | `sound` | `0` | `0` à `5` | Les particules grossissent avec le son, chacune avec sa note. |
| Source | `source` | aucun lien | lien | Lien vers un objet : les particules naissent à sa place. |
| Vitesse | `speed` | `4` | `0` à `100` | Vitesse au départ. |
| Tourbillon | `swirl` | `0` | `-100` à `100` | Les fait tourner autour du centre. Négatif : dans l'autre sens. |
| Traînée | `trail` | `0` | `0` à `0.5` | Les étire le long de leur chemin, en secondes. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Grains

| Sortie | Nom technique | Rôle |
|---|---|---|
| Objet | `entity` | L'ensemble des particules, à relier aux nœuds qui suivent un objet. |

### Réglages du nœud Grains

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Nombre | `count` | entier de `100` à `500000` | `100000` | Nombre de particules. |
| Lieu de naissance | `birth` | choix : Point (`point`), Sphère (`sphere`), Anneau (`ring`), Disque (`disc`), Boîte (`box`), Forme (`shape`), Spirale (`spiral`) | Sphère | Endroit où elles naissent : point, sphere, ring (anneau), disc (disque), box (boîte), shape (la première forme) ou spiral (galaxie). |
| Taille de départ | `birth_size` | nombre de `0` à `400` | `40` | Taille de cet endroit. |
| Durée de vie | `life` | nombre de `0` à `30` | `4` | Durée de vie, en secondes. 0 = elles ne meurent jamais. |
| Vitesse | `speed` | nombre de `0` à `100` | `4` | Vitesse au départ. |
| Forme | `shape` | choix : Aucun (`none`), Modèle 3D (`model`), Texte (`text`), Image (`picture`) | Aucun | Forme sur laquelle elles se rassemblent : model (un objet), text (un mot) ou picture (une image). none = aucune. |
| Seconde forme | `second_shape` | choix : Aucun (`none`), Modèle 3D (`model`), Texte (`text`), Image (`picture`) | Aucun | Forme où elles vont quand `passage` monte. |
| Modèle 3D | `model` | objet 3D | `knot.mesh` | Objet de la première forme. |
| Second modèle | `second_model` | objet 3D | `sphere.mesh` | Objet de la seconde forme. |
| Mots | `words` | texte | `BBFX` | Mot formé avec `text`. |
| Police | `font` | texte | `Anton-Regular.ttf` | Police du mot : une police du pack, ou le chemin d'un fichier .ttf ou .otf. |
| Image de la forme | `shape_picture` | texture | (vide) | Image formée avec `picture` : les particules occupent ses parties claires. |
| Taille de la forme | `shape_size` | nombre de `1` à `500` | `60` | Taille des formes. |
| Passage | `passage` | nombre de `0` à `1` | `0` | Passage de la première forme (0) à la seconde (1). |
| Maintien | `hold` | nombre de `0` à `1` | `0.8` | Attache à la forme. 0 = elles s'échappent. |
| Courant | `flow` | nombre de `0` à `100` | `8` | Force d'un courant qui les emporte comme de la fumée. |
| Taille du courant | `flow_size` | nombre de `1` à `200` | `30` | Taille des tourbillons de ce courant. |
| Vitesse du courant | `flow_speed` | nombre de `0` à `4` | `0.3` | Vitesse à laquelle ce courant change. |
| Tourbillon | `swirl` | nombre de `-100` à `100` | `0` | Les fait tourner autour du centre. Négatif : dans l'autre sens. |
| Attraction | `pull` | nombre de `-100` à `100` | `0` | Les attire vers le centre. Négatif : les repousse. |
| Gravité | `gravity` | nombre de `-100` à `100` | `0` | Les fait tomber. Négatif : les fait monter. |
| Souffle | `blow` | nombre de `0` à `1` | `0` | Chaque montée les souffle au loin : relie une grosse caisse. |
| Force du souffle | `blow_force` | nombre de `0` à `400` | `60` | Force de ce souffle. |
| Freinage | `drag` | nombre de `0` à `10` | `1` | Freinage : plus haut = elles s'arrêtent plus vite. |
| Grain | `grain` | nombre de `0.01` à `10` | `0.35` | Taille d'une particule. |
| Traînée | `trail` | nombre de `0` à `0.5` | `0` | Les étire le long de leur chemin, en secondes. |
| Aspect | `look` | choix : Lumière (`light`), Poussière (`dust`), Perles (`beads`) | Lumière | light (elles s'additionnent, comme la lumière), dust (elles recouvrent, comme la poussière) ou beads (petites billes éclairées). |
| Couleur selon | `color_by` | choix : Âge (`age`), Vitesse (`speed`), Forme (`shape`), Hasard (`chance`) | Âge | Ce qui fait passer de la première couleur à la seconde : age, speed (vitesse) ou chance (hasard). shape prend les couleurs de la forme. |
| Couleur | `color` | couleur | `0.4 0.7 1 1` | Couleur. |
| Seconde couleur | `second` | couleur | `1 0.3 0.6 1` | Seconde couleur. |
| Halo | `glow` | nombre de `0` à `10` | `1` | Force de leur lumière. |
| Opacité | `opacity` | nombre de `0` à `1` | `0.6` | Opacité. |
| Son | `sound` | nombre de `0` à `5` | `0` | Les particules grossissent avec le son, chacune avec sa note. |
| Part affichée | `drawn` | entier de `0` à `1` | *(lecture seule)* | Nombre de particules dessinées en ce moment. |

## Image plein écran (FullscreenOverlayNode)

Affiche une matière, une texture ou une vidéo sur tout l'écran, par-dessus la scène 3D.

### Entrées du nœud Image plein écran

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Opacité | `alpha` | `1` | `0` à `2` | Opacité : 1 = opaque, 0 = invisible. |
| Distance | `distance` | `100` | `0.5` à `2000` | Avec camera_locked : ce qui est plus près que cette distance cache l'image. |
| Source de la matière | `material_source` | aucun lien | lien | Lien vers un nœud qui produit une matière ou une texture : son résultat est affiché ici. |
| Taille | `size` | `1` | `0.01` à `4` | Avec camera_locked : taille de l'image. 1 = toute la vue. |
| Visible | `visible` | `1` | `0` à `2` | Affiche (1) ou cache (0). |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Image plein écran

| Sortie | Nom technique | Rôle |
|---|---|---|
| Objet | `entity` | Lien à relier à un MaterialBridgeNode. |

### Réglages du nœud Image plein écran

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Matière | `material` | matière | `BaseWhite` | Matière affichée quand `material_source` n'est pas relié. D'office, tout l'écran devient blanc : relie une image ou choisis une matière. Seules ses textures se voient : une couleur unie donne du blanc. |
| Mode | `mode` | choix : Collée à l'écran (`screen_aligned`), Attachée à la caméra (`camera_locked`) | Collée à l'écran | Position : screen_aligned (devant tout) ou camera_locked (suit la caméra, à une vraie distance). |
| Distance | `distance` | nombre de `0.5` à `2000` | `100` | Avec camera_locked : ce qui est plus près que cette distance cache l'image. |
| Taille | `size` | nombre de `0.01` à `4` | `1` | Avec camera_locked : taille de l'image. 1 = toute la vue. |

## Lumière (LightNode)

Une lampe. Voir [les lumières](../guide/lumieres.md).

> **Astuce.** Une lampe ajoutée dans le Graphe ou par l'assistant arrive en haut à droite, devant l'objet (`position` à 60, 80, 120), et vise le centre. Créée par un script, elle garde les valeurs d'office ci-dessous, presque au centre de la scène.

### Entrées du nœud Lumière

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Angle | `angle` | `45` | `1` à `160` | Pour un spot : largeur du faisceau, en degrés. |
| Faisceau | `beam` | `0` | `0` à `4` | Force du faisceau dans l'air. Rendu à grande dynamique seulement. |
| Couleur : bleu | `diffuse.b` | `1` | `0` à `1` | Bleu de la lumière, de 0 à 1. |
| Couleur : vert | `diffuse.g` | `1` | `0` à `1` | Vert de la lumière, de 0 à 1. |
| Couleur : rouge | `diffuse.r` | `1` | `0` à `1` | Rouge de la lumière, de 0 à 1. |
| Direction X | `direction.x` | `0` | `0` à `1` | Direction d'un spot ou d'un soleil, sur l'axe horizontal. |
| Direction Y | `direction.y` | `-1` | `-1` à `2` | Direction d'un spot ou d'un soleil, en hauteur : -1 = vers le bas. |
| Direction Z | `direction.z` | `0` | `0` à `1` | Direction d'un spot ou d'un soleil, en profondeur. |
| Place X | `position.x` | `0` | `-100` à `100` | Position sur l'axe horizontal. |
| Place Y | `position.y` | `10` | `-100` à `100` | Position en hauteur. |
| Place Z | `position.z` | `0` | `-100` à `100` | Position en profondeur (positif = vers la caméra). |
| Puissance | `power` | `1` | `0` à `10` | Puissance. |
| Portée | `reach` | `0` | `0` à `1000` | Distance où la lumière s'arrête. 0 = jamais. |
| Douceur | `softness` | `0.333` | `0` à `1` | Pour un spot : d'un bord net à une lumière qui s'éteint depuis son centre. |
| Cible | `target` | aucun lien | lien | Lien vers un objet : la lampe le suit. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Lumière

| Sortie | Nom technique | Rôle |
|---|---|---|
| Objet | `entity` | La lampe elle-même, par exemple pour l'entrée `projector` d'un objet. |

### Réglages du nœud Lumière

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Sorte de lampe | `light_type` | choix : Point (`point`), Soleil (`directional`), Spot (`spot`) | Point | point (ampoule), directional (soleil ; sa position ne change rien) ou spot (projecteur). |
| Couleur | `diffuse` | couleur | `1 1 1 1` | Couleur de la lumière. |
| Puissance | `power` | nombre de `0` à `10` | `1` | Puissance. |
| Angle | `angle` | nombre de `1` à `160` | `45` | Pour un spot : largeur du faisceau, en degrés. |
| Douceur | `softness` | nombre de `0` à `1` | `0.333` | Pour un spot : d'un bord net à une lumière qui s'éteint depuis son centre. |
| Portée | `reach` | nombre de `0` à `1000` | `0` | Distance où la lumière s'arrête. 0 = jamais. |
| Ombre | `shadow` | case | décoché | Fait des ombres. Rendu à grande dynamique seulement : une lampe directional et quatre spot au plus. |
| Faisceau | `beam` | nombre de `0` à `4` | `0` | Force du faisceau dans l'air. Rendu à grande dynamique seulement. |
| Motif | `pattern` | choix : Aucun (`none`), Barres (`bars`), Points (`dots`), Feuillage (`foliage`), Rosace (`rose`), Spirale (`spiral`), Rayons (`rays`) | Aucun | Motif découpé dans un spot. Rendu à grande dynamique seulement. |

## Matière (MaterialNode)

Pose une matière existante sur un objet 3D. Si plusieurs textures ou matières sont reliées au même objet, la dernière reliée l'emporte.

### Entrées du nœud Matière

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Couleur : bleu | `color.b` | `0.8` | `0` à `1` | Bleu de la couleur, de 0 à 1. |
| Couleur : vert | `color.g` | `0.8` | `0` à `1` | Vert de la couleur, de 0 à 1. |
| Couleur : rouge | `color.r` | `0.8` | `0` à `1` | Rouge de la couleur, de 0 à 1. |
| Objet | `entity` | aucun lien | lien | Lien vers un objet : relie la sortie `entity` d'un SceneObjectNode. Ne porte pas de nombre. |
| Film | `film` | `0` | `0` à `1` | Couleurs qui glissent avec l'angle, comme l'huile ou le savon. |
| Verre | `glass` | `0` | `0` à `1` | Montre le lieu à travers l'objet. |
| Halo | `glow` | `0` | `0` à `30` | Lumière donnée par la matière. |
| Couleur de la lueur : bleu | `glow_color.b` | `1` | `0` à `1` | Bleu de cette lumière, de 0 à 1. |
| Couleur de la lueur : vert | `glow_color.g` | `1` | `0` à `1` | Vert de cette lumière, de 0 à 1. |
| Couleur de la lueur : rouge | `glow_color.r` | `1` | `0` à `1` | Rouge de cette lumière, de 0 à 1. |
| Grain | `grain` | `10` | `0.5` à `60` | Taille des veines, des plaques ou des craquelures. |
| Métal | `metal` | `0` | `0` à `1` | 0 = pierre, plastique, verre. 1 = métal nu. |
| Opacité | `opacity` | `1` | `0` à `1` | Montre la scène à travers l'objet : 1 = opaque. |
| Relief | `relief` | `1` | `0` à `3` | Profondeur apparente des bosses. |
| Rugosité | `roughness` | `0.5` | `0` à `1` | 0 = miroir, 1 = craie. |
| Répétitions en largeur | `tile_x` | `1` | `0.1` à `20` | Répétitions des images, en largeur. |
| Répétitions en hauteur | `tile_y` | `1` | `0.1` à `20` | Répétitions des images, en hauteur. |
| Vernis | `varnish` | `0` | `0` à `1` | Couche de vernis par-dessus. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages du nœud Matière

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Matière | `material` | matière | (vide) | Matière à poser. Les réglages qui suivent n'agissent que sur les matières physiques `Matter/…`. |
| Objets reliés | `target_entity` | texte | *(lecture seule)* | Les objets reliés, affichés pour information. |
| Couleur | `color` | couleur | `0.8 0.8 0.8 1` | Couleur de la matière. |
| Métal | `metal` | nombre de `0` à `1` | `0` | 0 = pierre, plastique, verre. 1 = métal nu. |
| Rugosité | `roughness` | nombre de `0` à `1` | `0.5` | 0 = miroir, 1 = craie. |
| Relief | `relief` | nombre de `0` à `3` | `1` | Profondeur apparente des bosses. |
| Halo | `glow` | nombre de `0` à `30` | `0` | Lumière donnée par la matière. |
| Vernis | `varnish` | nombre de `0` à `1` | `0` | Couche de vernis par-dessus. |
| Film | `film` | nombre de `0` à `1` | `0` | Couleurs qui glissent avec l'angle, comme l'huile ou le savon. |
| Verre | `glass` | nombre de `0` à `1` | `0` | Montre le lieu à travers l'objet. |
| Opacité | `opacity` | nombre de `0` à `1` | `1` | Montre la scène à travers l'objet : 1 = opaque. |
| Grain | `grain` | nombre de `0.5` à `60` | `10` | Taille des veines, des plaques ou des craquelures. |
| Répétitions en largeur | `tile_x` | nombre de `0.1` à `20` | `1` | Répétitions des images, en largeur. |
| Répétitions en hauteur | `tile_y` | nombre de `0.1` à `20` | `1` | Répétitions des images, en hauteur. |
| Couleur de la lueur | `glow_color` | couleur | `1 1 1 1` | Couleur de cette lumière. |
| Image de couleur | `color_picture` | texture | (vide) | Image de la couleur. |
| Image de relief | `relief_picture` | texture | (vide) | Image du relief. |
| Image des parties | `parts_picture` | texture | (vide) | Image qui dit, point par point, l'ombre des creux, la rugosité et le métal. |
| Image de lueur | `glow_picture` | texture | (vide) | Image de ce qui brille. |

## Objet 3D (SceneObjectNode)

Un objet 3D dans la scène. C'est à lui que l'on relie les effets, les textures et les matières, par sa sortie `entity`.

> **Astuce.** À la création, l'objet est mis à une taille d'environ 40 unités, quel que soit son fichier.

### Entrées du nœud Objet 3D

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Source de la matière | `material_source` | aucun lien | lien | Lien vers une vidéo, une texture ou un mélange : il habille l'objet. |
| Source de la forme | `mesh_source` | aucun lien | lien | Lien vers un nœud qui fabrique une forme : elle remplace `mesh_file`. |
| Répétitions de l'image | `picture_repeat` | `1` | `0.1` à `20` | Nombre de fois où l'image se répète. |
| Taille de l'image | `picture_size` | `0` | `0` à `500` | Taille de l'image projetée ou enroulée. 0 = celle de l'objet. |
| Place X | `position.x` | `0` | `-100` à `100` | Position sur l'axe horizontal. |
| Place Y | `position.y` | `0` | `-100` à `100` | Position en hauteur. |
| Place Z | `position.z` | `0` | `-100` à `100` | Position en profondeur (positif = vers la caméra). |
| Projecteur | `projector` | aucun lien | lien | Lien vers un objet ou une lampe : l'image projetée part de là. |
| Rotation X | `rotation.x` | `0` | `-360` à `360` | Rotation autour de l'axe horizontal, en degrés. |
| Rotation Y | `rotation.y` | `0` | `-360` à `360` | Rotation autour de l'axe vertical, en degrés. |
| Rotation Z | `rotation.z` | `0` | `-360` à `360` | Rotation autour de l'axe de profondeur, en degrés. |
| Taille X | `scale.x` | calculée selon l'objet | libre | Taille sur l'axe horizontal (1 = taille du fichier). Si l'une des trois tailles est nulle ou négative, les trois sont ignorées. |
| Taille Y | `scale.y` | calculée selon l'objet | libre | Taille en hauteur. |
| Taille Z | `scale.z` | calculée selon l'objet | libre | Taille en profondeur. |
| Écran | `screen` | `1.2` | `0` à `10` | Lumière de l'image : 0 = peinte sur l'objet, plus haut = il brille comme un écran. |
| Visible | `visible` | `1` | `0` à `2` | Affiche ou cache l'objet. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Objet 3D

| Sortie | Nom technique | Rôle |
|---|---|---|
| Objet | `entity` | L'objet lui-même, à relier aux nœuds qui agissent sur lui. |

### Réglages du nœud Objet 3D

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Modèle 3D | `mesh_file` | objet 3D | `geosphere4500.mesh` | Fichier 3D affiché. |
| Matière | `material` | matière | (vide) | Matière posée sur l'objet ; vide = celle du fichier. |
| Visible | `visible` | case | coché | Affiche ou cache l'objet. |
| Attaché à | `parent_node` | texte | (vide) | Nom de l'objet auquel celui-ci est attaché. L'écrire ici ne suffit pas : attache l'objet dans [la liste des objets](../guide/objets-3d.md#la-liste-des-objets). |
| Partie de l'image | `picture_part` | entier de `0` à `32` | `0` | Partie de l'objet qui reçoit l'image : 0 = tout l'objet, 1, 2… = cette partie seulement, comme l'écran d'une télévision. |
| Pose de l'image | `picture_place` | choix : Celle du modèle (`model`), Projetée (`projected`), Enroulée (`wrapped`) | Celle du modèle | Pose de l'image : model (comme le veut le fichier 3D), projected (projetée, comme par un projecteur) ou wrapped (enroulée autour). |
| Taille de l'image | `picture_size` | nombre de `0` à `500` | `0` | Taille de l'image projetée ou enroulée. 0 = celle de l'objet. |
| Répétitions de l'image | `picture_repeat` | nombre de `0.1` à `20` | `1` | Nombre de fois où l'image se répète. |
| Écran | `screen` | nombre de `0` à `10` | `1.2` | Lumière de l'image : 0 = peinte sur l'objet, plus haut = il brille comme un écran. |

## Particules (ParticleNode)

Un petit système de particules : fumée, feu, neige, étincelles… Pour de grandes quantités, prends un [GpuParticleNode](noeuds-scene.md#grains-gpuparticlenode). Une entrée à -1 prend la valeur du modèle : voir [les particules](../guide/particules.md#les-régler-en-direct).

> **Astuce.** Pour un jet à chaque battement, relie l'`envelope` d'un BeatTriggerNode à un MapperNode, puis à `emission_rate`.

### Entrées du nœud Particules

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Couleur : opacité | `color.a` | `-1` | `-1` à `2` | Opacité, de 0 à 1 ; -1 = celle du modèle. Règle aussi les trois couleurs, sinon les particules deviennent noires. |
| Couleur : bleu | `color.b` | `-1` | `-1` à `2` | Bleu, de 0 à 1 ; -1 = couleur du modèle. Règle les trois couleurs ensemble : celles qui restent à -1 comptent pour 0. |
| Couleur : vert | `color.g` | `-1` | `-1` à `2` | Vert, de 0 à 1 ; -1 = couleur du modèle. |
| Couleur : rouge | `color.r` | `-1` | `-1` à `2` | Rouge, de 0 à 1 ; -1 = couleur du modèle. |
| Débit | `emission_rate` | `-1` | `-1` à `2` | Particules émises par seconde ; -1 = débit du modèle, 0 = plus aucune nouvelle particule, sauf si `rate_zero` vaut `ignored`. |
| Objet | `entity` | aucun lien | lien | Lien vers un objet : relie la sortie `entity` d'un SceneObjectNode. Ne porte pas de nombre. |
| Durée de vie | `lifetime` | `-1` | `-1` à `2` | Durée de vie de chaque particule, en secondes ; -1 = celle du modèle. |
| Taille des particules | `particle_size` | `-1` | `-1` à `2` | Multiplie la taille des particules ; -1 = taille du modèle. |
| Place X | `position.x` | `0` | `-100` à `100` | Position sur l'axe horizontal. |
| Place Y | `position.y` | `0` | `-100` à `100` | Position en hauteur. |
| Place Z | `position.z` | `0` | `-100` à `100` | Position en profondeur (positif = vers la caméra). |
| Vitesse | `speed` | `1` | `0` à `2` | Vitesse du temps pour les particules : 0 = figées, 2 = deux fois plus vite. |
| Vélocité | `velocity` | `-1` | `-1` à `2` | Multiplie la vitesse de départ ; -1 = vitesse du modèle. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume ou éteint le nœud. |

### Réglages du nœud Particules

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Modèle de particules | `template` | particules | `Examples/Smoke` | Modèle de particules. |
| Allumé | `enabled` | case | coché | Allume ou éteint les particules. |
| Débit à zéro | `rate_zero` | choix : Arrête l'émission (`stops`), Ignoré (`ignored`) | Arrête l'émission | Ce que fait `emission_rate` à 0 : stops (plus aucune nouvelle particule) ou ignored (le dernier débit continue). Un projet d'avant la 3.6.1 garde ignored, pour montrer la même image. |
| Objets reliés | `target_entity` | texte | *(lecture seule)* | Les objets reliés, affichés pour information. |

## Plan de caméra (ShotNode)

Un plan de caméra : une place, un mouvement et une durée calée sur la musique. Voir [les plans](../guide/cameras.md#les-plans).

> **Astuce.** Place-toi dans la vue 3D, puis clique sur **Prendre cette vue** dans l'Inspecteur.

### Entrées du nœud Plan de caméra

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Lancer | `activate` | `0` | `0` à `1` | Au-dessus de 0,5, ce plan passe à l'image. |
| Angle | `angle` | `0` | `-360` à `360` | Angle de départ autour de ce point, en degrés. |
| Ouverture | `aperture` | `0` | `0` à `1` | Flou de ce qui est loin du point regardé. 0 = tout est net. |
| Battements | `beats` | `16` | `0.25` à `128` | Durée du mouvement, en battements. |
| Raccord | `blend` | `0` | `0` à `32` | Durée du glissement depuis le plan d'avant, en battements. 0 = coupe nette. |
| Mise au point | `focus` | `0` | `-300` à `300` | Déplace le point net, devant ou derrière la cible. |
| Départ X | `from.x` | `-80` | `-80` à `160` | Place au départ, sur l'axe horizontal. |
| Départ Y | `from.y` | `25` | `0` à `50` | Place au départ, en hauteur. |
| Départ Z | `from.z` | `140` | `0` à `280` | Place au départ, en profondeur. |
| Hauteur | `height` | `25` | `-500` à `500` | Hauteur au-dessus du point regardé. |
| Hauteur d'arrivée | `height_end` | `25` | `-500` à `500` | Hauteur à la fin, pour orbit et crane. |
| Objectif | `lens` | `45` | `10` à `100` | Angle de vue vertical, en degrés : petit = rapproche, grand = montre plus large. |
| Objectif d'arrivée | `lens_end` | `0` | `0` à `100` | Angle à la fin du mouvement. 0 = ne change pas. |
| Aspect X | `look.x` | `0` | `0` à `1` | Point regardé, sur l'axe horizontal. Avec une cible reliée : décalage par rapport à elle. |
| Aspect Y | `look.y` | `0` | `0` à `1` | Point regardé, en hauteur. Avec une cible reliée : décalage par rapport à elle. |
| Aspect Z | `look.z` | `0` | `0` à `1` | Point regardé, en profondeur. Avec une cible reliée : décalage par rapport à elle. |
| Coup de zoom | `punch` | `0` | `0` à `1` | Coup de zoom : relie une grosse caisse. Il revient tout seul. |
| Retombée du zoom | `punch_fall` | `0.25` | `0.02` à `3` | Durée du retour, en secondes. |
| Force du zoom | `punch_size` | `0.18` | `0` à `0.8` | Force d'un coup entier, en proportion de l'angle. |
| Rayon | `radius` | `150` | `5` à `1000` | Distance au point regardé. |
| Roulis | `roll` | `0` | `-180` à `180` | Penche l'horizon, en degrés. |
| Secousse | `shake` | `0` | `0` à `1` | Secousse : relie une grosse caisse ou un niveau. |
| Retombée de la secousse | `shake_fall` | `0.35` | `0.02` à `3` | Durée du retour au calme, en secondes. |
| Force de la secousse | `shake_size` | `1.5` | `0` à `10` | Force d'une secousse entière, en degrés. |
| Vitesse de la secousse | `shake_speed` | `14` | `1` à `40` | Vitesse du tremblement. |
| Flou de bougé | `shutter` | `0` | `0` à `1` | Flou de mouvement. |
| Cible | `target` | aucun lien | lien | Lien vers l'objet à regarder. |
| Arrivée X | `to.x` | `80` | `0` à `160` | Place à l'arrivée, sur l'axe horizontal. |
| Arrivée Y | `to.y` | `25` | `0` à `50` | Place à l'arrivée, en hauteur. |
| Arrivée Z | `to.z` | `140` | `0` à `280` | Place à l'arrivée, en profondeur. |
| Tour | `turn` | `90` | `-720` à `720` | Degrés parcourus pendant le mouvement. |
| Caméra à l'épaule | `wobble` | `0` | `0` à `1` | Fait bouger la caméra comme à la main. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Plan de caméra

| Sortie | Nom technique | Rôle |
|---|---|---|
| En direct | `live` | Vaut 1 quand ce plan est à l'image. |
| Place X | `position.x` | Position sur l'axe horizontal. |
| Place Y | `position.y` | Position en hauteur. |
| Place Z | `position.z` | Position en profondeur (positif = vers la caméra). |

### Réglages du nœud Plan de caméra

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Sorte | `kind` | choix : Fixe (`fixed`), Orbite (`orbit`), Travelling (`travel`), Grue (`crane`), À l'épaule (`shoulder`), Vu du dessus (`top`), Trajet (`path`) | Orbite | Le mouvement : fixed (fixe), orbit (tourne autour), travel (va d'un endroit à un autre), crane (monte ou descend), shoulder (à l'épaule), top (d'en haut) ou path (suit un chemin). |
| Objectif | `lens` | nombre de `10` à `100` | `45` | Angle de vue vertical, en degrés : petit = rapproche, grand = montre plus large. |
| Objectif d'arrivée | `lens_end` | nombre de `0` à `100` | `0` | Angle à la fin du mouvement. 0 = ne change pas. |
| Battements | `beats` | nombre de `0.25` à `128` | `16` | Durée du mouvement, en battements. |
| Allure | `ease` | choix : Régulière (`even`), Douce (`smooth`), Départ lent (`start slow`), Arrivée lente (`end slow`) | Douce | Allure : even (régulière), smooth (douce aux deux bouts), start slow (départ lent), end slow (arrivée lente). |
| Ensuite | `after` | choix : Reste en place (`stay`), Recommence (`again`), Va et vient (`back and forth`), Continue (`go on`) | Reste en place | À la fin : stay (reste là), again (recommence), back and forth (allers-retours), go on (continue). |
| Raccord | `blend` | nombre de `0` à `32` | `0` | Durée du glissement depuis le plan d'avant, en battements. 0 = coupe nette. |
| Rayon | `radius` | nombre de `5` à `1000` | `150` | Distance au point regardé. |
| Angle | `angle` | nombre de `-360` à `360` | `0` | Angle de départ autour de ce point, en degrés. |
| Tour | `turn` | nombre de `-720` à `720` | `90` | Degrés parcourus pendant le mouvement. |
| Hauteur | `height` | nombre de `-500` à `500` | `25` | Hauteur au-dessus du point regardé. |
| Hauteur d'arrivée | `height_end` | nombre de `-500` à `500` | `25` | Hauteur à la fin, pour orbit et crane. |
| Roulis | `roll` | nombre de `-180` à `180` | `0` | Penche l'horizon, en degrés. |
| Caméra à l'épaule | `wobble` | nombre de `0` à `1` | `0` | Fait bouger la caméra comme à la main. |
| Éviter | `avoid` | case | coché | Avance la caméra quand un objet allait l'avaler. |
| Coup de zoom | `punch` | nombre de `0` à `1` | `0` | Coup de zoom : relie une grosse caisse. Il revient tout seul. |
| Force du zoom | `punch_size` | nombre de `0` à `0.8` | `0.18` | Force d'un coup entier, en proportion de l'angle. |
| Retombée du zoom | `punch_fall` | nombre de `0.02` à `3` | `0.25` | Durée du retour, en secondes. |
| Secousse | `shake` | nombre de `0` à `1` | `0` | Secousse : relie une grosse caisse ou un niveau. |
| Force de la secousse | `shake_size` | nombre de `0` à `10` | `1.5` | Force d'une secousse entière, en degrés. |
| Vitesse de la secousse | `shake_speed` | nombre de `1` à `40` | `14` | Vitesse du tremblement. |
| Retombée de la secousse | `shake_fall` | nombre de `0.02` à `3` | `0.35` | Durée du retour au calme, en secondes. |
| Ouverture | `aperture` | nombre de `0` à `1` | `0` | Flou de ce qui est loin du point regardé. 0 = tout est net. |
| Mise au point | `focus` | nombre de `-300` à `300` | `0` | Déplace le point net, devant ou derrière la cible. |
| Flou de bougé | `shutter` | nombre de `0` à `1` | `0` | Flou de mouvement. |

## Pose d'une matière (MaterialBridgeNode)

Relie un nœud qui produit une image (vidéo, mélange, bruit, spectrogramme…) à un objet 3D, un panneau ou un plein écran.

### Entrées du nœud Pose d'une matière

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Objet | `entity` | aucun lien | lien | Lien vers l'objet, le panneau ou le plein écran à habiller. |
| Source de la matière | `material_source` | aucun lien | lien | Lien vers un nœud qui produit une matière ou une texture : son résultat est affiché ici. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages du nœud Pose d'une matière

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Matière reçue | `material_in` | texte | (vide) | Nom d'une matière ou d'une texture, quand `material_source` n'est pas relié. |
| Objets reliés | `target_entity` | texte | *(lecture seule)* | Les objets reliés, affichés pour information. |
| Éclairage | `lighting_mode` | choix : Sans lumière (`unlit`), Éclairée par la scène (`lit`), Lumineuse (`emissive`) | Sans lumière | Éclairage d'une texture (bruit, spectrogramme, image en gris…) : unlit (image pure), lit (éclairée), emissive (brille dans le noir). Sans effet sur une vidéo ou un mélange, qui gardent leur propre éclairage. |

## Rampe de lampes (LightRigNode)

Une rampe de projecteurs, jusqu'à seize, qui balaient et s'allument tour à tour. Voir [une rampe de projecteurs](../guide/lumieres.md#une-rampe-de-projecteurs).

### Entrées du nœud Rampe de lampes

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Angle | `angle` | `14` | `1` à `120` | Largeur de chaque faisceau, en degrés. |
| Faisceau | `beam` | `1` | `0` à `4` | Force du faisceau dans l'air. Rendu à grande dynamique seulement. |
| Chenillard | `chase` | `0` | `0` à `1` | 0 = toutes allumées, 1 = la lumière court de lampe en lampe. |
| Largeur du chenillard | `chase_width` | `0.35` | `0.05` à `1` | Largeur de cette lumière qui court. |
| Couleur : bleu | `color.b` | `1` | `0` à `1` | Bleu de la couleur, de 0 à 1. |
| Couleur : vert | `color.g` | `0.6` | `0` à `1` | Vert de la couleur, de 0 à 1. |
| Couleur : rouge | `color.r` | `0.2` | `0` à `1` | Rouge de la couleur, de 0 à 1. |
| Éventail | `fan` | `0` | `-120` à `120` | Ouvre les faisceaux en éventail, de la première lampe à la dernière. |
| Dégradé | `gradient` | `1` | `0` à `1` | Dégradé de la première couleur à la seconde. 0 = toutes de la première. |
| Taille des lampes | `lamp_size` | `3` | `0` à `20` | Taille du point lumineux de chaque lampe. 0 = caché. |
| Panoramique | `pan` | `0` | `-180` à `180` | Orientation de gauche à droite, en degrés. |
| Phase | `phase` | `0` | `0` à `1` | S'ajoute à la vitesse : relie un LFO ou un séquenceur. |
| Place X | `position.x` | `0` | `-100` à `100` | Position sur l'axe horizontal. |
| Place Y | `position.y` | `40` | `-100` à `100` | Position en hauteur. |
| Place Z | `position.z` | `0` | `-100` à `100` | Position en profondeur (positif = vers la caméra). |
| Puissance | `power` | `2` | `0` à `10` | Puissance. |
| Portée | `reach` | `160` | `1` à `1000` | Distance où la lumière s'arrête. |
| Seconde couleur : bleu | `second.b` | `0.6` | `0` à `1` | Bleu de la seconde couleur, de 0 à 1. |
| Seconde couleur : vert | `second.g` | `0.2` | `0` à `1` | Vert de la seconde couleur, de 0 à 1. |
| Seconde couleur : rouge | `second.r` | `1` | `0` à `1` | Rouge de la seconde couleur, de 0 à 1. |
| Taille | `size` | `80` | `1` à `400` | Longueur de la ligne, largeur du cercle ou de la grille. |
| Douceur | `softness` | `0.4` | `0` à `1` | Douceur du bord. |
| Vitesse | `speed` | `0.25` | `0` à `4` | Vitesse du balancement et de la course, en tours par battement. |
| Écart | `spread` | `1` | `0` à `4` | Décalage d'une lampe à la suivante. 0 = toutes font la même chose en même temps. |
| Balayage | `sweep` | `0` | `0` à `90` | Amplitude du balancement, en degrés. |
| Cible | `target` | aucun lien | lien | Lien vers un objet : toutes les lampes le visent. |
| Inclinaison | `tilt` | `0` | `-120` à `120` | Inclinaison : 0 = vers le bas, 90 = vers l'avant. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages du nœud Rampe de lampes

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Disposition | `layout` | choix : Ligne (`line`), Cercle (`circle`), Grille (`grid`) | Ligne | En ligne (line), en cercle (circle) ou en grille (grid). |
| Nombre | `count` | entier de `1` à `16` | `8` | Nombre de lampes. |
| Taille | `size` | nombre de `1` à `400` | `80` | Longueur de la ligne, largeur du cercle ou de la grille. |
| Puissance | `power` | nombre de `0` à `10` | `2` | Puissance. |
| Couleur | `color` | couleur | `0.2 0.6 1 1` | Couleur. |
| Seconde couleur | `second` | couleur | `1 0.2 0.6 1` | Seconde couleur. |
| Dégradé | `gradient` | nombre de `0` à `1` | `1` | Dégradé de la première couleur à la seconde. 0 = toutes de la première. |
| Angle | `angle` | nombre de `1` à `120` | `14` | Largeur de chaque faisceau, en degrés. |
| Douceur | `softness` | nombre de `0` à `1` | `0.4` | Douceur du bord. |
| Portée | `reach` | nombre de `1` à `1000` | `160` | Distance où la lumière s'arrête. |
| Faisceau | `beam` | nombre de `0` à `4` | `1` | Force du faisceau dans l'air. Rendu à grande dynamique seulement. |
| Motif | `pattern` | choix : Aucun (`none`), Barres (`bars`), Points (`dots`), Feuillage (`foliage`), Rosace (`rose`), Spirale (`spiral`), Rayons (`rays`) | Aucun | Motif découpé dans chaque faisceau. Rendu à grande dynamique seulement. |
| Ombre | `shadow` | case | décoché | Les quatre premières lampes font des ombres. Rendu à grande dynamique seulement. |
| Panoramique | `pan` | nombre de `-180` à `180` | `0` | Orientation de gauche à droite, en degrés. |
| Inclinaison | `tilt` | nombre de `-120` à `120` | `0` | Inclinaison : 0 = vers le bas, 90 = vers l'avant. |
| Éventail | `fan` | nombre de `-120` à `120` | `0` | Ouvre les faisceaux en éventail, de la première lampe à la dernière. |
| Balayage | `sweep` | nombre de `0` à `90` | `0` | Amplitude du balancement, en degrés. |
| Chenillard | `chase` | nombre de `0` à `1` | `0` | 0 = toutes allumées, 1 = la lumière court de lampe en lampe. |
| Largeur du chenillard | `chase_width` | nombre de `0.05` à `1` | `0.35` | Largeur de cette lumière qui court. |
| Écart | `spread` | nombre de `0` à `4` | `1` | Décalage d'une lampe à la suivante. 0 = toutes font la même chose en même temps. |
| Vitesse | `speed` | nombre de `0` à `4` | `0.25` | Vitesse du balancement et de la course, en tours par battement. |
| Phase | `phase` | nombre de `0` à `1` | `0` | S'ajoute à la vitesse : relie un LFO ou un séquenceur. |
| Taille des lampes | `lamp_size` | nombre de `0` à `20` | `3` | Taille du point lumineux de chaque lampe. 0 = caché. |

## Rubans (RibbonNode)

Des rubans de lumière qui suivent un chemin, un objet ou des particules. Voir [des rubans](../guide/essaims-formes.md#des-rubans).

### Entrées du nœud Rubans

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Couleur : bleu | `color.b` | `1` | `0` à `1` | Bleu de la couleur, de 0 à 1. |
| Couleur : vert | `color.g` | `0.8` | `0` à `1` | Vert de la couleur, de 0 à 1. |
| Couleur : rouge | `color.r` | `0.2` | `0` à `1` | Rouge de la couleur, de 0 à 1. |
| Suivre | `follow` | aucun lien | lien | Lien vers un objet ou des particules : les rubans les suivent. |
| Halo | `glow` | `1.5` | `0` à `10` | Force de leur lumière. |
| Longueur | `length` | `2` | `0.05` à `16` | Longueur, en battements, de la tête à la queue. |
| Opacité | `opacity` | `0.8` | `0` à `1` | Opacité. |
| Place X | `position.x` | `0` | `-100` à `100` | Position sur l'axe horizontal. |
| Place Y | `position.y` | `0` | `-100` à `100` | Position en hauteur. |
| Place Z | `position.z` | `0` | `-100` à `100` | Position en profondeur (positif = vers la caméra). |
| Pulsation | `pulse` | `0` | `0` à `1` | Des grains de lumière courent le long des rubans. |
| Rotation X | `rotation.x` | `0` | `-360` à `360` | Rotation autour de l'axe horizontal, en degrés. |
| Rotation Y | `rotation.y` | `0` | `-360` à `360` | Rotation autour de l'axe vertical, en degrés. |
| Rotation Z | `rotation.z` | `0` | `-360` à `360` | Rotation autour de l'axe de profondeur, en degrés. |
| Seconde couleur : bleu | `second.b` | `0.7` | `0` à `1` | Bleu de la seconde couleur, de 0 à 1. |
| Seconde couleur : vert | `second.g` | `0.2` | `0` à `1` | Vert de la seconde couleur, de 0 à 1. |
| Seconde couleur : rouge | `second.r` | `1` | `0` à `1` | Rouge de la seconde couleur, de 0 à 1. |
| Taille | `size` | `60` | `0.1` à `500` | Taille du chemin. |
| Son | `sound` | `0` | `0` à `5` | Les rubans s'élargissent avec le son, chacun avec sa note. |
| Vitesse | `speed` | `0.25` | `-4` à `4` | Vitesse le long du chemin, en tours par battement. |
| Écart | `spread` | `0.35` | `0` à `2` | Écart entre les rubans. |
| Affinage | `taper` | `1` | `0` à `1` | 1 = la queue finit en pointe, 0 = même largeur partout. |
| Largeur | `width` | `0.8` | `0.01` à `200` | Largeur d'un ruban. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Rubans

| Sortie | Nom technique | Rôle |
|---|---|---|
| Objet | `entity` | Les rubans eux-mêmes. |

### Réglages du nœud Rubans

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Trajet | `path` | choix : Dérive (`drift`), Entrelacs (`knot`), Spirale (`spiral`), Orbite (`orbit`), Vague (`wave`) | Dérive | Chemin suivi quand rien n'est relié à `follow` : drift (au fil de l'air), knot (nœud), spiral, orbit ou wave. |
| Nombre | `count` | entier de `1` à `128` | `12` | Nombre de rubans. |
| Taille | `size` | nombre de `0.1` à `500` | `60` | Taille du chemin. |
| Écart | `spread` | nombre de `0` à `2` | `0.35` | Écart entre les rubans. |
| Vitesse | `speed` | nombre de `-4` à `4` | `0.25` | Vitesse le long du chemin, en tours par battement. |
| Longueur | `length` | nombre de `0.05` à `16` | `2` | Longueur, en battements, de la tête à la queue. |
| Largeur | `width` | nombre de `0.01` à `200` | `0.8` | Largeur d'un ruban. |
| Affinage | `taper` | nombre de `0` à `1` | `1` | 1 = la queue finit en pointe, 0 = même largeur partout. |
| Couleur | `color` | couleur | `0.2 0.8 1 1` | Couleur. |
| Seconde couleur | `second` | couleur | `1 0.2 0.7 1` | Seconde couleur. |
| Halo | `glow` | nombre de `0` à `10` | `1.5` | Force de leur lumière. |
| Opacité | `opacity` | nombre de `0` à `1` | `0.8` | Opacité. |
| Pulsation | `pulse` | nombre de `0` à `1` | `0` | Des grains de lumière courent le long des rubans. |
| Son | `sound` | nombre de `0` à `5` | `0` | Les rubans s'élargissent avec le son, chacun avec sa note. |

## Scène (SceneNode)

Une scène : un monde à part, avec ses objets, ses lumières et sa caméra. Voir [les scènes](../guide/scenes-partition.md#créer-une-scène).

> **Astuce.** Ne le crée pas à la main : choisis des nœuds, puis clic droit, **Scène > Faire une scène de la sélection**.

### Entrées du nœud Scène

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Lancer | `activate` | `0` | `0` à `1` | Le passage de 0 à 1 met la scène à l'écran. |
| Source du masque | `mask_source` | aucun lien | lien | Lien vers un nœud qui donne une image ou une vidéo : ses parties sombres changent d'abord, avec la transition `mask`. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Scène

| Sortie | Nom technique | Rôle |
|---|---|---|
| À l'image | `active` | Vaut 1 quand la scène est à l'écran. |
| Battement | `beat` | Battements écoulés depuis son entrée. |
| Entrée en scène | `entered` | Vaut 1 pendant une image, quand la scène entre. |
| Présence | `presence` | Part de l'image prise par la scène, de 0 à 1. Change pendant une transition. |

### Réglages du nœud Scène

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Transition | `transition` | choix : Coupe (`cut`), Fondu (`crossfade`), Fondu au noir (`fade_black`), Flash (`flash`), Volet (`wipe`), Zoom (`zoom`), Glitch (`glitch`), Masque (`mask`) | Coupe | Façon d'entrer quand la scène est lancée à la main, par un pad ou par un lien. Une section de la partition a la sienne. |
| Battements | `beats` | nombre de `0` à `32` | `2` | Durée de cette transition, en battements. |
| Masque | `mask` | texture | (vide) | Image de la transition `mask`. Vide : une tache d'encre part du centre. |
| Fond | `background` | couleur | `0 0 0 1` | Couleur du fond. |

## Set de textures (TextureSetNode)

Des couples « image grise + image couleur + facteur », faits pour nourrir un TextureBlendNode. Reproduit les « Fanions » de 2006.

### Entrées du nœud Set de textures

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Aller au numéro | `goto_index` | `-1` | `-1` à `2` | Va à ce couple ; -1 = sans effet. |
| Suivant | `next` | `0` | `0` à `1` | Le passage de 0 à 1 passe au couple suivant. |
| Précédent | `prev` | `0` | `0` à `1` | Le passage de 0 à 1 revient au couple précédent. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Set de textures

| Sortie | Nom technique | Rôle |
|---|---|---|
| Numéro en cours | `current_index` | Numéro du couple en cours. |
| Dosage | `factor` | Facteur en cours, à relier à `factor` d'un TextureBlendNode. |
| Texture A prête | `texture_a_ready` | Vaut 1 quand l'image grise est chargée et affichée. À relier à `tex_a_source` d'un TextureBlendNode. |
| Texture B prête | `texture_b_ready` | Vaut 1 quand l'image couleur est chargée et affichée. À relier à `tex_b_source`. |
| Avancée de la transition | `transition_progress` | Avancement du fondu, de 0 à 1. |

### Réglages du nœud Set de textures

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Presets | `presets` | texte | (vide) | Couples `gris\|couleur\|facteur` séparés par `;`. Le facteur multiplie la vitesse de la couche B ; négatif = sens opposé. |
| Durée de la transition | `transition_time` | nombre de `0` à `10` | `1` | Durée du fondu entre deux couples, en secondes. |
| Paire en cours | `current_index_param` | entier de `0` à `999` | *(lecture seule)* | Numéro du couple en cours. |
| Texture A en cours | `current_texture_a` | texte | *(lecture seule)* | Image grise en cours. |
| Texture B en cours | `current_texture_b` | texte | *(lecture seule)* | Image couleur en cours. |
| Dosage en cours | `current_factor` | nombre de `0` à `1` | *(lecture seule)* | Facteur en cours. |

## Suite de textures (TextureCycleNode)

Une liste de textures qui défile, à la main, au tempo ou au son.

### Entrées du nœud Suite de textures

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Battement | `beat` | `0` | `0` à `1` | Impulsion qui fait avancer, en mode audio_triggered. |
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Aller au numéro | `goto_index` | `-1` | `-1` à `2` | Va à cette texture, avec le passage en douceur ; -1 = sans effet. |
| Numéro | `index` | `0` | `0` à `1` | Numéro de la texture choisie, à partir de 0. Le changement est immédiat. |
| Suivant | `next` | `0` | `0` à `1` | Le passage de 0 à 1 passe à la suivante. |
| Précédent | `prev` | `0` | `0` à `1` | Le passage de 0 à 1 revient à la précédente. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Suite de textures

| Sortie | Nom technique | Rôle |
|---|---|---|
| Numéro en cours | `current_index` | Numéro de la texture affichée. |
| Numéro suivant | `next_index` | Numéro de la prochaine texture. |
| Texture prête | `texture_ready` | Vaut 1 quand la texture choisie est chargée et affichée. |
| Avancée de la transition | `transition_progress` | Avancement du passage, de 0 à 1. |

### Réglages du nœud Suite de textures

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Textures | `textures` | texte | (vide) | Fichiers image, séparés par des points-virgules. |
| Mode | `mode` | choix : À la suite (`sequential`), Au hasard (`random`), Au tempo (`bpm_synced`), Au son (`audio_triggered`) | À la suite | Avance : sequential (à la suite), random (au hasard), bpm_synced (au tempo), audio_triggered (à chaque impulsion sur `beat`). |
| Durée de la transition | `transition_time` | nombre de `0` à `10` | `1` | Durée du passage d'une texture à l'autre, en secondes. |
| Avance au tempo | `auto_advance_bpm` | nombre de `0` à `4` | `0` | En mode bpm_synced, nombre de textures par battement ; 0 = pas d'avance automatique. |
| Tirage | `random_seed` | entier de `0` à `1000000` | `0` | Numéro du tirage au hasard. |
| Texture en cours | `current_texture` | texte | *(lecture seule)* | Texture affichée. |
| Texture suivante | `next_texture` | texte | *(lecture seule)* | Prochaine texture. |

## Texte 3D (TextNode)

Un titre en lettres solides, que l'on éclaire et que l'on anime. Voir [un titre en relief](../guide/essaims-formes.md#un-titre-en-relief).

> **Astuce.** Fais monter `appeared` de 0 à 1 par une courbe : les lettres entrent une à une.

### Entrées du nœud Texte 3D

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Part apparue | `appeared` | `1` | `0` à `1` | Arrivée des lettres, l'une après l'autre : 0 = aucune, 1 = toutes. |
| Biseau | `bevel` | `0.025` | `0` à `0.1` | Largeur des bords taillés, qui accrochent la lumière. |
| Éclatement | `burst` | `0` | `0` à `20` | Projette les lettres. |
| Profondeur | `depth` | `0.35` | `0` à `3` | Épaisseur, en proportion de cette hauteur. 0 = plat. |
| Halo | `glow` | `1` | `0` à `10` | Multiplie la lumière de la matière. |
| Hauteur de ligne | `line_height` | `1.45` | `0.5` à `4` | Espace entre les lignes. |
| Source de la matière | `material_source` | aucun lien | lien | Lien vers un nœud qui produit une matière ou une texture : son résultat est affiché ici. |
| Place X | `position.x` | `0` | `-100` à `100` | Position sur l'axe horizontal. |
| Place Y | `position.y` | `0` | `-100` à `100` | Position en hauteur. |
| Place Z | `position.z` | `0` | `-100` à `100` | Position en profondeur (positif = vers la caméra). |
| Rotation X | `rotation.x` | `0` | `-360` à `360` | Rotation autour de l'axe horizontal, en degrés. |
| Rotation Y | `rotation.y` | `0` | `-360` à `360` | Rotation autour de l'axe vertical, en degrés. |
| Rotation Z | `rotation.z` | `0` | `-360` à `360` | Rotation autour de l'axe de profondeur, en degrés. |
| Écran | `screen` | `1.5` | `0` à `10` | Lumière de l'image reliée : 0 = peinte sur les lettres, plus haut = elles brillent comme un écran. |
| Taille | `size` | `14` | `0.1` à `200` | Hauteur d'une majuscule. |
| Son | `sound` | `0` | `0` à `3` | Chaque lettre grandit avec sa propre note. |
| Espacement | `spacing` | `0.06` | `-0.3` à `3` | Espace entre les lettres. |
| Balancement | `sway` | `0` | `0` à `90` | Les lettres pivotent sur elles-mêmes, de tant de degrés. |
| Vague | `wave` | `0` | `0` à `3` | Les lettres montent et descendent tour à tour. |
| Vitesse de la vague | `wave_speed` | `0.5` | `-4` à `4` | Vagues par battement. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Texte 3D

| Sortie | Nom technique | Rôle |
|---|---|---|
| Objet | `entity` | Le texte lui-même, à relier aux nœuds qui agissent sur un objet. |

### Réglages du nœud Texte 3D

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Texte | `text` | texte | `BBFX` | Le texte. `\n` passe à la ligne. |
| Police | `font` | texte | `Anton-Regular.ttf` | Police : une police du pack, ou le chemin d'un fichier .ttf ou .otf. |
| Taille | `size` | nombre de `0.1` à `200` | `14` | Hauteur d'une majuscule. |
| Profondeur | `depth` | nombre de `0` à `3` | `0.35` | Épaisseur, en proportion de cette hauteur. 0 = plat. |
| Biseau | `bevel` | nombre de `0` à `0.1` | `0.025` | Largeur des bords taillés, qui accrochent la lumière. |
| Espacement | `spacing` | nombre de `-0.3` à `3` | `0.06` | Espace entre les lettres. |
| Hauteur de ligne | `line_height` | nombre de `0.5` à `4` | `1.45` | Espace entre les lignes. |
| Entrée des lettres | `entrance` | choix : Montent (`rise`), Tombent (`fall`), Grandissent (`grow`), Tournent (`spin`), Se rassemblent (`gather`), Se tapent (`type`) | Montent | Entrée des lettres : rise (elles montent), fall (elles tombent), grow (elles grandissent), spin (elles tournent), gather (elles se rassemblent) ou type (à la machine à écrire). |
| Part apparue | `appeared` | nombre de `0` à `1` | `1` | Arrivée des lettres, l'une après l'autre : 0 = aucune, 1 = toutes. |
| Vague | `wave` | nombre de `0` à `3` | `0` | Les lettres montent et descendent tour à tour. |
| Vitesse de la vague | `wave_speed` | nombre de `-4` à `4` | `0.5` | Vagues par battement. |
| Balancement | `sway` | nombre de `0` à `90` | `0` | Les lettres pivotent sur elles-mêmes, de tant de degrés. |
| Son | `sound` | nombre de `0` à `3` | `0` | Chaque lettre grandit avec sa propre note. |
| Éclatement | `burst` | nombre de `0` à `20` | `0` | Projette les lettres. |
| Matière | `material` | matière | `Matter/Chrome` | Matière des lettres. |
| Écran | `screen` | nombre de `0` à `10` | `1.5` | Lumière de l'image reliée : 0 = peinte sur les lettres, plus haut = elles brillent comme un écran. |
| Halo | `glow` | nombre de `0` à `10` | `1` | Multiplie la lumière de la matière. |

## Texture (TextureNode)

Pose une texture sur un objet 3D. Si plusieurs textures ou matières sont reliées au même objet, la dernière reliée l'emporte.

### Entrées du nœud Texture

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Objet | `entity` | aucun lien | lien | Lien vers un objet : relie la sortie `entity` d'un SceneObjectNode. Ne porte pas de nombre. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages du nœud Texture

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Texture | `texture` | texture | (vide) | Image à poser. |
| Éclairage | `lighting_mode` | choix : Sans lumière (`unlit`), Éclairée par la scène (`lit`), Lumineuse (`emissive`) | Éclairée par la scène | Éclairage : unlit (image pure), lit (éclairée par les lumières), emissive (brille dans le noir). |
| Objets reliés | `target_entity` | texte | *(lecture seule)* | Les objets reliés, affichés pour information. |
