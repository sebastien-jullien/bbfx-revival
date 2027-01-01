# Le format d'une fiche d'appareil

Une fiche décrit un appareil de lumière à BBFx : sa taille, son faisceau, ses mouvements et ses canaux DMX. C'est un fichier texte, au format JSON. BBFx en livre plus de deux mille : écris la tienne quand ton appareil n'y est pas, ou quand sa fiche se trompe.

Avant d'écrire, cherche un fichier tout prêt. BBFx lit aussi ceux d'Open Fixture Library (`.json`), de QLC+ (`.qxf`) et le format GDTF (`.gdtf`) de beaucoup de fabricants. Le bouton **Importer un fichier** du panneau **Lumières** les ajoute à ta bibliothèque.

## Une fiche complète

Enregistre ce fichier sous `Documents\BBFx\fixtures\maison\petit-par.json` :

```json
{
  "maker": "Maison",
  "model": "Petit PAR",
  "kind": "par",
  "source": "Relevé sur la notice de l'appareil",
  "size": [0.25, 0.3, 0.2],
  "weight": 2.5,
  "watts": 60,
  "beam": { "angle": 25, "softness": 0.6, "lens": 0.08, "lumens": 2500 },
  "body": { "like": "bbfx/par-led" },
  "modes": [
    {
      "name": "6 canaux",
      "channels": [
        "dimmer", "red", "green", "blue",
        { "does": "strobe", "ranges": [
          { "dmx": [0, 9], "is": "open" },
          { "dmx": [10, 255], "is": "flashes", "value": [1, 20] }
        ] },
        { "does": "effect", "label": "Programmes internes" }
      ]
    }
  ]
}
```

Le nom de la fiche vient de sa place : ici `maison/petit-par`. Il s'écrit en minuscules sans accent, avec des chiffres, des points et des tirets.

Relance BBFx, ou tape `bbfx.fixtures.refresh()` dans la [console](../guide/console.md). L'appareil est alors dans la bibliothèque, comme les autres.

## Contrôler une fiche

`bbfx.fixtures.get("maison/petit-par")` rend la fiche, avec la place de chaque canal. Si elle est refusée, la seconde valeur dit où est la faute :

```lua
local fiche, faute = bbfx.fixtures.get("maison/petit-par")
print(fiche and fiche.modes[1].footprint, faute)
```

Un mot inconnu donne par exemple « modes[1].channels[2]: fonction inconnue : rouge » : premier mode, deuxième canal. Une virgule oubliée donne la ligne où la lecture s'arrête. L'Inspecteur affiche la même phrase quand un nœud emploie cette fiche.

BBFx compte les canaux, mais ne connaît pas l'appareil : compare sa liste à la notice, puis essaie avec un seul appareil et le **Général** très bas. L'envoi de BBFx n'a pas encore été essayé sur du vrai matériel : ce premier essai compte.

## L'appareil

| Clé | Contenu |
|---|---|
| `maker`, `model` | La marque et le modèle. `model` est obligatoire. |
| `kind` | Le genre : `beam`, `spot`, `wash`, `par`, `profile` (découpe), `bar`, `tube`, `matrix` (panneau), `strobe`, `blinder`, `single` ou `dimmer`. D'office : `spot`. |
| `source` | D'où viennent les valeurs, et leur licence. |
| `size` | Largeur, hauteur et profondeur, en mètres. |
| `weight`, `watts` | Le poids en kilos et la puissance. Le panneau **Lumières** en fait la somme pour toute la scène. |
| `curve` | `eye` si l'appareil corrige lui-même sa gradation : sa moitié semble alors une moitié à l'œil. D'office : `linear`. |
| `estimated` | `true` quand l'angle ou la lumière sont devinés. |

## Le faisceau

Dans `beam` :

| Clé | Contenu |
|---|---|
| `angle` | L'ouverture, en degrés. Avec un zoom, deux nombres : `[10, 45]`. |
| `softness` | Le bord : 0 = net, 1 = tout en dégradé. |
| `lens` | Le rayon de la lentille, en mètres. |
| `lumens` | La lumière de tout l'appareil. |
| `temperature` | Le blanc, en kelvins : 3200 = chaud, 6500 = froid. |
| `warm_up` | Le temps que met un filament à chauffer, en secondes. 0 pour des LED. |

## Les mouvements

Dans `moves`, pour une lyre :

| Clé | Contenu |
|---|---|
| `pan`, `tilt` | La course entière de chaque axe, en degrés : 540 et 270 le plus souvent. |
| `pan_seconds`, `tilt_seconds` | Le temps que prend toute la course. À l'image, la lyre n'ira pas plus vite. |

## Les cellules

Dans `cells`, pour un panneau, une barre ou un tube dont chaque point se commande :

| Clé | Contenu |
|---|---|
| `columns`, `rows` | Le nombre de colonnes et de rangées, 4 096 cellules au plus. Elles se comptent de gauche à droite, puis de haut en bas, l'appareil vu de face. |
| `step` | L'écart entre deux cellules, en mètres : `[0.06, 0.06]`. |
| `colored` | `false` quand chaque cellule n'a qu'un seul blanc. |

## Le corps

`"body": { "like": "bbfx/par-led" }` prend le corps d'une fiche livrée par BBFx, à la taille de ton appareil : `bbfx/par-led`, `bbfx/beam-head`, `bbfx/spot-head`, `bbfx/wash-head`, `bbfx/profile`, `bbfx/bar-18`, `bbfx/tube-1m`, `bbfx/tube-2m`, `bbfx/strobe` ou `bbfx/blinder-2`. Sans corps, l'appareil éclaire mais ne se voit pas.

