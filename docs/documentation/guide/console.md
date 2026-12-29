# La console

La **console** (F2) commande BBFx en Lua, un langage simple. Elle sert à régler ce que l'interface ne montre pas, à automatiser un travail et à comprendre un souci.

![La console, après graph() puis return dbg.fps().](../images/p_console.webp)
*La console, après `graph()` puis `return dbg.fps()`.*

## Les gestes

| Geste | Effet |
|---|---|
| Entrée | Lance la ligne. Pour voir une valeur, commence par `return` : `return dbg.fps()`. |
| **Tab** | Complète une commande, ou, entre guillemets, un nom de nœud, de type ou de preset. S'il y a plusieurs choix, en donne la liste. |
| Flèches haut et bas | Rappelle les lignes précédentes. |
| **Plusieurs lignes** | Écrit plusieurs lignes : Entrée passe à la ligne, **Maj+Entrée** ou **Exécuter** lance le tout. |
| **Tout copier**, **Effacer** | Copie ou efface le texte. |

## Premiers mots

```lua
help()                            -- les commandes de base
graph()                           -- les nœuds et les liens
ports("cube")                     -- les entrées et sorties du nœud « cube »
set("cube", "position.y", 10)     -- donne une valeur
```

Remplace `cube` par un nom lu dans `graph()`.

## Fabriquer une scène

Les commandes `dbg` font tout ce que fait l'interface. Leurs messages s'écrivent dans le terminal, pas dans le panneau : c'est la fenêtre noire ouverte avec BBFx, ou celle d'où tu l'as lancé. `dbg.help()` y écrit leur liste.

Crée deux nœuds :

```lua
dbg.create("SceneObjectNode", "cube")
dbg.create("LFONode", "vague")
```

Puis relie-les :

```lua
dbg.link("vague", "out", "cube", "position.y")
dbg.set("vague", "frequency", 0.5)
dbg.set("vague", "amplitude", 20)   -- 20 unités vers le haut et vers le bas
```

`dbg.link` et `dbg.set` attendent le nœud que tu viens de créer : avec **Plusieurs lignes**, tu peux tout lancer d'un coup. `dbg.get` et `ports` ne l'attendent pas : lance-les ensuite.

## Lancer un script

Un fichier `.lua` se lance en le faisant glisser sur la fenêtre, ou au démarrage :

```powershell
.\bbfx-studio lua\demos\ma_scene.lua
```

Toutes les commandes sont dans [la référence `dbg`](../reference/dbg.md), et les outils du moteur dans [l'API `bbfx`](../reference/api-lua.md).
