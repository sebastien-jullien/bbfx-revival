# L'image : halo, couleurs, ambiance

Avec le rendu à grande dynamique, les lumières fortes débordent en halo, les métaux reflètent un vrai lieu et toute l'image se règle comme un film. Un nouveau projet l'utilise d'office. Un projet d'une version précédente garde son image tant que tu ne changes rien.

## Choisir le rendu

Ouvre **Connecter > Look**. **Image** propose :

| Choix | Pour |
|---|---|
| **HDR** | Les nouveaux projets : halo, ambiances, ombres douces, brume. |
| **Classique (3.5)** | Garder l'image exacte d'un projet d'avant. |

![Le panneau Look.](../images/p_look.webp)
*Le panneau Look.*

## Donner un ton à l'image

Le panneau **Look** agit sur toute l'image.

| Réglage | Effet |
|---|---|
| **Exposition** | Éclaircit ou assombrit. |
| **Exposition automatique** | Suit la luminosité de la scène, comme l'œil. |
| **Lumière générale** | Baisse toute l'image sans changer ses couleurs. |
| **Couleurs exactes** | À 1, les couleurs sortent exactement comme tu les as choisies : ni rendu de film, ni ambiance, ni vignettage. Fait pour le graphisme à plat. |
| **Halo**, **Seuil du halo**, **Taille du halo** | Le halo autour des parties claires : sa force, à partir de quelle clarté, sa largeur. |
| **Ambiance**, **Intensité de l'ambiance** | Une ambiance de couleurs, et sa force. |
| **Température**, **Teinte** | Du froid au chaud, du vert au magenta. |
| **Contraste**, **Saturation** | L'écart entre clair et sombre, la vivacité des couleurs. À 0, **Saturation** donne du noir et blanc. |
| **Bords lissés** | Adoucit les contours en escalier. |
| **Grain**, **Vignettage**, **Aberration** | Le grain du film, les coins sombres, les franges de couleur sur les bords. |
| **Ombre de contact**, **Taille de l'ombre** | L'ombre dans les creux et là où deux objets se touchent. |

Les douze ambiances : **Nuit froide**, **Aube**, **Or noir**, **Néon**, **Cathédrale**, **Acier**, **Braise**, **Abysses**, **Vieux film**, **Noir et blanc**, **Acide**, **Rose poudré**.

![Le même buste sans ambiance, puis avec Or noir, Néon et Vieux film.](../images/ambiances.webp)
*Le même buste sans ambiance, puis avec Or noir, Néon et Vieux film.*

Un clic droit sur un réglage lui rend sa valeur de départ. **Tout remettre d'origine** les remet tous.

**Table de couleurs** applique une table de couleurs faite dans un logiciel d'étalonnage : un fichier `.cube`, ou une image en bande. Copie le fichier dans `resources\materials\textures`, à côté du programme, puis relance BBFx. Écris alors son nom ici et valide avec **Entrée**. **Intensité de la table** règle sa force.

Pour animer ces réglages, ou donner son propre ton à une scène, ajoute l'effet d'image **Look** avec un nœud [Effet d'image (shader)](effets-image.md). Une scène qui a le sien ne suit plus le panneau.

## Éclairer avec un lieu

Un nœud **Lieu** entoure la scène d'un lieu : il l'éclaire et se reflète dans les métaux.

| Réglage | Effet |
|---|---|
| **Alentours** | Le lieu, à choisir parmi douze. Quatre studios : **Studio, boîte à lumière**, **Studio, néons**, **Studio, contre-jour**, **Studio, crépuscule**. Huit vrais lieux : ciel en feu, ville la nuit, désert, église, nuit sans lune, deux studios photo, Venise au couchant. |
| **Force** | La force de sa lumière. |
| **Rotation** | Le fait tourner. |
| **Lumière ambiante** | Une lumière égale, ajoutée partout. |
| **Fond**, **Flou du fond** | Montre le lieu derrière la scène, plus ou moins flou. À 0, il reste caché. |

> Sans **Lieu**, un studio neutre éclaire déjà les [matières physiques](matieres-textures.md) : fort si la scène n'a aucune lampe, faible si elle en a. Il ne se règle pas. Ajoute un nœud **Lieu** pour choisir le lieu, ses reflets et sa force.

### Un sol

Le même nœud pose un sol. **Sol** choisit sa matière : `Black Mirror` pour un miroir noir, `Wet Asphalt` pour une rue mouillée.

![Un sol Black Mirror.](../images/sol_miroir.webp)
*Un sol Black Mirror.*

| Réglage | Effet |
|---|---|
| **Hauteur du sol**, **Taille du sol** | Sa hauteur, et jusqu'où il va avant de se fondre dans le noir. |
| **Reflet du sol** | Combien la scène s'y reflète. |
| **Brillant du sol** | De mat, à 0, à parfaitement lisse, à 2. |
| **Relief du sol** | La force de ses bosses. |

## La brume

Un nœud **Brume** met de l'air dans l'image. **Sorte de brume** choisit comment la brume épaissit avec la distance. Un nœud neuf est sur **Aucune** : pas de brume au loin, mais la nappe au sol et la poussière marchent toujours.

| Réglage | Effet |
|---|---|
| **Densité** | L'épaisseur, pour **Exponentielle** et **Exponentielle forte**. |
| **Début**, **Fin** | Où la brume commence et finit, pour **Linéaire**. |
| **Nappe au sol**, **Hauteur de la nappe** | Une nappe au sol, et sa hauteur. |
| **Volutes**, **Dérive** | D'une couche régulière à des lambeaux, et leur vitesse. |
| **Poussière** | Combien les faisceaux de lumière se voient dans l'air. |

**Nappe au sol** et **Poussière** ne se voient qu'avec le rendu à grande dynamique.

## Des couleurs qui vont ensemble

Un nœud **Palette** donne trois couleurs accordées : **Couleur principale** ; **Couleur d'accent**, qui tranche ; **Couleur de fond**. Relie-les aux lampes, aux matières et aux particules.

**Premier jeu** à **Quatrième jeu** choisissent quatre palettes parmi vingt-quatre. **Place** passe de l'une à l'autre : tout ce qui est relié change de couleur en même temps. Relie-la à un curseur, ou à une courbe de la timeline.
