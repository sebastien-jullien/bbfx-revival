# Les fiches d'appareils

Une fiche dit à BBFx ce qu'est un appareil : sa taille, son faisceau, ses mouvements, et le rôle de chaque canal DMX. Sans elle, BBFx ne saurait pas quel canal fait bouger la lyre et lequel l'allume.

BBFx en livre plus de deux mille. Tu peux aussi en importer, ou écrire la tienne.

## Chercher dans la bibliothèque

**Connecter > Lumières** (Ctrl+Maj+D), puis **Ajouter des appareils**. Écris un morceau de la marque ou du modèle, ou choisis un genre.

| Fiches | Origine |
|---|---|
| **BBFx** | Dix appareils courants, sans marque : lyres, PAR, découpe, barre, tubes, stroboscope, blinder. Dessinés pour BBFx. |
| **EREIMUL** | Six fiches [ELIDY et PIXELIDY](panneaux-elidy.md), d'après la notice et les documents publiés. |
| Les autres | Environ deux mille. Un quart vient de l'Open Fixture Library, le reste de QLC+ : deux bibliothèques libres, écrites par leurs contributeurs. |

Le détail et les licences sont dans `resources/LICENSES.md`. L'origine de chaque fiche s'affiche sous son dessin.

Une fiche avec la mention **à toi** est une fiche que tu as importée ou écrite.

## Ce qui est sûr, ce qui est estimé

Les canaux viennent de la fiche d'origine. Mais ces bibliothèques servent à envoyer du DMX, pas à dessiner la lumière. Beaucoup ne donnent ni l'angle, ni la force du faisceau. BBFx les estime alors d'après le genre de l'appareil, et l'écrit : « Faisceau ou puissance estimés d'après son genre : sa fiche ne les donne pas ».

- Pour l'image, une valeur estimée suffit le plus souvent.
- Pour choisir une distance, une puissance électrique ou un poids d'accroche, prends la notice du fabricant, jamais la fiche.
- Le corps vu à l'écran est celui d'un appareil du même genre, mis à la bonne taille. Une lampe à miroir se montre comme une lyre simple.

Une fiche peut aussi se tromper : ces bibliothèques n'ont pas toutes été essayées sur l'appareil. Compare la liste des canaux à la notice, puis essaie un seul appareil, avec le **Général** bas.

## Importer une fiche

1. Clique sur **Importer un fichier**, dans l'onglet **Appareils**.
2. Choisis le fichier. Un `.qxf` fait 8 Mo au plus, un `.json` 1 Mo. Un `.gdtf` ou un `.mvr`, avec ses modèles 3D, peut être bien plus gros.
3. La bibliothèque s'ouvre sur l'appareil. Choisis son **Mode** et son **Nombre**, puis ajoute-le.

