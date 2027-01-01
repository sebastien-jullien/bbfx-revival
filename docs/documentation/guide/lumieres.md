# Les lumières

Une lampe donne du relief aux objets. Plusieurs lampes qui bougent en musique font déjà un spectacle.

## Choisir sa lumière

BBFx a trois nœuds pour éclairer. Ils vont ensemble dans une même scène.

| Nœud | Choisis-le pour |
|---|---|
| **Lumière** | Éclairer un objet, simplement. La lampe elle-même ne se voit pas. Une seule par nœud. |
| **Rampe de lampes** | Des faisceaux qui balaient, vite réglés. On voit les points lumineux, pas le corps des lampes. Seize au plus. |
| **Appareils de lumière** | De vraies lampes de scène : lyres, tubes, panneaux, avec leur corps, leurs gobos, leurs motifs. Jusqu'à 128 par nœud. Ce sont les seules qui peuvent conduire de vraies lampes. |

Cette page parle des deux premiers. Pour le troisième, voir [la lumière de scène](lumiere-scene.md).

**Lumière** et **Rampe de lampes** marchent aussi en rendu classique, sans les faisceaux. Pour éclairer toute la scène d'un coup, prends plutôt [un lieu](rendu.md#éclairer-avec-un-lieu).

## Une lampe

Crée un nœud **Lumière** : la lampe arrive en haut à droite, devant l'objet, et vise le centre de la scène. Puis choisis sa **Sorte de lampe** :

| Sorte de lampe | Lumière |
|---|---|
| **Point** | Une ampoule : elle éclaire tout autour d'elle. |
| **Spot** | Un projecteur : un cône, dans une direction. |
| **Soleil** | Le soleil : la même direction partout. |

| Réglage | Effet |
|---|---|
| **Couleur**, **Puissance** | La couleur et la force. |
| **Place X**, **Place Y**, **Place Z** | Où elle est. |
| **Direction X**, **Direction Y**, **Direction Z** | Vers où pointe un **Spot** ou un **Soleil**. |
| **Angle**, **Douceur** | La largeur du cône d'un **Spot**, et la douceur de son bord. |
| **Portée** | La distance où la lumière s'arrête. À 0, elle ne s'arrête jamais. |

Pour qu'elle suive un objet, relie-le à son entrée **Cible**.

Avec le [rendu à grande dynamique](rendu.md), elle peut en plus :

| Réglage | Effet |
|---|---|
| **Ombre** | Fait des ombres. Une lampe **Soleil** et quatre **Spot** au plus en font. |
| **Faisceau** | Montre son faisceau dans l'air. |
| **Motif** | Découpe un motif dans la lumière d'un **Spot** : **Barres**, **Points**, **Feuillage**, **Rosace**, **Spirale**, **Rayons**. |

Pour voir les faisceaux partout, ajoute un nœud **Brume** et monte [**Poussière**](rendu.md#la-brume).

## Une rampe de projecteurs

Un nœud **Rampe de lampes** tient jusqu'à seize lampes, comme un pont de lumières en concert.

![Une rampe de huit projecteurs dans la brume.](../images/rampe.webp)
*Une rampe de huit projecteurs dans la brume.*

| Réglage | Effet |
|---|---|
| **Disposition** | En ligne (**Ligne**), en cercle (**Cercle**) ou en grille (**Grille**). |
| **Taille** | La longueur de la ligne, la largeur du cercle ou de la grille. |
| **Couleur**, **Seconde couleur**, **Dégradé** | La couleur de la première lampe, celle de la dernière, et le dégradé entre les deux. |
| **Panoramique**, **Inclinaison** | L'orientation. À 0, **Inclinaison** pointe vers le bas ; à 90, vers l'avant. |
| **Éventail** | Ouvre les faisceaux en éventail. |
| **Balayage**, **Vitesse** | Les balance, de tant de degrés, tant de fois par battement. |
| **Chenillard**, **Largeur du chenillard** | Fait courir la lumière de lampe en lampe. |
| **Écart** | Décale chaque lampe de sa voisine. À 0, elles font toutes la même chose. |
| **Angle**, **Douceur**, **Portée** | La forme de chaque faisceau. |
| **Faisceau**, **Motif**, **Ombre** | Comme pour une lampe seule. Seules les quatre premières font des ombres. |
| **Taille des lampes** | La taille du point lumineux de chaque lampe. À 0, il est caché. |

Relie un objet à **Cible**, et toutes les lampes le visent.

Pour un éclair à chaque caisse claire, relie la sortie **Snare** d'un nœud [Musique](musique.md#relier-la-musique-au-graphe) à un nœud **Conversion de plage**, puis à **Puissance**.

> Envie d'aller vite ? La famille **Lumière** de la [galerie](../demarrer/galerie.md) a vingt et un montages prêts. `Laser Fan`, `Concert Rig` et `Searchlights` emploient une rampe ; quinze autres, des [appareils](lumiere-scene.md).

## Quand c'est trop sombre

- Une matière `Matter/…` trop sombre : ajoute un [lieu](rendu.md#éclairer-avec-un-lieu), ou monte sa **Force**.
- Une lampe sans effet : elle est peut-être dans l'objet. Éloigne-la avec **Place Y** ou **Place Z**.
- Un **Spot** qui n'éclaire rien : vérifie sa direction, ou relie sa cible.
