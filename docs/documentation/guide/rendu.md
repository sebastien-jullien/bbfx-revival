# L'image : halo, couleurs, ambiance

Avec le rendu à grande dynamique, les lumières fortes débordent en halo, les métaux reflètent un vrai lieu et toute l'image se règle comme un film. Un nouveau projet l'utilise d'office. Un projet d'une version précédente garde son image tant que tu ne changes rien.

## Choisir le rendu

Ouvre **Connect > Look**. **Image** propose :

| Choix | Pour |
|---|---|
| **High dynamic range** | Les nouveaux projets : halo, ambiances, ombres douces, brume. |
| **Classic (3.5)** | Garder l'image exacte d'un projet d'avant. |

![Le panneau Look.](../images/p_look.webp)
*Le panneau Look.*

## Donner un ton à l'image

Le panneau **Look** agit sur toute l'image.

| Réglage | Effet |
|---|---|
| **Exposure** | Éclaircit ou assombrit. |
| **Auto exposure** | Suit la luminosité de la scène, comme l'œil. |
| **Glow**, **Glow threshold**, **Glow size** | Le halo autour des parties claires : sa force, à partir de quelle clarté, sa largeur. |
| **Mood**, **Mood amount** | Une ambiance de couleurs, et sa force. |
| **Temperature**, **Tint** | Du froid au chaud, du vert au magenta. |
| **Contrast**, **Saturation** | L'écart entre clair et sombre, la vivacité des couleurs. À 0, **Saturation** donne du noir et blanc. |
| **Smooth edges** | Adoucit les contours en escalier. |
| **Grain**, **Vignette**, **Aberration** | Le grain du film, les coins sombres, les franges de couleur sur les bords. |
| **Contact shade**, **Shade size** | L'ombre dans les creux et là où deux objets se touchent. |

Les douze ambiances : **Cold night**, **Dawn**, **Black gold**, **Neon**, **Cathedral**, **Steel**, **Ember**, **Deep sea**, **Old film**, **Black and white**, **Acid**, **Powder pink**.

![Le même buste sans ambiance, puis avec Black gold, Neon et Old film.](../images/ambiances.webp)
*Le même buste sans ambiance, puis avec Black gold, Neon et Old film.*

Un clic droit sur un réglage lui rend sa valeur de départ. **Reset everything** les remet tous.

**Color table** applique une table de couleurs faite dans un logiciel d'étalonnage : un fichier `.cube`, ou une image en bande. Range le fichier dans un dossier du projet, écris son nom, puis valide avec **Entrée**. **Table amount** règle sa force.

Pour animer ces réglages, ou donner son propre ton à une scène, ajoute l'effet d'image `Look` avec un [PostProcessNode](effets-image.md). Une scène qui a le sien ne suit plus le panneau.

## Éclairer avec un lieu

Un `EnvironmentNode` entoure la scène d'un lieu : il l'éclaire et se reflète dans les métaux.

| Réglage | Effet |
|---|---|
| **Surroundings** | Le lieu, à choisir parmi douze. Quatre studios : `studio_softbox`, `studio_neon`, `studio_rim`, `studio_dusk`. Huit vrais lieux : ciel en feu, ville la nuit, désert, église, nuit sans lune, deux studios photo, Venise au couchant. |
| **Strength** | La force de sa lumière. |
| **Rotation** | Le fait tourner. |
| **Ambient** | Une lumière égale, ajoutée partout. |
| **Background**, **Background blur** | Montre le lieu derrière la scène, plus ou moins flou. À 0, il reste caché. |

> Sans `EnvironmentNode`, un studio neutre éclaire déjà les [matières physiques](matieres-textures.md) : fort si la scène n'a aucune lampe, faible si elle en a. Il ne se règle pas. Ajoute un `EnvironmentNode` pour choisir le lieu, ses reflets et sa force.

### Un sol

Le même nœud pose un sol. **Floor** choisit sa matière : `Black Mirror` pour un miroir noir, `Wet Asphalt` pour une rue mouillée.

![Un sol Black Mirror.](../images/sol_miroir.webp)
*Un sol Black Mirror.*

| Réglage | Effet |
|---|---|
| **Floor height**, **Floor size** | Sa hauteur, et jusqu'où il va avant de se fondre dans le noir. |
| **Floor mirror** | Combien la scène s'y reflète. |
| **Floor gloss** | De mat, à 0, à parfaitement lisse, à 2. |
| **Floor relief** | La force de ses bosses. |

## La brume

Un `FogNode` met de l'air dans l'image. **Type** choisit comment la brume épaissit avec la distance ; `none` l'arrête, mais garde les réglages ci-dessous.

| Réglage | Effet |
|---|---|
| **Density** | L'épaisseur, pour `exp` et `exp2`. |
| **Start**, **End** | Où la brume commence et finit, pour `linear`. |
| **Ground mist**, **Mist height** | Une nappe au sol, et sa hauteur. |
| **Patches**, **Drift** | D'une couche régulière à des lambeaux, et leur vitesse. |
| **Dust** | Combien les faisceaux de lumière se voient dans l'air. |

**Ground mist** et **Dust** ne se voient qu'avec le rendu à grande dynamique.

## Des couleurs qui vont ensemble

Un `PaletteNode` donne trois couleurs accordées : `main`, la principale ; `accent`, qui tranche ; `deep`, très sombre, pour les fonds. Relie-les aux lampes, aux matières et aux particules.

**Set 1** à **Set 4** choisissent quatre palettes parmi seize. **Place** passe de l'une à l'autre : tout ce qui est relié change de couleur en même temps. Relie-la à un curseur, ou à une courbe de la timeline.
