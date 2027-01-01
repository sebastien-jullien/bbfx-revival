# Écrire un effet, une scène ou un show

Les contenus livrés avec BBFx sont de courts fichiers Lua. Les tiens s'écrivent de la même façon, avec `lua/show.lua`.

Cette page nomme les dossiers comme sous Windows. Sous Linux, `Documents\BBFx\presets` est `~/Documents/BBFx/presets`.

## Un effet

Enregistre ce fichier sous `Documents\BBFx\presets\mon_essaim.lua` :

```lua
local fx = require("show").new("Mon essaim", { about = "Des cubes qui respirent avec la musique" })
fx:knobs { { "Energy", 0.5 }, { "Color", 0 } }
fx:add("SwarmNode", "cubes", { layout = "grid", count = 2000, size = 120, order = "centre", moves = "height", glow_moves = 3 })
fx:drive("controls.energy", "cubes.sound", 10)
fx:colors({ "acid", "neon", "blood", "ice" }, { main = { "cubes.color" }, accent = { "cubes.second" } })
return fx:pack("Swarms", { "cubes", "musique" })
```

![L'effet de l'exemple, pendant un morceau.](../images/mon_essaim.webp)
*L'effet de l'exemple, pendant un morceau.*

Il apparaît dans le panneau **Presets**, sous **Mes presets**. Ajouté à un projet, il a ses deux curseurs, **Énergie** et **Couleur** : `Energy` et `Color` dans le fichier. Lance un morceau : les cubes montent et s'allument à partir du centre.

| Ligne | Ce qu'elle fait |
|---|---|
| `new(nom, options)` | Commence l'effet. `about` est la phrase affichée. |
| `knobs { … }` | Ses curseurs, avec leur valeur de départ. Leur nom s'écrit ensuite en minuscules : `controls.energy`. |
| `add(type, nom, réglages)` | Ajoute un nœud. Les réglages sont ceux de [la référence](../reference/noeuds.md). |
| `link(sortie, entrée)` | Relie deux nœuds. |
| `drive(sortie, entrée, gain, base)` | Relie en multipliant par `gain`, puis en ajoutant `base`. Une seule fois par entrée ; un curseur s'arrête à ses bornes, 0 et 1. |
| `hit(signal, curseur, entrée, gain, base)` | Un coup de la musique, dosé par un curseur. |
| `swell(curseur, entrée, gain, base, signal, force, poussée)` | Un curseur que la musique pousse : l'entrée reçoit le curseur, plus le coup dosé par un second curseur. |
| `colors(jeux, usages)` | Quatre jeux de couleurs pour le curseur `Color`, et ce que chaque couleur habille. |
| `pack(famille, mots)` | Termine le fichier. Les mots servent à la recherche. |

Un effet livré réagit toujours à la musique, sans réglage. `hit` sert pour une entrée libre, `swell` pour une entrée déjà tenue par un curseur. Ici, `Light` règle la lampe et `Kick` dose l'éclat de la grosse caisse :

```lua
local fx = require("show").new("Mon phare", { about = "Une lampe qui bat avec la grosse caisse" })
fx:knobs { { "Light", 0.3 }, { "Kick", 0.5 } }
fx:add("MusicNode", "music", { kick_fall = 0.25 })
fx:add("SceneObjectNode", "tete", { mesh_file = "lion_head.mesh", material = "Matter/Gold" })
fx:add("LightNode", "lampe", { light_type = "point", position = { 40, 60, 120 }, reach = 400 })
fx:swell("controls.light", "lampe.power", 6, 0, "music.kick", "controls.kick", 12)
return fx:pack("Light", { "lampe", "musique" })
```

Une faute arrête la lecture et donne le nom fautif : un réglage inconnu, un lien vers rien.

## Une scène