![Une fiche importée : la bibliothèque s'ouvre dessus.](../images/fiches_mienne.webp)
*Une fiche importée : la bibliothèque s'ouvre dessus.*

| Fichier | D'où il vient |
|---|---|
| `.gdtf` | Le format GDTF, publié par beaucoup de fabricants. C'est le plus complet : son faisceau, ses articulations, parfois son corps en 3D. |
| `.qxf` | QLC+. |
| `.json` | L'Open Fixture Library, ou une fiche de BBFx. |
| `.mvr` | Une installation entière : voir plus bas. |

Un fichier `.gdtf`, `.qxf`, `.mvr` ou `.json` peut aussi se déposer sur la fenêtre.

BBFx refuse les lasers, les machines à fumée, les flammes, le CO2 et les étincelles. Pour conduire l'une de ces machines, il faut décider toi-même de chaque canal, avec un nœud [Sortie DMX](dmx.md#envoyer-un-canal-à-la-main).

Importer deux fois le même fichier ne crée pas de double. Un autre appareil du même nom reçoit un numéro à la suite.

## Importer une installation

Un fichier `.mvr` contient un plan de scène entier, fait dans un autre logiciel : chaque appareil, sa place, son mode et son adresse. BBFx garde tout cela.

1. Clique sur **Importer un fichier** et choisis le fichier `.mvr`.
2. Lis la liste. Si le fichier ne contient pas la fiche d'un appareil et que BBFx ne l'a pas, la colonne **Modèle** est vide, et un message nomme cette fiche.
3. Clique sur **Ajouter l'installation**.

![Une installation de dix appareils, avant de l'ajouter.](../images/fiches_installation.webp)
*Une installation de dix appareils, avant de l'ajouter.*

Les appareils pareils, régulièrement espacés sur un même pont et adressés à la suite, forment un groupe. Ici, dix appareils donnent deux lignes dans la liste : six lyres et quatre washes. Ctrl+Z retire tout d'un coup.

Seuls les appareils de lumière arrivent. Les ponts, les murs et les décors du plan ne sont pas repris. Un appareil sans adresse dans le plan reçoit une adresse automatique.

## Écrire sa propre fiche

Il te faut la notice de l'appareil : la page qui dit ce que fait chaque canal.

1. Copie cet exemple dans un fichier texte, par exemple `par-7.json`.
2. Remplace le nom, puis la liste des canaux, dans l'ordre de la notice.
3. Clique sur **Importer un fichier** et choisis-le.

```json
{
  "id": "mon-atelier/par-7",
  "maker": "Mon atelier",
  "model": "PAR 7 canaux",
  "kind": "par",
  "size": [0.3, 0.3, 0.25],
  "weight": 3.5,
  "watts": 120,
  "beam": {"angle": [25, 25], "lumens": 3000, "temperature": 6500},
  "body": {"like": "bbfx/par-led"},
  "modes": [
    {
      "name": "7 canaux",
      "channels": [
        "dimmer",
        "red",
        "green",
        "blue",
        {"does": "strobe", "ranges": [
          {"dmx": [0, 9], "is": "open"},
          {"dmx": [10, 255], "is": "flashes", "value": [1, 12]}
        ]},
        {"does": "effect", "label": "Programmes"},
        {"does": "speed"}
      ]
    }
  ]
}
```

- `size` est en mètres : largeur, hauteur, profondeur. `beam` donne l'ouverture en degrés et la lumière en lumens.
- `like` emprunte le corps d'un appareil de BBFx.
- Un canal simple tient en un mot : `dimmer`, `red`, `pan`, `zoom`… Deux canaux pour un réglage fin s'écrivent `"pan 16"`.
- Un canal à plusieurs usages a des `ranges`. Ici, de 0 à 9 la lampe reste allumée ; de 10 à 255 elle fait 1 à 12 éclats par seconde.
- Ce que BBFx n'emploie pas s'écrit `effect`, avec un `label`. Il garde sa place, et reste à 0.

La liste des mots et des clés est dans [Le format d'une fiche d'appareil](../reference/format-fiche.md).

### Un panneau de LED

Quand chaque point a ses canaux, écris-les une seule fois. BBFx les répète pour toutes les cellules, ligne par ligne :

```json
{
  "id": "mon-atelier/dalle-16",
  "maker": "Mon atelier",
  "model": "Dalle 4 x 4",
  "kind": "matrix",
  "size": [0.4, 0.4, 0.08],
  "beam": {"angle": [20, 20], "lumens": 2400, "temperature": 3000},
  "cells": {"columns": 4, "rows": 4, "step": [0.1, 0.1]},
  "modes": [
    {"name": "16 canaux", "channels": [{"each_cell": ["cell"]}]}
  ]
}
```

## Quand une fiche est refusée

- Un mot inconnu : BBFx dit où. « modes[1].channels[1]: fonction inconnue : gradateur » veut dire : premier mode, premier canal.
- Une faute de frappe, comme une virgule oubliée : l'import donne le numéro de la ligne.

## Où sont tes fiches

Dans `Documents\BBFx\fixtures`, un dossier par marque. Copie ce dossier pour les emporter sur un autre PC.

Un projet enregistré emporte aussi les fiches qui ne sont pas livrées avec BBFx. Il s'ouvre donc ailleurs avec les bons appareils.

Si une fiche manque malgré tout, le nom du modèle passe en orange, et une lampe simple à quatre canaux prend sa place. Importe la fiche : l'appareil revient.
