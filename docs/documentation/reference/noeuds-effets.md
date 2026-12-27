# Nœuds : les déformations et les textures

Catégorie **FX** du menu **Create Node**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [ColorShiftNode](#colorshiftnode), [DeformNode](#deformnode), [GrayscaleNode](#grayscalenode), [NoiseTextureNode](#noisetexturenode), [PerlinFxNode](#perlinfxnode), [ShaderFxNode](#shaderfxnode), [SpectrogramTextureNode](#spectrogramtexturenode), [TextureBlendNode](#textureblendnode), [TextureBlitterNode](#textureblitternode), [TextureFeedbackNode](#texturefeedbacknode), [WaveVertexShader](#wavevertexshader).

## ColorShiftNode

Change la couleur de toutes les matières d'un objet. Les couleurs d'origine reviennent quand on le débranche ou qu'on l'éteint.

> **Astuce.** Relie `time.total` multiplié par 30 à `hue_shift` pour un arc-en-ciel lent.

### Entrées de ColorShiftNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `brightness` | `1` | `0` à `2` | Luminosité : 0 = noir, 1 = couleur pleine. |
| `entity` | aucun lien | lien | Lien vers un objet : relie la sortie `entity` d'un SceneObjectNode. Ne porte pas de nombre. |
| `hue_shift` | `0` | `0` à `1` | Teinte, en degrés (0 = rouge, 120 = vert, 240 = bleu). Au-delà de 360, le tour recommence. |
| `saturation` | `1` | `0` à `2` | Vivacité de la couleur : 0 = gris, 1 = couleur pleine. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

## DeformNode

Tord, coupe, fait fondre ou éclater l'objet relié, avec la musique. Voir [déformer un objet](../guide/essaims-formes.md#déformer-un-objet).

### Entrées de DeformNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `amount` | `0.5` | `0` à `2` | Force. |
| `detail` | `4` | `1` à `24` | Nombre de tranches, de morceaux ou de vagues. |
| `entity` | aucun lien | lien | Lien vers un objet : relie la sortie `entity` d'un SceneObjectNode. Ne porte pas de nombre. |
| `hits` | `0.5` | `0` à `3` | Sursaute à chaque grosse caisse. |
| `sound` | `0.5` | `0` à `3` | Chaque hauteur de l'objet suit sa propre note. |
| `speed` | `0.25` | `-4` à `4` | Vitesse de son propre mouvement, en tours par battement. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages de DeformNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `kind` | Shape | choix : `twist`, `sway`, `melt`, `slices`, `shatter`, `breathe`, `ripple` | `twist` | La déformation : twist (torsion), sway (balancement), melt (fonte), slices (tranches), shatter (éclats), breathe (respiration) ou ripple (ondes). |
| `amount` | Amount | nombre de `0` à `2` | `0.5` | Force. |
| `detail` | Detail | nombre de `1` à `24` | `4` | Nombre de tranches, de morceaux ou de vagues. |
| `speed` | Speed | nombre de `-4` à `4` | `0.25` | Vitesse de son propre mouvement, en tours par battement. |
| `sound` | Sound | nombre de `0` à `3` | `0.5` | Chaque hauteur de l'objet suit sa propre note. |
| `hits` | Hits | nombre de `0` à `3` | `0.5` | Sursaute à chaque grosse caisse. |
| `target_entity` | target_entity | texte | *(lecture seule)* | Les objets reliés, affichés pour information. |

## GrayscaleNode

Fabrique une copie en noir et blanc d'une image ou d'une vidéo.

### Entrées de GrayscaleNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `intensity` | `1` | `0` à `4` | Luminosité du résultat : plus de 1 éclaircit, moins de 1 assombrit. |
| `mix` | `1` | `0` à `1` | Dosage : 0 = couleurs d'origine, 1 = noir et blanc. |
| `source` | aucun lien | lien | Lien vers une vidéo, un bruit, un spectre… : son image devient grise. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de GrayscaleNode

| Sortie | Rôle |
|---|---|
| `texture_ready` | Vaut 1 quand la texture est prête. |

### Réglages de GrayscaleNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `source_texture` | Source texture | texture | (vide) | Image de départ, quand rien n'est relié à `source`. |
| `mix` | Mix (color to gray) | nombre de `0` à `1` | `1` | Dosage : 0 = couleurs d'origine, 1 = noir et blanc. |
| `intensity` | Intensity | nombre de `0` à `4` | `1` | Luminosité du résultat : plus de 1 éclaircit, moins de 1 assombrit. |
| `texture_out` | Texture (out) | texte | *(lecture seule)* | Nom de la texture produite, affiché pour information. MaterialBridgeNode la lit tout seul. |

## NoiseTextureNode

Fabrique une texture de bruit, sans aucun fichier.

> **Astuce.** Relie-la à `material_source` d'un objet.

### Entrées de NoiseTextureNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `displacement_x` | `0` | `0` à `1` | Décalage horizontal du motif. |
| `displacement_y` | `0` | `0` à `1` | Décalage vertical du motif. |
| `lacunarity` | `2` | `1` à `4` | Écart de finesse entre deux couches de détail. |
| `persistence` | `0.5` | `0.1` à `0.9` | Force des couches de détail par rapport à la première. |
| `scale` | `4` | `0.1` à `32` | Finesse du motif : plus haut = motif plus petit. |
| `time_offset` | `0` | `0` à `1` | Avance du bruit dans le temps. Pour animer la texture, relie ici la sortie `total` du nœud `time`. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de NoiseTextureNode

| Sortie | Rôle |
|---|---|
| `texture_ready` | Vaut 1 à chaque image où la texture est recalculée. |

### Réglages de NoiseTextureNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `noise_type` | Type | choix : `perlin`, `worley`, `simplex`, `voronoi` | `perlin` | Genre de bruit : perlin et simplex (nuages), worley et voronoi (cellules). |
| `resolution` | Resolution | entier de `64` à `2048` | `256` | Taille de la texture, en pixels. Plus grand = plus fin et plus lent. |
| `scale` | Scale | nombre de `0.1` à `32` | `4` | Finesse du motif : plus haut = motif plus petit. |
| `octaves` | Octaves | entier de `1` à `8` | `4` | Nombre de couches de détail. |
| `seed` | Seed | entier de `0` à `100000` | `0` | Numéro du tirage : change-le pour un autre motif. |
| `lacunarity` | Lacunarity | nombre de `1` à `4` | `2` | Écart de finesse entre deux couches de détail. |
| `persistence` | Persistence | nombre de `0.1` à `0.9` | `0.5` | Force des couches de détail par rapport à la première. |
| `texture_out` | Texture (out) | texte | *(lecture seule)* | Nom de la texture produite, affiché pour information. MaterialBridgeNode la lit tout seul. |

## PerlinFxNode

Déforme un objet 3D avec un bruit de Perlin : bosses, pointes, respiration. C'est l'effet signature de BBFx.

> **Astuce.** Relie `entity` d'un SceneObjectNode, puis pilote `displacement` avec un BeatTriggerNode ou un niveau sonore.

### Entrées de PerlinFxNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `density` | `4` | `0` à `8` | Largeur des bosses : plus haut = bosses plus larges et moins nombreuses. |
| `displacement` | `0.15` | `0` à `1` | Hauteur des bosses, en proportion de la taille de l'objet (0,25 = un quart). |
| `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| `entity` | aucun lien | lien | Lien vers un objet : relie la sortie `entity` d'un SceneObjectNode. Ne porte pas de nombre. |
| `timeDensity` | `1.67` | `0` à `3.34` | Lenteur du bruit : plus haut = plus lent, plus bas = plus rapide. À 0, le bruit va comme à 1. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de PerlinFxNode

| Sortie | Rôle |
|---|---|
| `mesh_dirty` | Vaut 1 à chaque image où la forme a été recalculée. |

### Réglages de PerlinFxNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `target_entity` | target_entity | texte | *(lecture seule)* | Les objets reliés, affichés pour information. |

## ShaderFxNode

Applique un shader livré ou écrit par toi à un objet 3D. Il passe par-dessus la matière et les images de l'objet. Chaque réglage décimal du shader devient une entrée du nœud.

> **Astuce.** Le plus simple est de passer par la Shader Gallery, ou de glisser un shader depuis l'Asset Browser. Les entrées `bass`, `mid` et `high` non reliées battent au tempo.

### Entrées de ShaderFxNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `displacement` | `0` | `0` à `1` | Réglage du shader d'office : force de la déformation. |
| `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| `entity` | aucun lien | lien | Lien vers un objet : relie la sortie `entity` d'un SceneObjectNode. Ne porte pas de nombre. |
| `frequency` | `0` | `0` à `1` | Réglage du shader d'office : finesse du motif. |
| `speed` | `0` | `0` à `1` | Réglage du shader d'office : vitesse. |
| `time` | `0` | `0` à `1` | Temps donné au shader, en secondes. Reliée, cette entrée le conduit seule ; sinon, sa valeur s'ajoute au temps compté par le nœud. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages de ShaderFxNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `target_entity` | target_entity | texte | *(lecture seule)* | Les objets reliés, affichés pour information. |
| `vert_shader` | Vertex shader | shader | *(lecture seule)* | Shader de forme (sommets) utilisé, choisi à la création. |
| `frag_shader` | Fragment shader | shader | *(lecture seule)* | Shader de couleur (pixels) utilisé, choisi à la création. |

## SpectrogramTextureNode

Dessine le son en image : les fréquences dans une direction, le temps dans l'autre. Sans son relié, un signal d'essai s'affiche. Pour voir le morceau du projet, mets l'AudioCaptureNode sur `music`.

### Entrées de SpectrogramTextureNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `audio` | aucun lien | lien | Lien vers un AudioCaptureNode ou un AudioAnalyzerNode. |
| `time_offset` | `0` | `0` à `1` | Décalage du signal d'essai. Sans effet sur un vrai son. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de SpectrogramTextureNode

| Sortie | Rôle |
|---|---|
| `texture_ready` | Vaut 1 quand la texture est prête. |

### Réglages de SpectrogramTextureNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `width` | Width (frequency) | entier de `64` à `1024` | `256` | Largeur de l'image, en pixels. |
| `height` | Height (history) | entier de `64` à `1024` | `128` | Hauteur de l'image, en pixels. |
| `frequency_scale` | Frequency Scale | choix : `linear`, `log`, `mel` | `log` | Répartition des fréquences : linear (régulière), log ou mel (plus de place aux graves). |
| `intensity_scale` | Intensity Scale | choix : `linear`, `log`, `db` | `db` | Répartition des niveaux : linear, log ou db (décibels). |
| `colormap` | Colormap | choix : `grayscale`, `viridis`, `plasma`, `magma` | `grayscale` | Couleurs : grayscale, viridis, plasma ou magma. |
| `texture_out` | Texture (out) | texte | *(lecture seule)* | Nom de la texture produite, affiché pour information. MaterialBridgeNode la lit tout seul. |

## TextureBlendNode

Mélange deux textures A et B à travers un masque, avec défilement, rotation et taille pour chacune. C'est le « TextureFader » de 2006. Si une image manque, le nœud affiche `texture not found` avec son nom et garde l'image d'avant.

> **Astuce.** Relie un TextureCycleNode à `tex_a_source` et envoie le résultat dans un FullscreenOverlayNode.

### Entrées de TextureBlendNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `dt` | durée de l'image | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| `factor` | `1` | `0` à `2` | Multiplie la vitesse de défilement de B. Négatif = sens opposé. |
| `mask_offset_u` | `0` | `0` à `1` | Décalage horizontal du masque. |
| `mask_offset_u_speed` | `0` | `0` à `1` | Vitesse horizontale du masque, par seconde. |
| `mask_offset_v` | `0` | `0` à `1` | Décalage vertical du masque. |
| `mask_offset_v_speed` | `0` | `0` à `1` | Vitesse verticale du masque, par seconde. |
| `rotate_a` | `0` | `0` à `1` | Rotation de A, en radians : 3,14 = un demi-tour. |
| `rotate_a_speed` | `0` | `0` à `1` | Vitesse de rotation de A, en radians par seconde. |
| `rotate_b` | `0` | `0` à `1` | Rotation de B, en radians. |
| `rotate_b_speed` | `0` | `0` à `1` | Vitesse de rotation de B, en radians par seconde. |
| `scroll_u_a` | `0` | `0` à `1` | Décalage horizontal de A. |
| `scroll_u_a_speed` | `0` | `0` à `1` | Vitesse horizontale de A, par seconde. |
| `scroll_u_b` | `0` | `0` à `1` | Décalage horizontal de B. |
| `scroll_u_b_speed` | `0` | `0` à `1` | Vitesse horizontale de B, par seconde. |
| `scroll_v_a` | `0` | `0` à `1` | Décalage vertical de A. |
| `scroll_v_a_speed` | `0` | `0` à `1` | Vitesse verticale de A, par seconde. |
| `scroll_v_b` | `0` | `0` à `1` | Décalage vertical de B. |
| `scroll_v_b_speed` | `0` | `0` à `1` | Vitesse verticale de B, par seconde. |
| `tex_a_source` | aucun lien | lien | Lien vers un nœud qui produit une texture : il remplace `tex_a`. |
| `tex_b_source` | aucun lien | lien | Lien vers un nœud qui produit une texture : il remplace `tex_b`. |
| `tex_scale_u_a` | `1` | `0` à `2` | Largeur de A : 2 = deux fois plus large, 0,5 = répétée deux fois. |
| `tex_scale_u_b` | `1` | `0` à `2` | Largeur de B, de la même façon. |
| `tex_scale_v_a` | `1` | `0` à `2` | Hauteur de A, de la même façon. |
| `tex_scale_v_b` | `1` | `0` à `2` | Hauteur de B, de la même façon. |
| `u_amp` | `10` | `0` à `20` | Vitesse horizontale à ne pas dépasser, dans les deux sens. |
| `v_amp` | `10` | `0` à `20` | Vitesse verticale à ne pas dépasser, dans les deux sens. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de TextureBlendNode

| Sortie | Rôle |
|---|---|
| `material_ready` | Vaut 1 quand la matière est prête. |

### Réglages de TextureBlendNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `tex_a` | Texture A | texture | `BumpyMetal.jpg` | Texture A. |
| `tex_b` | Texture B | texture | `Water01.jpg` | Texture B. |
| `mask` | Mask | texture | `gradient.png` | Texture du masque : là où il est opaque, B se mêle à A ; ailleurs, on voit A seule. |
| `blend_mode` | Blend Mode | choix : `alpha`, `add`, `multiply`, `screen` | `alpha` | Ce qu'on voit là où le masque est opaque : alpha (B à la place de A), add (A + B), multiply (A × B, plus sombre), screen (A et B superposées, plus clair). |
| `mask_invert` | Mask Invert | case | décoché | Inverse le masque : B se montre là où il est transparent. |
| `material_out` | Material (out) | texte | *(lecture seule)* | Nom de la matière produite, affiché pour information. MaterialBridgeNode la lit tout seul. |
| `texture_out` | Texture (out) | texte | *(lecture seule)* | Nom de la texture produite, affiché pour information. MaterialBridgeNode la lit tout seul. |

## TextureBlitterNode

Remplit une texture d'une couleur ou d'un motif simple. Aucun autre nœud ne peut la lire : elle ne sert qu'aux scripts Lua.

### Entrées de TextureBlitterNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `a` | `1` | `0` à `2` | Opacité, de 0 à 1. Sans effet visible : cette texture est toujours opaque. |
| `b` | `1` | `0` à `2` | Bleu, de 0 à 1. |
| `g` | `1` | `0` à `2` | Vert, de 0 à 1. |
| `pattern` | `0` | `0` à `1` | Motif : 0 = uni, 1 = damier, 2 = dégradé horizontal, 3 = dégradé vertical, 4 = bandes horizontales, 5 = bandes verticales. |
| `r` | `1` | `0` à `2` | Rouge, de 0 à 1. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de TextureBlitterNode

| Sortie | Rôle |
|---|---|
| `texture_dirty` | Vaut 1 quand la texture vient de changer. |

## TextureFeedbackNode

Garde l'image précédente et la redessine en la zoomant, la tournant ou la décalant : traînées et tunnels.

### Entrées de TextureFeedbackNode

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `clear` | `0` | `0` à `1` | Le passage de 0 à 1 efface la traînée. |
| `decay` | `0.95` | `0` à `1` | Part de l'image précédente gardée : 0,95 = longue traînée, 0 = aucune. |
| `displacement.x` | `0` | `0` à `1` | Décalage horizontal ajouté à chaque image, en part de la largeur : 0,01 = un centième. |
| `displacement.y` | `0` | `0` à `1` | Décalage vertical ajouté à chaque image, en part de la hauteur. |
| `rotate` | `0` | `0` à `1` | Rotation ajoutée à chaque image, en radians. |
| `source_texture` | aucun lien | lien | Lien vers le nœud qui produit l'image de départ : une vidéo, un bruit, un spectre… Sans lien, la traînée s'efface. |
| `zoom` | `1` | `0.5` à `2` | Agrandissement à chaque image : plus de 1 = vers l'extérieur. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de TextureFeedbackNode

| Sortie | Rôle |
|---|---|
| `material_ready` | Vaut 1 quand la matière est prête. |

### Réglages de TextureFeedbackNode

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `decay` | Decay | nombre de `0` à `1` | `0.95` | Part de l'image précédente gardée : 0,95 = longue traînée, 0 = aucune. |
| `zoom` | Zoom | nombre de `0.5` à `2` | `1` | Agrandissement à chaque image : plus de 1 = vers l'extérieur. |
| `blend_mode` | Blend Mode | choix : `additive`, `screen`, `max` | `screen` | Mélange avec la trace : additive (les lumières s'ajoutent), screen (plus doux), max (la plus claire des deux). |
| `material_out` | material_out | texte | *(lecture seule)* | Nom de la matière produite, affiché pour information. MaterialBridgeNode la lit tout seul. |
| `texture_out` | texture_out | texte | *(lecture seule)* | Nom de la texture produite, affiché pour information. MaterialBridgeNode la lit tout seul. |

## WaveVertexShader

Fait onduler l'objet relié, comme un drapeau ou une nageoire. L'onde court le long de son axe X. Un même nœud peut en déformer plusieurs.

> **Astuce.** La vague déplace les points de l'objet. Un objet fait de peu de triangles, comme un cube, se plie à peine : prends-en un plus détaillé, ou un DeformNode réglé sur `sway` ou `ripple`.

### Entrées de WaveVertexShader

| Entrée | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|
| `amplitude` | `5` | `0` à `10` | Hauteur de l'onde, en unités du fichier 3D. Un objet affiché plus petit montre une onde plus petite. |
| `axis` | `1` | `0` à `2` | Sens du mouvement : 0 = X, 1 = Y, 2 = Z. |
| `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| `entity` | aucun lien | lien | Lien vers un objet : relie la sortie `entity` d'un SceneObjectNode. Ne porte pas de nombre. |
| `frequency` | `0.1` | `0` à `1` | Plus haut = ondes plus serrées. 0,1 donne une onde toutes les 60 unités environ. Trop serrée pour les triangles de l'objet, elle le froisse. |
| `speed` | `3` | `0` à `6` | Vitesse de déplacement de l'onde. |
| `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties de WaveVertexShader

| Sortie | Rôle |
|---|---|
| `mesh_dirty` | Vaut 1 à chaque image où la forme a été recalculée. |

### Réglages de WaveVertexShader

| Réglage | À l'écran | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| `target_entity` | target_entity | texte | *(lecture seule)* | Les objets reliés, affichés pour information. |
| `model` | Model | choix : `linked`, `ogre_head` | `linked` | Ce que la vague déforme : linked (l'objet relié) ou ogre_head (une tête d'ogre, montrée à sa place). Un projet d'avant la 3.6.1 garde ogre_head, pour montrer la même image. |