Une scène jouable a toujours les mêmes [huit commandes](../guide/scenes-partition.md#les-huit-commandes). `stage` les prépare, avec la musique et les couleurs :

```lua
local st, stage = require("show").stage("Ma grotte", { about = "Un couloir de cristaux", colors = { "violet", "ocean", "rose", "acid" } })
stage:add("EnvironmentNode", "lieu", { surroundings = "studio_neon", strength = 0.6 })
stage:add("SwarmNode", "cristaux", { mesh = "crystal.mesh", layout = "tunnel", count = 1100, size = 150, length = 460, copy_size = 17, material = "Matter/Ice" })
stage:add("LightNode", "lampe", { light_type = "point", position = { 0, 26, 20 }, reach = 200 })
stage:camera(220, 80, 40, 10)
st:drive("controls.light", "lampe.power", 5)
st:hit("music.snare", "controls.surprise", "cristaux.burst", 26)
st:tint("colors.main", "cristaux.color", "lampe.diffuse")
return st:pack("Scenes", { "cristal", "tunnel" })
```

![La scène de l'exemple.](../images/ma_grotte.webp)
*La scène de l'exemple.*

Range-la aussi dans `Documents\BBFx\presets`. `camera(loin, près, haut, bas)` pose un plan qui tourne lentement. La commande `Camera` l'approche, et la grosse caisse le pousse : ne relie pas `camera.punch` une seconde fois.

### Une scène de lumière

Des [appareils de lumière](../guide/lumiere-scene.md), un motif qui court dessus et un peu de brume suffisent :

```lua
local st, stage = require("show").stage("Mes lyres", { about = "Huit lyres sur un pont, au-dessus d'une chanteuse", colors = { "ice", "violet", "gold", "blood" } })
stage:add("EnvironmentNode", "salle", { surroundings = "studio_softbox", strength = 0.1, floor = "Matte Black", floor_height = 0, floor_mirror = 0.3 })
stage:add("FogNode", "brume", { fog_type = "exp2", density = 0.001, color = { 0.002, 0.002, 0.003 }, dust = 1 })
stage:add("SceneObjectNode", "chanteuse", { mesh_file = "stage_singer.mesh", scale = { 20, 20, 20 } })
stage:add("TrussNode", "pont", { shape = "bridge", length = 7, finish = "black", position = { 0, 100, -40 } })
stage:add("FixtureNode", "lyres", { profile = "bbfx/beam-head", count = 8, layout = "line", facing = "down", spacing = 0.8, position = { 0, 97, -40 }, tilt = 20, air = 6 })
stage:add("LightPatternNode", "course", { pattern = "run", direction = "width", size = 0.4, tail = 0.8 })
st:link("course.light", "lyres.light")
stage:camera(260, 130, 10, -20, { look = { 0, 52, 0 } })
st:drive("controls.light", "lyres.dimmer", 1)
st:drive("controls.deform", "lyres.fan", 90)
st:drive("controls.speed", "course.speed", 0.5)
st:tint("colors.main", "lyres.color")
return st:pack("Scenes", { "lyres", "concert" })
```

![La scène des lyres.](../images/mes_lyres.webp)
*La scène des lyres.*

- Un mètre vaut 20 unités : la chanteuse et les places sont multipliées par 20. Seuls `spacing` et la longueur du pont se donnent en mètres.
- `profile` est le nom d'une [fiche d'appareil](../reference/format-fiche.md).
- `FogNode` montre les faisceaux : sans brume, seul ce qu'ils touchent s'éclaire.
- Un motif, une image ou un groupe se relie à l'entrée `light` des appareils avec `st:link`. Les couches s'appliquent dans l'ordre des liens.
- Pour commander de vrais appareils, ajoute `universe` et `channel` au `FixtureNode`. L'envoi reste coupé tant que tu ne l'as pas [ouvert](securite.md#les-vrais-appareils).

Des exemples plus complets : `lua/scenes/amber_columns.lua` (des panneaux ELIDY), `lua/presets/beam_fan.lua` (un effet), et `lua/templates/light_elidy_wall.lua` (un projet, avec ses états lumineux et ses pads).

## Un show

Un show ajoute une musique, des sections et des tops, et se termine par `return show:document()`. Le plus simple est de partir d'un show livré : `lua/shows/ignition.lua`. Range le tien dans le même dossier, à côté du programme : la galerie le montre au lancement suivant.

| Ligne | Ce qu'elle fait |
|---|---|
| `new(nom, { music = …, bpm = … })` | Le morceau et son tempo. |
| `scene(nom, réglages)` | Ajoute une scène, qui reçoit ensuite ses nœuds avec `add`. |
| `include(nom)` | Pose une scène de la bibliothèque. |
| `section { "Intro", bars = 8, scene = "champ" }` | Une section de la [partition](../guide/scenes-partition.md). |
| `cue { action, bar = 1, beat = 1 }` | Un top. |
| `curve(entrée, points)` | Une courbe : `{ { 1, 0 }, { 9, 1, "smooth" } }`, mesure puis valeur. |
| `pads { … }` | Les pads du mode Performance. |

Le début de `lua/show.lua` explique chaque fonction.

## Sans `show.lua`

Un preset peut aussi être une simple table de nœuds et de liens. C'est la forme des presets rangés sous **Classiques**.

`Documents\BBFx\presets\ma_boule.lua` : une boule dont les bosses vont et viennent.

```lua
return {
    name = "ma_boule", version = 2, category = "Geometry",
    description = "Une boule qui respire",
    tags = { "boule" },
    build = function()
        return {
            primary = "vague",
            nodes = {
                { name = "boule",   type = "SceneObjectNode", params = { mesh_file = "geosphere4500.mesh" } },
                { name = "bosses",  type = "PerlinFxNode" },
                { name = "vague",   type = "LFONode" },
                { name = "echelle", type = "MapperNode" },
            },
            links = {
                { from = "boule",   fromPort = "entity", to = "bosses",  toPort = "entity" },
                { from = "vague",   fromPort = "out",    to = "echelle", toPort = "in" },
                { from = "echelle", fromPort = "out",    to = "bosses",  toPort = "displacement" },
            },
        }
    end,
}
```

Une fois ajouté, ses nœuds portent son nom en tête : `ma_boule_boule`, `ma_boule_bosses`… Tu peux donc l'ajouter plusieurs fois.

| Champ | Contenu |
|---|---|
| `name` | Nom, le même que le fichier. S'il est celui d'un preset livré, le tien s'affiche avec `(mine)` à la suite. |
| `version` | 2 pour cette forme, 3 pour celle de `show.lua`. |
| `category` | Catégorie dans le panneau. |
| `description`, `tags` | La phrase affichée, et des mots pour la recherche. |
| `build` | La fonction qui rend les nœuds et les liens, dans la table décrite ci-dessous. |

| Dans la table rendue par `build` | Contenu |
|---|---|
| `nodes` | Les nœuds : `name`, `type`, et dans `params` la valeur de leurs entrées ou réglages. |
| `links` | Les liens : `from` et `fromPort` au départ, `to` et `toPort` à l'arrivée. |
| `primary` | Le nœud principal : c'est lui qui reçoit les réglages du preset. |
| `params` | Les réglages donnés au nœud principal. `build` les reçoit et doit les rendre : `params = params`. |

Les nœuds qui ont besoin du temps sont reliés à l'horloge tout seuls. Le preset n'éclaire pas : ajoute une lampe, dans la scène ou dans le preset.

### Avec des réglages

`ParamSpec.declare` déclare des réglages. Leur valeur de départ est donnée au nœud `primary`, qui doit avoir des entrées ou des réglages du même nom. `min`, `max` et `label` ne changent rien à l'écran :

```lua
local ParamSpec = require "paramspec"
return {
    name = "mes_bosses", version = 2, category = "Geometry",
    description = "Une boule qui se hérisse",
    params = ParamSpec.declare({
        ParamSpec.float("displacement", 0.4, { min = 0, max = 1, label = "Force" }),
    }),
    build = function(params)
        return {
            primary = "bosses",
            nodes = {
                { name = "boule", type = "SceneObjectNode" },
                { name = "bosses", type = "PerlinFxNode" },
            },
            links = { { from = "boule", fromPort = "entity", to = "bosses", toPort = "entity" } },
            params = params,
        }
    end,
}
```

Il existe aussi `ParamSpec.int`, `bool`, `string`, `enum`, `color`, `vec3`, `mesh`, `texture`, `material`, `shader`, `particle` et `compositor`.

Les effets et les presets livrés, dans `lua/presets`, et les scènes, dans `lua/scenes`, sont autant d'exemples.

## Écrire un modèle

Un modèle prépare un petit projet. C'est un fichier Lua à mettre dans `lua/templates`, à côté du programme, et non dans `Documents\BBFx`. Au lancement suivant, il apparaît dans **Fichier > Nouveau à partir d'un modèle**, sous le nom du fichier :

```lua
return {
    name = "mon_modele",
    bpm = 120,
    description = "Un cube et une lampe",
    setup = function()
        dbg.create("SceneObjectNode", "cube")
        dbg.create("LightNode", "lampe")
    end,
}
```