## Les canaux

`modes` contient les modes de l'appareil, tels qu'ils se règlent dessus. `name` est le nom du mode, et `channels` ses canaux, dans l'ordre. Sans aucun mode, BBFx emploie une lampe simple à 4 canaux.

Un canal simple s'écrit d'un mot. Ce que BBFx en fait :

| Mot | Fonction |
|---|---|
| `dimmer` | L'intensité. |
| `red`, `green`, `blue`, `white`, `warm`, `amber` | Les couleurs qui s'ajoutent. `warm` est un blanc chaud. |
| `cyan`, `magenta`, `yellow` | Les filtres qui retirent une couleur. |
| `color_wheel` | La roue de couleurs. |
| `pan`, `tilt`, `zoom`, `focus`, `frost` | Les moteurs et l'optique. |
| `strobe` | L'obturateur et les éclats. |
| `gobo`, `gobo_turn`, `prism`, `prism_turn` | Les gobos, le prisme et leur rotation. |
| `cell` | L'intensité d'une cellule. |
| `iris` | Laissé grand ouvert. |
| `uv`, `temperature`, `speed`, `effect`, `fixed` | Laissés à leur valeur de repos. |

- `"pan 16"` prend deux canaux à la suite : le gros réglage, puis le fin.
- `"pan fine"` est le canal fin quand il est rangé plus loin : `["pan", "tilt", "pan fine", "tilt fine"]`.

Un canal plus riche s'écrit entre accolades :

| Clé | Contenu |
|---|---|
| `does` | Sa fonction, l'un des mots ci-dessus. |
| `rest` | Sa valeur au repos, de 0 à 1. D'office 0, et 0.5 pour `pan` et `tilt`. |
| `inverted` | `true` si l'appareil compte à l'envers. |
| `cell` | Le numéro de la cellule qu'il commande, à partir de 1. |
| `label` | Le nom montré dans l'onglet **Canaux DMX**. |
| `ranges` | Ses plages, quand le canal fait plusieurs choses selon sa valeur. |

### Les plages

Chaque plage a ses bornes dans `dmx`, de 0 à 255, et dit ce qu'elle fait dans `is`. `value` donne ce que valent ses deux bouts.

| `is` | Sens | `value` |
|---|---|---|
| `open`, `closed` | Ouvert, fermé. | |
| `value` | Un réglage qui monte ou descend. | De 0 à 1 ; en degrés pour la place d'un gobo. |
| `flashes`, `pulses`, `random` | Éclats, battements doux, éclats au hasard. | Éclats par seconde. |
| `color` | Une couleur de la roue, écrite dans `color` : `"#ff7a00"`. | |
| `gobo` | Un gobo de la liste `gobos`. | Son numéro, à partir de 1 : `[1, 1]`. |
| `turn`, `stop` | Rotation, arrêt. | Tours par seconde ; en dessous de 0, dans l'autre sens. |
| `other` | Ce que BBFx n'emploie pas. | |

### Un panneau de cellules

`each_cell` écrit les canaux d'une cellule une seule fois. BBFx les répète pour toutes :

```json
{
  "maker": "Maison", "model": "Barre 8", "kind": "bar", "size": [1, 0.1, 0.1],
  "beam": { "angle": 25 }, "body": { "like": "bbfx/bar-18" },
  "cells": { "columns": 8, "rows": 1, "step": [0.125, 0] },
  "modes": [ { "name": "24 canaux", "channels": [ { "each_cell": ["red", "green", "blue"] } ] } ]
}
```

Quand le câblage suit un autre chemin, ajoute l'ordre des cellules : `{ "each_cell": ["red", "green", "blue"], "cells": [8, 7, 6, 5, 4, 3, 2, 1] }`.

### Plusieurs appareils sur une alimentation

Deux clés d'un mode règlent les adresses données d'office :

| Clé | Contenu |
|---|---|
| `block` | Les canaux d'une alimentation commune. Elle n'est jamais coupée entre deux univers. Pour les panneaux ELIDY d'EREIMUL : 225, donc deux alimentations par univers, aux canaux 1 et 226. |
| `shared` | Le nombre d'appareils à la suite qui lisent les mêmes canaux. |

## Couleurs et gobos

- `wheel` : les couleurs de la roue, dans l'ordre, quand ses plages ne les donnent pas : `["#ffffff", "#ff1010"]`.
- `gobos` : les dessins, dans l'ordre. BBFx sait dessiner ceux-ci : `dots`, `bars`, `grid`, `foliage`, `branches`, `stained_glass`, `shards`, `star`, `stars`, `spiral`, `triangles`, `cloud`, `lines`, `rings`, `rays`, `honeycomb`, `waves`, `water`, `crescent`, `crosses`, `cones`, `petals`, `window`, `maze`.

## Quelle fiche est prise

À nom égal, la fiche gardée dans le projet passe avant la tienne, et la tienne avant celle de BBFx. Un projet enregistré emporte les fiches qui ne sont pas livrées avec BBFx : il s'ouvre sur un autre PC. Voir [le format d'un projet](format-projet.md#la-lumière).

Une fiche absente ou abîmée n'arrête rien. Une lampe simple à 4 canaux la remplace, et le nœud le dit dans l'Inspecteur.

## Les limites

- 4 Mo par fiche, 128 modes, 512 canaux par mode, 256 plages par canal.
- BBFx refuse les lasers et les machines à fumée à l'import. Pour une machine à fumée ou un moteur, envoie ses canaux avec un nœud [Sortie DMX](noeuds-lumiere.md#sortie-dmx-dmxoutputnode).
