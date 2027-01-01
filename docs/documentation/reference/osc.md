# Les messages OSC

## Reçus

BBFx écoute dès qu'un [OscInputNode](noeuds-entrees.md#entrée-osc-oscinputnode) existe. Port d'office : 9000 (UDP).

| Adresse | Valeur | Effet |
|---|---|---|
| `/bbfx/play` | aucune, ou 0 | Lance la lecture. Avec 0 : pause. |
| `/bbfx/stop` | aucune | Pause, puis retour au début. |
| `/bbfx/section` | nom, ou rang à partir de 1 | Va à une section de la [partition](../guide/scenes-partition.md), à la fin de la mesure. |
| `/bbfx/scene` | nom, puis 0, 1 ou 4 | Montre une scène : tout de suite (0), au prochain battement (1) ou à la prochaine mesure (4). |
| `/bbfx/bpm` | 20 à 300 | Change le tempo. |
| `/bbfx/set/<nœud>/<entrée>` | nombre | Donne une valeur à une entrée sans lien. |
| `/bbfx/preset/load/<nom>` | aucune | Ajoute un preset. |
| `/bbfx/node/enable/<nœud>` | aucune | Allume un nœud. |
| `/bbfx/node/disable/<nœud>` | aucune | Éteint un nœud. |

Ces commandes n'agissent que si l'adresse passe le filtre d'un `OscInputNode` de la scène.

Les messages groupés (`#bundle`) sont lus un par un, dans leur ordre. Vrai et faux comptent pour 1 et 0.

Tout message accepté, commandes comprises, donne ses valeurs aux sorties `value1` à `value8` du nœud. `trigger` vaut alors 1 pendant une image.

## Le filtre

| Filtre | Reçoit |
|---|---|
| `/bbfx/*` | Tout ce qui commence par `/bbfx/`. C'est le choix d'office. |
| `/salon/fader?` | `/salon/fader1`, `/salon/fader2`… |
| `*` | Tout. |

## Envoyés

[OscOutputNode](noeuds-envois.md#sortie-osc-oscoutputnode) envoie `value1` à `value8` ensemble à l'adresse choisie, port 9001 d'office, dès que l'une d'elles change.

## Depuis un script

```lua
bbfx.osc.send("192.168.1.20:9001", "/lumiere/rouge", 1.0)
```

Les autres fonctions sont dans [l'API Lua](api-lua.md).
