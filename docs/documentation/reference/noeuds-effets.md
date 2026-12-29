# Nœuds : les déformations et les textures

Catégorie **Effets** du menu **Créer un nœud**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [Changement de teinte](#changement-de-teinte-colorshiftnode), [Déformation](#déformation-deformnode), [Déformation Perlin](#déformation-perlin-perlinfxnode), [Feedback](#feedback-texturefeedbacknode), [Mélange de textures](#mélange-de-textures-textureblendnode), [Noir et blanc](#noir-et-blanc-grayscalenode), [Shader](#shader-shaderfxnode), [Spectrogramme](#spectrogramme-spectrogramtexturenode), [Texture de bruit](#texture-de-bruit-noisetexturenode), [Texture unie](#texture-unie-textureblitternode), [Vague](#vague-wavevertexshader).

## Changement de teinte (ColorShiftNode)

Change la couleur de toutes les matières d'un objet. Les couleurs d'origine reviennent quand on le débranche ou qu'on l'éteint.

> **Astuce.** Relie `time.total` multiplié par 30 à `hue_shift` pour un arc-en-ciel lent.

### Entrées du nœud Changement de teinte

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Luminosité | `brightness` | `1` | `0` à `2` | Luminosité : 0 = noir, 1 = couleur pleine. |
| Objet | `entity` | aucun lien | lien | Lien vers un objet : relie la sortie `entity` d'un SceneObjectNode. Ne porte pas de nombre. |
| Décalage de teinte | `hue_shift` | `0` | `0` à `1` | Teinte, en degrés (0 = rouge, 120 = vert, 240 = bleu). Au-delà de 360, le tour recommence. |
| Saturation | `saturation` | `1` | `0` à `2` | Vivacité de la couleur : 0 = gris, 1 = couleur pleine. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

## Déformation (DeformNode)

Tord, coupe, fait fondre ou éclater l'objet relié, avec la musique. Voir [déformer un objet](../guide/essaims-formes.md#déformer-un-objet).

### Entrées du nœud Déformation

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Intensité | `amount` | `0.5` | `0` à `2` | Force. |
| Détail | `detail` | `4` | `1` à `24` | Nombre de tranches, de morceaux ou de vagues. |
| Objet | `entity` | aucun lien | lien | Lien vers un objet : relie la sortie `entity` d'un SceneObjectNode. Ne porte pas de nombre. |
| Coups | `hits` | `0.5` | `0` à `3` | Sursaute à chaque grosse caisse. |
| Son | `sound` | `0.5` | `0` à `3` | Chaque hauteur de l'objet suit sa propre note. |
| Vitesse | `speed` | `0.25` | `-4` à `4` | Vitesse de son propre mouvement, en tours par battement. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages du nœud Déformation

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Sorte | `kind` | choix : Torsion (`twist`), Balancement (`sway`), Fonte (`melt`), Tranches (`slices`), Éclats (`shatter`), Respiration (`breathe`), Ondes (`ripple`) | Torsion | La déformation : twist (torsion), sway (balancement), melt (fonte), slices (tranches), shatter (éclats), breathe (respiration) ou ripple (ondes). |
| Intensité | `amount` | nombre de `0` à `2` | `0.5` | Force. |
| Détail | `detail` | nombre de `1` à `24` | `4` | Nombre de tranches, de morceaux ou de vagues. |
| Vitesse | `speed` | nombre de `-4` à `4` | `0.25` | Vitesse de son propre mouvement, en tours par battement. |
| Son | `sound` | nombre de `0` à `3` | `0.5` | Chaque hauteur de l'objet suit sa propre note. |
| Coups | `hits` | nombre de `0` à `3` | `0.5` | Sursaute à chaque grosse caisse. |
| Objets reliés | `target_entity` | texte | *(lecture seule)* | Les objets reliés, affichés pour information. |

## Déformation Perlin (PerlinFxNode)

Déforme un objet 3D avec un bruit de Perlin : bosses, pointes, respiration. C'est l'effet signature de BBFx.

> **Astuce.** Relie `entity` d'un SceneObjectNode, puis pilote `displacement` avec un BeatTriggerNode ou un niveau sonore.

### Entrées du nœud Déformation Perlin

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Finesse du bruit | `density` | `4` | `0` à `8` | Largeur des bosses : plus haut = bosses plus larges et moins nombreuses. |
| Amplitude | `displacement` | `0.15` | `0` à `1` | Hauteur des bosses, en proportion de la taille de l'objet (0,25 = un quart). |
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Objet | `entity` | aucun lien | lien | Lien vers un objet : relie la sortie `entity` d'un SceneObjectNode. Ne porte pas de nombre. |
| Vitesse du bruit | `timeDensity` | `1.67` | `0` à `3.34` | Lenteur du bruit : plus haut = plus lent, plus bas = plus rapide. À 0, le bruit va comme à 1. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Déformation Perlin

| Sortie | Nom technique | Rôle |
|---|---|---|
| Forme recalculée | `mesh_dirty` | Vaut 1 à chaque image où la forme a été recalculée. |

### Réglages du nœud Déformation Perlin

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Objets reliés | `target_entity` | texte | *(lecture seule)* | Les objets reliés, affichés pour information. |

## Feedback (TextureFeedbackNode)

Garde l'image précédente et la redessine en la zoomant, la tournant ou la décalant : traînées et tunnels.

### Entrées du nœud Feedback

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Effacer | `clear` | `0` | `0` à `1` | Le passage de 0 à 1 efface la traînée. |
| Retombée | `decay` | `0.95` | `0` à `1` | Part de l'image précédente gardée : 0,95 = longue traînée, 0 = aucune. |
| Amplitude X | `displacement.x` | `0` | `0` à `1` | Décalage horizontal ajouté à chaque image, en part de la largeur : 0,01 = un centième. |
| Amplitude Y | `displacement.y` | `0` | `0` à `1` | Décalage vertical ajouté à chaque image, en part de la hauteur. |
| Rotation | `rotate` | `0` | `0` à `1` | Rotation ajoutée à chaque image, en radians. |
| Texture source | `source_texture` | aucun lien | lien | Lien vers le nœud qui produit l'image de départ : une vidéo, un bruit, un spectre… Sans lien, la traînée s'efface. |
| Zoom | `zoom` | `1` | `0.5` à `2` | Agrandissement à chaque image : plus de 1 = vers l'extérieur. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Feedback

| Sortie | Nom technique | Rôle |
|---|---|---|
| Matière prête | `material_ready` | Vaut 1 quand la matière est prête. |

### Réglages du nœud Feedback

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Retombée | `decay` | nombre de `0` à `1` | `0.95` | Part de l'image précédente gardée : 0,95 = longue traînée, 0 = aucune. |
| Zoom | `zoom` | nombre de `0.5` à `2` | `1` | Agrandissement à chaque image : plus de 1 = vers l'extérieur. |
| Mode de mélange | `blend_mode` | choix : Addition (`additive`), Écran (`screen`), Le plus clair (`max`) | Écran | Mélange avec la trace : additive (les lumières s'ajoutent), screen (plus doux), max (la plus claire des deux). |
| Matière produite | `material_out` | texte | *(lecture seule)* | Nom de la matière produite, affiché pour information. MaterialBridgeNode la lit tout seul. |
| Texture produite | `texture_out` | texte | *(lecture seule)* | Nom de la texture produite, affiché pour information. MaterialBridgeNode la lit tout seul. |

## Mélange de textures (TextureBlendNode)

Mélange deux textures A et B à travers un masque, avec défilement, rotation et taille pour chacune. C'est le « TextureFader » de 2006. Si une image manque, le nœud affiche `texture not found` avec son nom et garde l'image d'avant.

> **Astuce.** Relie un TextureCycleNode à `tex_a_source` et envoie le résultat dans un FullscreenOverlayNode.

### Entrées du nœud Mélange de textures

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Durée de l'image | `dt` | durée de l'image | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Dosage | `factor` | `1` | `0` à `2` | Multiplie la vitesse de défilement de B. Négatif = sens opposé. |
| Masque : décalage X | `mask_offset_u` | `0` | `0` à `1` | Décalage horizontal du masque. |
| Masque : vitesse X | `mask_offset_u_speed` | `0` | `0` à `1` | Vitesse horizontale du masque, par seconde. |
| Masque : décalage Y | `mask_offset_v` | `0` | `0` à `1` | Décalage vertical du masque. |
| Masque : vitesse Y | `mask_offset_v_speed` | `0` | `0` à `1` | Vitesse verticale du masque, par seconde. |
| A : rotation | `rotate_a` | `0` | `0` à `1` | Rotation de A, en radians : 3,14 = un demi-tour. |
| A : vitesse de rotation | `rotate_a_speed` | `0` | `0` à `1` | Vitesse de rotation de A, en radians par seconde. |
| B : rotation | `rotate_b` | `0` | `0` à `1` | Rotation de B, en radians. |
| B : vitesse de rotation | `rotate_b_speed` | `0` | `0` à `1` | Vitesse de rotation de B, en radians par seconde. |
| A : défilement X | `scroll_u_a` | `0` | `0` à `1` | Décalage horizontal de A. |
| A : vitesse X | `scroll_u_a_speed` | `0` | `0` à `1` | Vitesse horizontale de A, par seconde. |
| B : défilement X | `scroll_u_b` | `0` | `0` à `1` | Décalage horizontal de B. |
| B : vitesse X | `scroll_u_b_speed` | `0` | `0` à `1` | Vitesse horizontale de B, par seconde. |
| A : défilement Y | `scroll_v_a` | `0` | `0` à `1` | Décalage vertical de A. |
| A : vitesse Y | `scroll_v_a_speed` | `0` | `0` à `1` | Vitesse verticale de A, par seconde. |
| B : défilement Y | `scroll_v_b` | `0` | `0` à `1` | Décalage vertical de B. |
| B : vitesse Y | `scroll_v_b_speed` | `0` | `0` à `1` | Vitesse verticale de B, par seconde. |
| Source de A | `tex_a_source` | aucun lien | lien | Lien vers un nœud qui produit une texture : il remplace `tex_a`. |
| Source de B | `tex_b_source` | aucun lien | lien | Lien vers un nœud qui produit une texture : il remplace `tex_b`. |
| A : échelle X | `tex_scale_u_a` | `1` | `0` à `2` | Largeur de A : 2 = deux fois plus large, 0,5 = répétée deux fois. |
| B : échelle X | `tex_scale_u_b` | `1` | `0` à `2` | Largeur de B, de la même façon. |
| A : échelle Y | `tex_scale_v_a` | `1` | `0` à `2` | Hauteur de A, de la même façon. |
| B : échelle Y | `tex_scale_v_b` | `1` | `0` à `2` | Hauteur de B, de la même façon. |
| Force du défilement X | `u_amp` | `10` | `0` à `20` | Vitesse horizontale à ne pas dépasser, dans les deux sens. |
| Force du défilement Y | `v_amp` | `10` | `0` à `20` | Vitesse verticale à ne pas dépasser, dans les deux sens. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Mélange de textures

| Sortie | Nom technique | Rôle |
|---|---|---|
| Matière prête | `material_ready` | Vaut 1 quand la matière est prête. |

### Réglages du nœud Mélange de textures

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Texture A | `tex_a` | texture | `BumpyMetal.jpg` | Texture A. |
| Texture B | `tex_b` | texture | `Water01.jpg` | Texture B. |
| Masque | `mask` | texture | `gradient.png` | Texture du masque : là où il est opaque, B se mêle à A ; ailleurs, on voit A seule. |
| Mode de mélange | `blend_mode` | choix : Transparence (`alpha`), Addition (`add`), Multiplication (`multiply`), Écran (`screen`) | Transparence | Ce qu'on voit là où le masque est opaque : alpha (B à la place de A), add (A + B), multiply (A × B, plus sombre), screen (A et B superposées, plus clair). |
| Masque inversé | `mask_invert` | case | décoché | Inverse le masque : B se montre là où il est transparent. |
| Matière produite | `material_out` | texte | *(lecture seule)* | Nom de la matière produite, affiché pour information. MaterialBridgeNode la lit tout seul. |
| Texture produite | `texture_out` | texte | *(lecture seule)* | Nom de la texture produite, affiché pour information. MaterialBridgeNode la lit tout seul. |

## Noir et blanc (GrayscaleNode)

Fabrique une copie en noir et blanc d'une image ou d'une vidéo.

### Entrées du nœud Noir et blanc

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Intensité | `intensity` | `1` | `0` à `4` | Luminosité du résultat : plus de 1 éclaircit, moins de 1 assombrit. |
| Dosage | `mix` | `1` | `0` à `1` | Dosage : 0 = couleurs d'origine, 1 = noir et blanc. |
| Source | `source` | aucun lien | lien | Lien vers une vidéo, un bruit, un spectre… : son image devient grise. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Noir et blanc

| Sortie | Nom technique | Rôle |
|---|---|---|
| Texture prête | `texture_ready` | Vaut 1 quand la texture est prête. |

### Réglages du nœud Noir et blanc

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Texture source | `source_texture` | texture | (vide) | Image de départ, quand rien n'est relié à `source`. |
| Dosage | `mix` | nombre de `0` à `1` | `1` | Dosage : 0 = couleurs d'origine, 1 = noir et blanc. |
| Intensité | `intensity` | nombre de `0` à `4` | `1` | Luminosité du résultat : plus de 1 éclaircit, moins de 1 assombrit. |
| Texture produite | `texture_out` | texte | *(lecture seule)* | Nom de la texture produite, affiché pour information. MaterialBridgeNode la lit tout seul. |

## Shader (ShaderFxNode)

Applique un shader livré ou écrit par toi à un objet 3D. Il passe par-dessus la matière et les images de l'objet. Chaque réglage décimal du shader devient une entrée du nœud.

> **Astuce.** Le plus simple est de passer par la Galerie de shaders, ou de glisser un shader depuis le panneau Ressources. Les entrées `bass`, `mid` et `high` non reliées battent au tempo.

### Entrées du nœud Shader

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Amplitude | `displacement` | `0` | `0` à `1` | Réglage du shader d'office : force de la déformation. |
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Objet | `entity` | aucun lien | lien | Lien vers un objet : relie la sortie `entity` d'un SceneObjectNode. Ne porte pas de nombre. |
| Fréquence | `frequency` | `0` | `0` à `1` | Réglage du shader d'office : finesse du motif. |
| Vitesse | `speed` | `0` | `0` à `1` | Réglage du shader d'office : vitesse. |
| Temps | `time` | `0` | `0` à `1` | Temps donné au shader, en secondes. Reliée, cette entrée le conduit seule ; sinon, sa valeur s'ajoute au temps compté par le nœud. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages du nœud Shader

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Objets reliés | `target_entity` | texte | *(lecture seule)* | Les objets reliés, affichés pour information. |
| Shader de déformation | `vert_shader` | shader | *(lecture seule)* | Shader de forme (sommets) utilisé, choisi à la création. |
| Shader de couleur | `frag_shader` | shader | *(lecture seule)* | Shader de couleur (pixels) utilisé, choisi à la création. |

## Spectrogramme (SpectrogramTextureNode)

Dessine le son en image : les fréquences dans une direction, le temps dans l'autre. Sans son relié, un signal d'essai s'affiche. Pour voir le morceau du projet, mets l'AudioCaptureNode sur `music`.

### Entrées du nœud Spectrogramme

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Son | `audio` | aucun lien | lien | Lien vers un AudioCaptureNode ou un AudioAnalyzerNode. |
| Décalage du temps | `time_offset` | `0` | `0` à `1` | Décalage du signal d'essai. Sans effet sur un vrai son. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Spectrogramme

| Sortie | Nom technique | Rôle |
|---|---|---|
| Texture prête | `texture_ready` | Vaut 1 quand la texture est prête. |

### Réglages du nœud Spectrogramme

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Largeur | `width` | entier de `64` à `1024` | `256` | Largeur de l'image, en pixels. |
| Hauteur | `height` | entier de `64` à `1024` | `128` | Hauteur de l'image, en pixels. |
| Échelle des fréquences | `frequency_scale` | choix : Linéaire (`linear`), Logarithmique (`log`), Mel (`mel`) | Logarithmique | Répartition des fréquences : linear (régulière), log ou mel (plus de place aux graves). |
| Échelle du niveau | `intensity_scale` | choix : Linéaire (`linear`), Logarithmique (`log`), Décibels (`db`) | Décibels | Répartition des niveaux : linear, log ou db (décibels). |
| Couleurs | `colormap` | choix : Gris (`grayscale`), Viridis (`viridis`), Plasma (`plasma`), Magma (`magma`) | Gris | Couleurs : grayscale, viridis, plasma ou magma. |
| Texture produite | `texture_out` | texte | *(lecture seule)* | Nom de la texture produite, affiché pour information. MaterialBridgeNode la lit tout seul. |

## Texture de bruit (NoiseTextureNode)

Fabrique une texture de bruit, sans aucun fichier.

> **Astuce.** Relie-la à `material_source` d'un objet.

### Entrées du nœud Texture de bruit

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Décalage X | `displacement_x` | `0` | `0` à `1` | Décalage horizontal du motif. |
| Décalage Y | `displacement_y` | `0` | `0` à `1` | Décalage vertical du motif. |
| Finesse des détails | `lacunarity` | `2` | `1` à `4` | Écart de finesse entre deux couches de détail. |
| Force des détails | `persistence` | `0.5` | `0.1` à `0.9` | Force des couches de détail par rapport à la première. |
| Échelle | `scale` | `4` | `0.1` à `32` | Finesse du motif : plus haut = motif plus petit. |
| Décalage du temps | `time_offset` | `0` | `0` à `1` | Avance du bruit dans le temps. Pour animer la texture, relie ici la sortie `total` du nœud `time`. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Texture de bruit

| Sortie | Nom technique | Rôle |
|---|---|---|
| Texture prête | `texture_ready` | Vaut 1 à chaque image où la texture est recalculée. |

### Réglages du nœud Texture de bruit

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Sorte de bruit | `noise_type` | choix : Perlin (`perlin`), Worley (`worley`), Simplex (`simplex`), Voronoï (`voronoi`) | Perlin | Genre de bruit : perlin et simplex (nuages), worley et voronoi (cellules). |
| Définition | `resolution` | entier de `64` à `2048` | `256` | Taille de la texture, en pixels. Plus grand = plus fin et plus lent. |
| Échelle | `scale` | nombre de `0.1` à `32` | `4` | Finesse du motif : plus haut = motif plus petit. |
| Couches de détail | `octaves` | entier de `1` à `8` | `4` | Nombre de couches de détail. |
| Tirage | `seed` | entier de `0` à `100000` | `0` | Numéro du tirage : change-le pour un autre motif. |
| Finesse des détails | `lacunarity` | nombre de `1` à `4` | `2` | Écart de finesse entre deux couches de détail. |
| Force des détails | `persistence` | nombre de `0.1` à `0.9` | `0.5` | Force des couches de détail par rapport à la première. |
| Texture produite | `texture_out` | texte | *(lecture seule)* | Nom de la texture produite, affiché pour information. MaterialBridgeNode la lit tout seul. |

## Texture unie (TextureBlitterNode)

Remplit une texture d'une couleur ou d'un motif simple. Aucun autre nœud ne peut la lire : elle ne sert qu'aux scripts Lua.

### Entrées du nœud Texture unie

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| A | `a` | `1` | `0` à `2` | Opacité, de 0 à 1. Sans effet visible : cette texture est toujours opaque. |
| Bleu | `b` | `1` | `0` à `2` | Bleu, de 0 à 1. |
| Vert | `g` | `1` | `0` à `2` | Vert, de 0 à 1. |
| Motif | `pattern` | `0` | `0` à `1` | Motif : 0 = uni, 1 = damier, 2 = dégradé horizontal, 3 = dégradé vertical, 4 = bandes horizontales, 5 = bandes verticales. |
| Rouge | `r` | `1` | `0` à `2` | Rouge, de 0 à 1. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Texture unie

| Sortie | Nom technique | Rôle |
|---|---|---|
| Texture recalculée | `texture_dirty` | Vaut 1 quand la texture vient de changer. |

## Vague (WaveVertexShader)

Fait onduler l'objet relié, comme un drapeau ou une nageoire. L'onde court le long de son axe X. Un même nœud peut en déformer plusieurs.

> **Astuce.** La vague déplace les points de l'objet. Un objet fait de peu de triangles, comme un cube, se plie à peine : prends-en un plus détaillé, ou un DeformNode réglé sur `sway` ou `ripple`.

### Entrées du nœud Vague

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Amplitude | `amplitude` | `5` | `0` à `10` | Hauteur de l'onde, en unités du fichier 3D. Un objet affiché plus petit montre une onde plus petite. |
| Axe | `axis` | `1` | `0` à `2` | Sens du mouvement : 0 = X, 1 = Y, 2 = Z. |
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Objet | `entity` | aucun lien | lien | Lien vers un objet : relie la sortie `entity` d'un SceneObjectNode. Ne porte pas de nombre. |
| Fréquence | `frequency` | `0.1` | `0` à `1` | Plus haut = ondes plus serrées. 0,1 donne une onde toutes les 60 unités environ. Trop serrée pour les triangles de l'objet, elle le froisse. |
| Vitesse | `speed` | `3` | `0` à `6` | Vitesse de déplacement de l'onde. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Vague

| Sortie | Nom technique | Rôle |
|---|---|---|
| Forme recalculée | `mesh_dirty` | Vaut 1 à chaque image où la forme a été recalculée. |

### Réglages du nœud Vague

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Objets reliés | `target_entity` | texte | *(lecture seule)* | Les objets reliés, affichés pour information. |
| Modèle 3D | `model` | choix : Objet relié (`linked`), Tête d'ogre (`ogre_head`) | Objet relié | Ce que la vague déforme : linked (l'objet relié) ou ogre_head (une tête d'ogre, montrée à sa place). Un projet d'avant la 3.6.1 garde ogre_head, pour montrer la même image. |
