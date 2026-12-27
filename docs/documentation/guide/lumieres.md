# Les lumières

Une lampe donne du relief aux objets. Plusieurs lampes qui bougent en musique font déjà un spectacle.

## Une lampe

Crée un `LightNode`, puis choisis son **Type** :

| Type | Lumière |
|---|---|
| `point` | Une ampoule : elle éclaire tout autour d'elle. |
| `spot` | Un projecteur : un cône, dans une direction. |
| `directional` | Le soleil : la même direction partout. |

| Réglage | Effet |
|---|---|
| **Diffuse**, **Power** | La couleur et la force. |
| `position.x`, `position.y`, `position.z` | Où elle est. |
| `direction.x`, `direction.y`, `direction.z` | Vers où pointe un `spot` ou un `directional`. |
| **Angle**, **Softness** | La largeur du cône d'un `spot`, et la douceur de son bord. |
| **Reach** | La distance où la lumière s'arrête. À 0, elle ne s'arrête jamais. |

Pour qu'elle suive un objet, relie-le à son entrée `target`.

Avec le [rendu à grande dynamique](rendu.md), elle peut en plus :

| Réglage | Effet |
|---|---|
| **Shadow** | Fait des ombres. Une lampe `directional` et quatre `spot` au plus en font. |
| **Beam** | Montre son faisceau dans l'air. |
| **Pattern** | Découpe un motif dans la lumière d'un `spot` : `bars`, `dots`, `foliage`, `rose`, `spiral`, `rays`. |

Pour voir les faisceaux partout, ajoute un `FogNode` et monte [**Dust**](rendu.md#la-brume).

## Une rampe de projecteurs

Un `LightRigNode` tient jusqu'à seize lampes, comme un pont de lumières en concert.

![Une rampe de huit projecteurs dans la brume.](../images/rampe.webp)
*Une rampe de huit projecteurs dans la brume.*

| Réglage | Effet |
|---|---|
| **Layout** | En ligne (`line`), en cercle (`circle`) ou en grille (`grid`). |
| **Size** | La longueur de la ligne, la largeur du cercle ou de la grille. |
| **Color**, **Second color**, **Gradient** | La couleur de la première lampe, celle de la dernière, et le dégradé entre les deux. |
| **Pan**, **Tilt** | L'orientation. À 0, **Tilt** pointe vers le bas ; à 90, vers l'avant. |
| **Fan** | Ouvre les faisceaux en éventail. |
| **Sweep**, **Speed** | Les balance, de tant de degrés, tant de fois par battement. |
| **Chase**, **Chase width** | Fait courir la lumière de lampe en lampe. |
| **Offset per lamp** | Décale chaque lampe de sa voisine. À 0, elles font toutes la même chose. |
| **Beam angle**, **Softness**, **Reach** | La forme de chaque faisceau. |
| **Beam**, **Pattern**, **Shadows** | Comme pour une lampe seule. Seules les quatre premières font des ombres. |
| **Lamp size** | La taille du point lumineux de chaque lampe. À 0, il est caché. |

Relie un objet à `target`, et toutes les lampes le visent.

Pour un éclair à chaque caisse claire, relie la sortie `snare` d'un [MusicNode](musique.md#relier-la-musique-au-graphe) à un `MapperNode`, puis à `power`.

> Envie d'aller vite ? La famille **Light** de la [galerie](../demarrer/galerie.md) a six montages prêts : `Laser Fan`, `Concert Rig`, `Searchlights`…

## Quand c'est trop sombre

- Une matière `Matter/…` trop sombre : ajoute un [lieu](rendu.md#éclairer-avec-un-lieu), ou monte sa **Strength**.
- Une lampe sans effet : elle est peut-être dans l'objet. Éloigne-la avec `position.y` ou `position.z`.
- Un `spot` qui n'éclaire rien : vérifie sa direction, ou relie sa cible.
