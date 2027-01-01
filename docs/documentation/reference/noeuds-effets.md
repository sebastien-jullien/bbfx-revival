# Nœuds : les déformations et les textures

Catégorie **Effets** du menu **Créer un nœud**. [Retour à tous les nœuds](noeuds.md).

Dans cette page : [Changement de teinte](#changement-de-teinte-colorshiftnode), [Déformation](#déformation-deformnode), [Déformation Perlin](#déformation-perlin-perlinfxnode), [Feedback](#feedback-texturefeedbacknode), [Fluide](#fluide-fluidnode), [Mélange de textures](#mélange-de-textures-textureblendnode), [Noir et blanc](#noir-et-blanc-grayscalenode), [Shader](#shader-shaderfxnode), [Spectrogramme](#spectrogramme-spectrogramtexturenode), [Texture de bruit](#texture-de-bruit-noisetexturenode), [Texture unie](#texture-unie-textureblitternode), [Vague](#vague-wavevertexshader).

## Changement de teinte (ColorShiftNode)

Change la couleur de toutes les matières d'un objet. Les couleurs d'origine reviennent quand on le débranche ou qu'on l'éteint.

> **Astuce.** Relie `time.total` multiplié par 30 à `hue_shift` pour un arc-en-ciel lent.

### Entrées du nœud Changement de teinte

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Luminosité | `brightness` | `1` | `0` à `2` | Luminosité : 0 = noir, 1 = couleur pleine. |
| Objet | `entity` | aucun lien | lien | Lien vers un objet : relie la sortie `entity` d'un SceneObjectNode. Ne porte pas de nombre. |
| Décalage de teinte | `hue_shift` | `0` | `0` à `1` | Teinte, en degrés (0 = rouge, 120 = vert, 240 = bleu). Au-delà de 360, le tour recommence. |
| Saturation | `saturation` | `1` | `0` à `2` | Vivacité de la couleur : 0 = sans couleur (blanc, ou gris si `brightness` est sous 1), 1 = couleur pleine. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Réglages du nœud Changement de teinte

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Teinte | `scope` | choix : Objet relié (`linked`), Toute la matière (`every_object`) | Objet relié | Ce qui change de couleur : linked (les objets reliés, eux seuls) ou every_object (le premier objet relié et tous ceux qui portent la même matière). Une matière donnée par un autre nœud est teintée sur tous ses objets. Un projet d'avant la 3.9 garde every_object, pour montrer la même image. |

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
| Bruit | `noise` | choix : Régulier (`smooth`), Plissé (`creased`) | Régulier | Allure du bruit de melt et de breathe : smooth (régulier) ou creased (avec des plis). Un projet d'avant la 3.9 garde creased. |
| Objets reliés | `target_entity` | texte | *(lecture seule)* | Les objets reliés, affichés pour information. |

## Déformation Perlin (PerlinFxNode)

Déforme un objet 3D avec un bruit de Perlin : bosses, pointes, respiration. C'est l'effet signature de BBFx.

> **Astuce.** Relie `entity` d'un SceneObjectNode, puis pilote `displacement` avec un BeatTriggerNode ou un niveau sonore.

### Entrées du nœud Déformation Perlin

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Largeur des bosses | `density` | `4` | `0` à `8` | Largeur des bosses : plus haut = bosses plus larges et moins nombreuses. |
| Amplitude | `displacement` | `0.15` | `0` à `1` | Hauteur des bosses, en proportion de la taille de l'objet (0,25 = un quart). |
| Durée de l'image | `dt` | reliée d'office à `time.dt` | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Objet | `entity` | aucun lien | lien | Lien vers un objet : relie la sortie `entity` d'un SceneObjectNode. Ne porte pas de nombre. |
| Lenteur du bruit | `timeDensity` | `1.67` | `0` à `3.34` | Lenteur du bruit : plus haut = plus lent, plus bas = plus rapide. À 0, le bruit va comme à 1. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Déformation Perlin

| Sortie | Nom technique | Rôle |
|---|---|---|
| Forme recalculée | `mesh_dirty` | Vaut 1 à chaque image où la forme a été recalculée. |

### Réglages du nœud Déformation Perlin

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Objets reliés | `target_entity` | texte | *(lecture seule)* | Les objets reliés, affichés pour information. |
| Bruit | `noise` | choix : Régulier (`smooth`), Plissé (`creased`) | Régulier | Allure des bosses : smooth (régulières) ou creased (avec des plis). Un projet d'avant la 3.9 garde creased, pour montrer la même image. |

## Feedback (TextureFeedbackNode)

Garde l'image précédente et la redessine en la zoomant, la tournant ou la décalant : traînées et tunnels.

### Entrées du nœud Feedback

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Effacer | `clear` | `0` | `0` à `1` | Le passage de 0 à 1 efface la traînée. |
| Retombée | `decay` | `0.95` | `0` à `1` | Part de la traînée qui reste après chaque soixantième de seconde : 0,95 = longue traînée, 0 = aucune. |
| Amplitude X | `displacement.x` | `0` | `-0.1` à `0.1` | Décalage horizontal ajouté tous les soixantièmes de seconde, en part de la largeur : 0,01 = un centième. |
| Amplitude Y | `displacement.y` | `0` | `-0.1` à `0.1` | Décalage vertical ajouté tous les soixantièmes de seconde, en part de la hauteur. |
| Rotation | `rotate` | `0` | `0` à `1` | Rotation ajoutée tous les soixantièmes de seconde, en radians. |
| Texture source | `source_texture` | aucun lien | lien | Lien vers le nœud qui produit l'image de départ : une vidéo, un bruit, un spectre… Sans lien, la traînée s'efface. |
| Zoom | `zoom` | `1` | `0.5` à `2` | Agrandissement appliqué tous les soixantièmes de seconde : plus de 1 = vers l'extérieur. |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Feedback

| Sortie | Nom technique | Rôle |
|---|---|---|
| Matière prête | `material_ready` | Vaut 1 quand la matière est prête. |

### Réglages du nœud Feedback

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Retombée | `decay` | nombre de `0` à `1` | `0.95` | Part de la traînée qui reste après chaque soixantième de seconde : 0,95 = longue traînée, 0 = aucune. |
| Zoom | `zoom` | nombre de `0.5` à `2` | `1` | Agrandissement appliqué tous les soixantièmes de seconde : plus de 1 = vers l'extérieur. |
| Mode de mélange | `blend_mode` | choix : Addition (`additive`), Écran (`screen`), Le plus clair (`max`) | Écran | Mélange avec la trace : additive (les lumières s'ajoutent), screen (plus doux), max (la plus claire des deux). |
| Matière produite | `material_out` | texte | *(lecture seule)* | Nom de la matière produite, affiché pour information. MaterialBridgeNode la lit tout seul. |
| Texture produite | `texture_out` | texte | *(lecture seule)* | Nom de la texture produite, affiché pour information. MaterialBridgeNode la lit tout seul. |

## Fluide (FluidNode)

Un vrai fluide, calculé par la carte graphique : encre sur du papier, fumée, peinture épaisse ou huile. La musique ouvre ses jets, un film le pousse, une image ou un mot y fond puis se reforme.

> **Astuce.** Relie `texture_ready` à tout ce qui accepte une image : un FullscreenOverlayNode, un essaim, un texte ou un tunnel.

### Entrées du nœud Fluide

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Quantité d'encre | `amount` | `1` | `0` à `4` | Encre que versent les jets. 0 = ils poussent sans colorer. |
| Couleur : bleu | `color.b` | `0.55` | `0` à `1` | Bleu de la première couleur, de 0 à 1. |
| Couleur : vert | `color.g` | `0.15` | `0` à `1` | Vert de la première couleur, de 0 à 1. |
| Couleur : rouge | `color.r` | `0.05` | `0` à `1` | Rouge de la première couleur, de 0 à 1. |
| Direction | `direction` | `0` | `-180` à `180` | Tourne les jets, en degrés. |
| Effacement | `fade` | `0.12` | `0` à `4` | Vitesse à laquelle l'encre s'efface. 0 = elle reste. |
| Force | `force` | `1` | `0` à `4` | Vitesse des jets. |
| Jet 1 | `jet_1` | `0` | `0` à `1` | Ouvre le premier jet : relie une grosse caisse, un pad ou une onde. |
| Jet 2 | `jet_2` | `0` | `0` à `1` | Ouvre le deuxième jet. |
| Jet 3 | `jet_3` | `0` | `0` à `1` | Ouvre le troisième jet. |
| Jet 4 | `jet_4` | `0` | `0` à `1` | Ouvre le quatrième jet. |
| Jet 5 | `jet_5` | `0` | `0` à `1` | Ouvre le cinquième jet. |
| Jet 6 | `jet_6` | `0` | `0` à `1` | Ouvre le sixième jet. |
| Jet 7 | `jet_7` | `0` | `0` à `1` | Ouvre le septième jet. |
| Jet 8 | `jet_8` | `0` | `0` à `1` | Ouvre le huitième jet. |
| Image à fondre | `material_source` | aucun lien | lien | Image ou film qui fond dans le fluide, puis se reforme : relie une vidéo, une texture ou un mélange. |
| Fonte | `melt` | `0` | `0` à `1` | 0 = l'image ou le texte est entier ; 1 = le courant l'emporte. |
| Obstacle | `obstacle_source` | aucun lien | lien | Image que le fluide contourne : ses parties claires. |
| Papier : bleu | `paper.b` | `0.9` | `0` à `1` | Bleu du papier, de 0 à 1. |
| Papier : vert | `paper.g` | `0.94` | `0` à `1` | Vert du papier, de 0 à 1. |
| Papier : rouge | `paper.r` | `0.96` | `0` à `1` | Rouge du papier, de 0 à 1. |
| Poussée | `push` | `1` | `0` à `4` | Force de ce film. |
| Film qui pousse | `push_source` | aucun lien | lien | Film qui pousse le fluide : ce qui bouge dedans entraîne l'encre. |
| Montée | `rise` | `0` | `-2` à `2` | L'encre monte. En dessous de 0, elle tombe. |
| Seconde couleur : bleu | `second.b` | `0.25` | `0` à `1` | Bleu de la seconde couleur, de 0 à 1. |
| Seconde couleur : vert | `second.g` | `0.08` | `0` à `1` | Vert de la seconde couleur, de 0 à 1. |
| Seconde couleur : rouge | `second.r` | `0.85` | `0` à `1` | Rouge de la seconde couleur, de 0 à 1. |
| Écart des jets | `spread` | `0.75` | `0` à `1` | Distance entre les jets. |
| Remous | `stir` | `0.15` | `0` à `4` | Courants lents, même quand aucun jet n'est ouvert. |
| Tourbillons | `swirl` | `0.35` | `0` à `2` | Force rendue aux petits tourbillons. |
| Épaisseur | `thickness` | `0.05` | `0` à `1` | 0 = coule comme de l'eau ; 1 = lent comme du miel. |
| Largeur | `width` | `0.05` | `0.01` à `0.4` | Largeur d'un jet, en part de l'image. |
| Feuille neuve | `wipe` | `0` | `0` à `1` | À 1, la feuille redevient blanche aussitôt. |
| Taille du texte | `words_size` | `0.7` | `0.05` à `1` | Part de l'image que remplit le texte. |
| Place en largeur | `x` | `0` | `-1` à `1` | Place des jets, de la gauche (-1) à la droite (1). Une place qui bouge pousse aussi le fluide, comme un doigt. |
| Place en hauteur | `y` | `0` | `-1` à `1` | Place des jets, du bas (-1) au haut (1). |
| Allumé | `enabled` | `1` | `0` ou `1` | Allume (1) ou éteint (0) le nœud. Éteint, il n'est plus calculé et retire son effet. |

### Sorties du nœud Fluide

| Sortie | Nom technique | Rôle |
|---|---|---|
| Quantité d'encre | `ink` | Quantité d'encre sur la feuille, de 0 à 1. |
| Mouvement | `movement` | Agitation du fluide : 0 = calme, 1 = tempête. |
| Texture prête | `texture_ready` | 1 quand l'image est prête. C'est la sortie à relier. |

### Réglages du nœud Fluide

| Réglage | Nom technique | Genre | Valeur d'office | Rôle |
|---|---|---|---|---|
| Aspect | `look` | choix : Encre (`ink`), Fumée (`smoke`), Peinture (`paint`), Huile (`oil`) | Encre | Aspect : ink (encre sur le papier), smoke (fumée dans le noir), paint (peinture épaisse, éclairée) ou oil (huile irisée sur l'eau). |
| Format | `format` | choix : En largeur (`wide`), Carré (`square`), En hauteur (`tall`) | En largeur | Forme de l'image : wide (en largeur), square (carrée, pour un modèle ou une paroi de tunnel) ou tall (en hauteur). |
| Finesse | `fineness` | entier de `256` à `2048` | `1024` | Nombre de points sur le grand côté. Plus bas = plus doux, et plus léger pour la carte graphique. |
| Épaisseur | `thickness` | nombre de `0` à `1` | `0.05` | 0 = coule comme de l'eau ; 1 = lent comme du miel. |
| Tourbillons | `swirl` | nombre de `0` à `2` | `0.35` | Force rendue aux petits tourbillons. |
| Remous | `stir` | nombre de `0` à `4` | `0.15` | Courants lents, même quand aucun jet n'est ouvert. |
| Montée | `rise` | nombre de `-2` à `2` | `0` | L'encre monte. En dessous de 0, elle tombe. |
| Effacement | `fade` | nombre de `0` à `4` | `0.12` | Vitesse à laquelle l'encre s'efface. 0 = elle reste. |
| Feuille neuve | `wipe` | nombre de `0` à `1` | `0` | À 1, la feuille redevient blanche aussitôt. |
| Bords | `borders` | choix : Fermés (`closed`), Ouverts (`open`), Sans fin (`endless`) | Fermés | Ce que fait l'encre au bord : closed (elle rebondit), open (elle sort) ou endless (elle revient par l'autre côté). |
| Disposition | `arrangement` | choix : Anneau (`ring`), Point (`point`), Rangée (`row`), Hasard (`chance`) | Anneau | Place des jets : ring (tout autour, vers le centre), point (du même endroit, chacun de son côté), row (côte à côte, vers le haut) ou chance (ailleurs à chaque fois). |
| Place en largeur | `x` | nombre de `-1` à `1` | `0` | Place des jets, de la gauche (-1) à la droite (1). Une place qui bouge pousse aussi le fluide, comme un doigt. |
| Place en hauteur | `y` | nombre de `-1` à `1` | `0` | Place des jets, du bas (-1) au haut (1). |
| Écart des jets | `spread` | nombre de `0` à `1` | `0.75` | Distance entre les jets. |
| Direction | `direction` | nombre de `-180` à `180` | `0` | Tourne les jets, en degrés. |
| Largeur | `width` | nombre de `0.01` à `0.4` | `0.05` | Largeur d'un jet, en part de l'image. |
| Force | `force` | nombre de `0` à `4` | `1` | Vitesse des jets. |
| Quantité d'encre | `amount` | nombre de `0` à `4` | `1` | Encre que versent les jets. 0 = ils poussent sans colorer. |
| Jet 1 | `jet_1` | nombre de `0` à `1` | `0` | Ouvre le premier jet : relie une grosse caisse, un pad ou une onde. |
| Jet 2 | `jet_2` | nombre de `0` à `1` | `0` | Ouvre le deuxième jet. |
| Jet 3 | `jet_3` | nombre de `0` à `1` | `0` | Ouvre le troisième jet. |
| Jet 4 | `jet_4` | nombre de `0` à `1` | `0` | Ouvre le quatrième jet. |
| Jet 5 | `jet_5` | nombre de `0` à `1` | `0` | Ouvre le cinquième jet. |
| Jet 6 | `jet_6` | nombre de `0` à `1` | `0` | Ouvre le sixième jet. |
| Jet 7 | `jet_7` | nombre de `0` à `1` | `0` | Ouvre le septième jet. |
| Jet 8 | `jet_8` | nombre de `0` à `1` | `0` | Ouvre le huitième jet. |
| Couleurs des jets | `jet_colors` | choix : Deux couleurs (`two colors`), Arc-en-ciel (`rainbow`), À chacun la sienne (`own`) | Deux couleurs | Couleurs des jets : two colors (de la première à la seconde), rainbow (arc-en-ciel) ou own (les huit couleurs choisies plus bas). |
| Première couleur | `color` | couleur | `0.05 0.15 0.55 1` | Couleur du premier jet, et celle d'un mot ou d'une image reprise en encre. |
| Seconde couleur | `second` | couleur | `0.85 0.08 0.25 1` | Couleur du deuxième jet. |
| Couleur du jet 1 | `jet_1_color` | couleur | `0.85 0.1275 0.1275 1` | Couleur du jet 1, si « Couleurs des jets » laisse à chacun la sienne. |
| Couleur du jet 2 | `jet_2_color` | couleur | `0.85 0.6694 0.1275 1` | Couleur du jet 2. |
| Couleur du jet 3 | `jet_3_color` | couleur | `0.4888 0.85 0.1275 1` | Couleur du jet 3. |
| Couleur du jet 4 | `jet_4_color` | couleur | `0.1275 0.85 0.3081 1` | Couleur du jet 4. |
| Couleur du jet 5 | `jet_5_color` | couleur | `0.1275 0.85 0.85 1` | Couleur du jet 5. |
| Couleur du jet 6 | `jet_6_color` | couleur | `0.1275 0.3081 0.85 1` | Couleur du jet 6. |
| Couleur du jet 7 | `jet_7_color` | couleur | `0.4888 0.1275 0.85 1` | Couleur du jet 7. |
| Couleur du jet 8 | `jet_8_color` | couleur | `0.85 0.1275 0.6694 1` | Couleur du jet 8. |
| Papier | `paper` | couleur | `0.96 0.94 0.9 1` | Couleur du fond, sous l'encre et la peinture. La fumée et l'huile restent sur du noir. |
| Sans fond | `see_through` | case | décoché | Retire le fond : ce qui est derrière l'image paraît entre les encres. |
| Image reprise | `picture_as` | choix : Telle quelle (`as it is`), Parties claires (`light parts`), Parties sombres (`dark parts`) | Telle quelle | Ce que devient cette image : as it is (telle quelle), light parts (ses parties claires deviennent de l'encre) ou dark parts (ses parties sombres). |
| Texte | `words` | texte | (vide) | Texte qui fond et se reforme. `\n` va à la ligne. |
| Police | `font` | texte | `Anton-Regular.ttf` | Police : une police du pack, ou le chemin d'un fichier .ttf ou .otf. |
| Taille du texte | `words_size` | nombre de `0.05` à `1` | `0.7` | Part de l'image que remplit le texte. |
| Rôle du texte | `words_as` | choix : Encre (`ink`), Obstacle (`obstacle`) | Encre | Rôle du texte : ink (de l'encre) ou obstacle (l'encre le contourne). |
| Fonte | `melt` | nombre de `0` à `1` | `0` | 0 = l'image ou le texte est entier ; 1 = le courant l'emporte. |
| Poussée | `push` | nombre de `0` à `4` | `1` | Force de ce film. |
| Texture produite | `texture_out` | texte | *(lecture seule)* | Nom de l'image produite. |

## Mélange de textures (TextureBlendNode)

Mélange deux textures A et B à travers un masque, avec défilement, rotation et taille pour chacune. C'est le « TextureFader » de 2006. Si une image manque, le nœud affiche `texture not found` avec son nom et garde l'image d'avant.

> **Astuce.** Relie un TextureCycleNode à `tex_a_source` et envoie le résultat dans un FullscreenOverlayNode.

### Entrées du nœud Mélange de textures

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| Durée de l'image | `dt` | durée de l'image | libre | Durée de l'image, en secondes. Sans lien, c'est la durée réelle de l'image. |
| Facteur de vitesse | `factor` | `1` | `0` à `2` | Multiplie la vitesse de défilement de B. Négatif = sens opposé. |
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
| Objets reliés | `target_entity` | texte | *(lecture seule)* | L'objet relié, affiché pour information. S'il y en a plusieurs, seul le premier porte le shader. |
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
| Largeur | `width` | entier de `64` à `1024` | `256` | Largeur de l'image, donc la durée montrée : 60 colonnes par seconde. |
| Hauteur | `height` | entier de `64` à `1024` | `128` | Hauteur de l'image, donc le nombre de bandes de fréquences. |
| Échelle des fréquences | `frequency_scale` | choix : Linéaire (`linear`), Logarithmique (`log`), Mel (`mel`) | Logarithmique | Répartition des fréquences : linear (régulière), log ou mel (plus de place aux graves). |
| Graves | `low_notes` | choix : Larges (`wide`), Serrés (`narrow`) | Larges | Place des graves avec log et mel : wide (presque toute la hauteur) ou narrow (serrés, comme dans les projets d'avant la 3.9). |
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
| Force des détails | `persistence` | `0.5` | `0.1` à `0.9` | Force de chaque couche de détail par rapport à la précédente. |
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
| Couches de détail | `octaves` | entier de `1` à `8` | `4` | Nombre de couches de détail, pour perlin et simplex. |
| Tirage | `seed` | entier de `0` à `100000` | `0` | Numéro du tirage : change-le pour un autre motif. |
| Finesse des détails | `lacunarity` | nombre de `1` à `4` | `2` | Écart de finesse entre deux couches de détail. |
| Force des détails | `persistence` | nombre de `0.1` à `0.9` | `0.5` | Force de chaque couche de détail par rapport à la précédente. |
| Texture produite | `texture_out` | texte | *(lecture seule)* | Nom de la texture produite, affiché pour information. MaterialBridgeNode la lit tout seul. |

## Texture unie (TextureBlitterNode)

Remplit une texture d'une couleur ou d'un motif simple. Aucun autre nœud ne peut la lire : elle ne sert qu'aux scripts Lua.

### Entrées du nœud Texture unie

| Entrée | Nom technique | Valeur d'office | Plage proposée | Rôle |
|---|---|---|---|---|
| A | `a` | `1` | `0` à `2` | Opacité, de 0 à 1. Sans effet visible : cette texture se montre opaque. |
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
