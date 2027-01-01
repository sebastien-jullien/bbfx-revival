# Les essais

## Tout vérifier

Depuis la racine du dépôt, le dossier `bbfx-revival` :

```powershell
.\bbfx-tests
```

Il faut [Python 3](https://www.python.org) : le pont, les textes, le paquet et les faux programmes s'en servent.

| Option | Effet |
|---|---|
| `-Config Release` | Une seule version. |
| `-Only presets,ui` | Quelques étapes. |
| `-Build` | Compile d'abord tout ce que les essais demandent. À mettre la première fois. |
| `-Parallel 3` | Nombre d'essais à la fois : 5 d'office. |
| `-Limit 5400` | Durée maximale d'une suite, en secondes : 5 400 d'office. |
| `-BuildDir` | Autre dossier de compilation : celui qui contient `Debug` et `Release`. |
| `-OutDir` | Autre dossier du rapport. |

La commande finit par un verdict et un rapport dans `build\tests\<date>`. Aucun son n'est joué, et tes fichiers ne sont pas touchés. Les paquets de lumière ne quittent pas ce PC : aucun vrai appareil ne s'allume.

Plusieurs essais tournent en même temps. Pour aller plus vite :

- les plus longs commencent les premiers ;
- `matrix`, `worlds` et `tunnel` se jouent en plusieurs parts à la fois ;
- ce qui juge une vitesse passe à la fin, seul, pour ne pas être faussé par le reste.

Une étape jouée en plusieurs passages n'a qu'une ligne dans le rapport. S'il manque une partie, elle échoue. Quand il reste moins de 1,5 Go de mémoire, rien de plus n'est lancé tant que la place n'est pas revenue.

Sous Linux, la commande est `bash bbfx-tests`. Elle essaie la version Release ; ajoute `--config Debug` pour l'autre, ou `--config Both` pour les deux. Les autres options s'y écrivent `--only presets,ui`, `--build`, `--parallel 3` (3 d'office), `--limit 5400` et `--out`. Si le gestionnaire de trousseau de GNOME est installé, la recette en ouvre un à elle, vide, pour essayer les secrets gardés.

Un écran est nécessaire. Sans bureau, donne-lui un écran virtuel :

```sh
xvfb-run -a -s "-screen 0 1920x1080x24" bash bbfx-tests
```

## Les étapes

| Étape | Vérifie |
|---|---|
| `regression`, `engine`, `demos` | Le moteur et les exemples techniques. |
| `autotest` | La suite interne `dbg.test()`. |
| `audio`, `video`, `tempo` | Le son, la vidéo, le rythme. |
| `types`, `presets`, `contents` | Chaque nœud, chaque preset, chaque ressource. |
| `projects`, `graph`, `studio`, `effects`, `plugins` | Projets, graphe, panneaux, effets, plugins. |
| `performance`, `shortcuts`, `controllers`, `outputs`, `delivery`, `show` | Le concert, les touches, MIDI et OSC, les sorties, l'export, l'image du public. |
| `reported`, `repaired` | Les défauts relevés en écrivant cette documentation. |
| `ui` | De vrais clics et de vraies touches. |
| `nomic`, `startup`, `port` | Sans micro, après une coupure, la commande locale. |
| `music`, `score`, `scene`, `clock`, `take` | Le morceau et son analyse, la partition, les scènes, l'horloge MIDI, les prises. |
| `export`, `clips` | La vidéo exportée et ses images, les vidéos lues. |
| `light`, `many` | Lumières, matières et halo ; essaims, grains et formes. |
| `pack`, `matrix`, `gallery` | Les contenus livrés, leurs licences, la galerie. |
| `remote`, `link` | Les commandes par le réseau ; deux BBFx qui jouent ensemble. |
| `loading`, `arrivals`, `rate`, `speed`, `secondstart` | L'image ne s'arrête pas, sa cadence, le démarrage. Les trois dernières en Release seulement. |
| `language`, `texts` | Les deux langues à l'écran ; aucun texte oublié, aucun mot hors du glossaire ; la documentation : liens, images, noms. |
| `tunnel`, `worlds`, `fluid`, `graphic`, `points`, `volumes` | Les tunnels, les mondes, l'encre et la fumée, le graphisme, les nuages de points, les volumes. |
| `camera` | L'accord pour la caméra, et la silhouette, avec une fausse caméra. |
| `field`, `bodies` | Les lampes en nombre, leurs faisceaux et leurs ombres ; les corps des appareils et les structures. |
| `library`, `fixture`, `layers` | Les fiches d'appareils et leurs imports ; le nœud d'appareils ; les motifs, les images et les groupes. |
| `dmx`, `tape` | L'Art-Net et le sACN, avec un faux boîtier ; les shows de console enregistrés. |
| `welcome` | L'accueil de qui vient avec ses lampes : la galerie, les modèles de lumière et leur guide. |
| `desk`, `tools` | Le pupitre, les états, l'accord d'envoi ; les outils de lumière de l'assistant. |
| `mend_core`, `mend_nodes`, `mend_panels`, `mend_plugins` | Les défauts d'avant la 3.9, corrigés. La dernière parle à un faux site Web, `tests/fake_web.py`. |
| `ui-fr`, `studio-fr`, `shortcuts-fr`, `answers-fr`, `camera-fr`, `desk-fr`, `lumiere_depart-fr` | Les mêmes suites, avec l'interface en français. |
| `assistant`, `answers` | Les 52 outils de l'assistant ; ses réponses, avec un faux programme et un faux service. |
| `bridge` | Le pont `bbfx-mcp`, et ce qu'un autre programme peut ou ne peut pas demander. |
| `safety`, `files`, `projection` | Le code reçu et les plugins, les fichiers gardés, l'image des sorties. |
| `picture`, `keyboard` | La taille de l'image projetée ; Ctrl+Z, qu'un champ ait le clavier ou non. |
| `package`, `intact` | Le paquet livré (en Release seulement), et tes fichiers restés intacts. |

> Les étapes `dmx` et `tape` parlent à un boîtier simulé, `tests/fake_dmx.py`. Elles vérifient chaque octet, mais pas un vrai appareil : l'envoi n'a pas encore été essayé sur du vrai matériel.

Aucune étape ne parle à un vrai modèle : rien n'est envoyé sur Internet, et ton abonnement n'est pas touché. Les demandes types, avec un vrai modèle, sont dans `lua/tests/assistant_eval.lua`, à lancer à la main.

## Essayer sans risque

Cinq variables isolent un essai. Pour ouvrir deux Studios à la fois, donne aussi à chacun son port, avec `BBFX_COMMAND_PORT` :

```powershell
$env:BBFX_USER_DIR = "D:\essai"; $env:SDL_AUDIO_DRIVER = "dummy"; $env:BBFX_MIDI = "off"; $env:BBFX_CAMERA = "off"; $env:BBFX_DMX = "off"; .\bbfx-studio
```

Ces variables durent jusqu'à la fermeture de la fenêtre PowerShell. Pour retrouver le son, le MIDI, la caméra, l'envoi aux appareils et tes fichiers, ouvre une autre fenêtre.

Pour lancer un seul essai d'interface, tape dans la [console](../guide/console.md) :

```lua
dbg.run_ui_tests("U-060")
```

Sans nom, ils passent tous. Ensuite, `return dbg.ui_tests_result().passed` donne le nombre d'essais réussis.

## Écrire un essai

Un essai est un script Lua. `T.wait(n)` laisse passer `n` images :

```lua
package.path = "lua/?.lua;" .. package.path
local T = require "tests.harness"

T.run({
    { "un lien porte la valeur", function()
        dbg.create("MathNode", "calcul")
        T.wait(4)
        dbg.set("calcul", "a", 2)
        dbg.set("calcul", "b", 3)
        T.wait(2)
        T.near("2 + 3 = 5", dbg.get("calcul", "out"), 5, 0.001)
    end },
})
```

Range le fichier dans `lua\tests`, puis lance-le :

```powershell
.\bbfx-studio lua\tests\mon_essai.lua
```

Le Studio se ferme tout seul, avec le code 0 si tout passe.

| Fonction | Vérifie |
|---|---|
| `T.check(nom, vrai, détail)` | Une condition. |
| `T.equal(nom, obtenu, attendu)` | Une égalité. |
| `T.near(nom, obtenu, attendu, écart)` | Un nombre, à peu près. |
| `T.wait_until(fonction, images)` | Attend qu'une condition devienne vraie. |

### Découper une longue suite

Une suite livrée finit par `T.parts`, avec la liste de ses parties. La recette peut alors les répartir entre plusieurs Studios :

```lua
return T.parts({
    { "les couleurs", couleurs },
    { "les ombres", ombres },
    { "la cadence", cadence, timed = true },
})
```

| Marque | Effet |
|---|---|
| `timed = true` | Cette partie juge une vitesse. Elle passe à la fin, quand rien d'autre ne tourne. |
| `shared = true` | Cette partie entre dans chaque part, et se répartit elle-même : elle demande `T.mine()` devant chaque contenu. |

La variable `BBFX_SHARE` dit quoi jouer : `2/4` pour la deuxième part sur quatre, `timed` pour les seules parties de vitesse. Sans elle, tout passe. Pour que la recette prépare le passage de vitesse, ajoute aussi le nom de la suite à la liste `$Timed` de `bbfx-tests.ps1`.

## Comparer deux images

L'image bouge avec la musique : pour en comparer deux, il faut rejouer la même partie. `dbg.replay(battement)` repart d'un battement et avance à pas fixe, comme un export. `dbg.replay()` revient au direct. Les images rejouées n'attendent pas l'écran : elles passent aussi vite que le PC le peut. `dbg.image_stats()` mesure l'image affichée :

```lua
package.path = "lua/?.lua;" .. package.path
local T = require "tests.harness"

local function clarte(battement)
    dbg.replay(battement)
    T.wait(30)
    local mesure = dbg.image_stats()
    dbg.replay()
    return mesure.mean
end

T.run({
    { "la commande Power éclaire", function()
        dbg.new()            -- une scène vide
        T.wait(6)
        dbg.preset("searchlights")
        T.ready()
        local avant = clarte(16)
        T.near("la même partie rend la même image", clarte(16), avant, 0.5)
        dbg.set("searchlights_controls", "power", 1)
        T.check("plus de lumière, image plus claire", clarte(16) > avant + 3)
    end },
})
```

| Mesure | Ce qu'elle dit |
|---|---|
| `busy` | Part de l'image qui sort du fond, de 0 à 1. Le fond est la teinte la plus répandue. |
| `mean` | Clarté moyenne, de 0 à 255. |
| `colors` | Nombre de teintes qui comptent : chacune couvre au moins 0,2 % de l'image. |
| `grain` | Trame ou grain : un dégradé lisse reste près de 0. |
| `thumb` | L'image réduite à 16 × 9 points : trois nombres par point (rouge, vert, bleu), de 0 à 255. |

## Les suites livrées

Elles sont dans `lua/tests` : `v353_*.lua`, `v360_*.lua`, `v361_*.lua`, `v362_*.lua`, `v370_*.lua`, `v380_*.lua` et `v390_*.lua`. Lance-les par leur étape, par exemple `.\bbfx-tests -Only audio` : ouvertes directement, la plupart ne font rien. Les [commandes `dbg`](../reference/dbg.md) pilotent le Studio comme le ferait une main.
