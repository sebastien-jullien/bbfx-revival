# Écrire un plugin

Un plugin est un dossier avec deux fichiers : `manifest.json`, sa carte d'identité, et `init.lua`, son programme.

## Commencer avec un modèle

Dans la [console](../guide/console.md) (F2) :

```lua
dbg.plugin_new_wizard("mon-nom.essai", "node_fx")
```

Le dossier `Documents\BBFx\plugins\mon-nom.essai` est créé. Allume le plugin dans **Plugins > Gérer...**.

| Modèle | Fabrique |
|---|---|
| `node_fx` | Un nœud qui transforme une valeur. |
| `node_generator` | Un nœud qui fabrique une valeur. |
| `preset` | Un preset. |
| `shader` | Un shader, avec son preset. |
| `panel` | Un panneau dans l'interface. |
| `output_template` | Une disposition de sorties. |

![Deux plugins fabriqués ainsi, allumés dans la fenêtre Plugins installés.](../images/dev_plugin.webp)
*Deux plugins fabriqués ainsi, allumés dans la fenêtre Plugins installés.*

## Le programme

```lua
return {
    onEnable = function(ctx)
        ctx.plugin.registerNodeType("my-fx", {
            category = "Fx",
            color    = { 1.0, 0.6, 0.3, 1.0 },
            inputs   = { "in", "gain" },
            outputs  = { "out" },
            params   = { gain = { default = 1.0, min = 0.0, max = 4.0 } },
            process  = function(self, ports)
                ports.out = ports["in"] * ports.gain
            end,
        })
    end,
    onDisable = function() end,
}
```

- Le nœud s'appelle `mon-nom.essai.my-fx`. Il est dans **En ligne > Fx**, au clic droit dans le vide du Graphe ; `Fx` vient de `category`.
- `process` est appelée à chaque image : garde-la rapide.
- `process` peut recevoir un troisième argument, `state` : une table gardée pour ce nœud seul, neuve au départ d'un export. Relié à plusieurs objets, le nœud est appelé pour chacun, avec une table par objet.
- Écrire un **texte** dans une sortie en fait un nom de forme, de matière ou de texture. Le nom de la sortie compte : `meshName` pour une forme, à relier à `mesh_source` ; `material_out` pour une matière ou `texture_out` pour une texture, à relier à `material_source`.

Une erreur n'arrête que cet appel. Après dix erreurs de suite, le nœud est mis en pause.

Enregistre `init.lua` ou `manifest.json` : BBFx relit le plugin tout seul. Une faute l'arrête, avec ceux qui en dépendent ; corrigée, ils repartent. Elle est écrite dans **Plugins > Erreurs**. Après avoir modifié une matière, une image ou un shader, clique sur **...**, puis **Recharger**, dans la fenêtre Plugins installés. Ajoute ensuite de nouveau le nœud ou le preset qui s'en sert.

## La carte d'identité

```json
{
  "id": "mon-nom.essai",
  "name": "Mon essai",
  "version": "1.0.0",
  "bbfx_version": ">=3.5",
  "author": { "name": "Mon nom" },
  "description": "Multiplie une valeur",
  "category": "Custom",
  "license": "MIT",
  "entry": "init.lua",
  "permissions": []
}
```

| Champ | Règle |
|---|---|
| `id` | Minuscules, chiffres et tirets, avec un seul point : `auteur.nom`. |
| `version` | Trois nombres. |
| `bbfx_version` | `>=3.5`, `^3.6`, `~3.9` ou `==3.9.0`. |
| `category` | Geometry, Color, PostProcess, Particle, Camera, Audio, Scene, Gamepad, Custom, OutputTemplate ou ScenePreset. |
| `license` | MIT, Apache-2.0, GPL-3.0, BSD-3-Clause, CC0-1.0 ou Proprietary. |
| `permissions` | Voir [les droits](securite.md#les-droits). |
| `tags`, `homepage` | Facultatifs. |
| `resources`, `nodes`, `presets` | Facultatifs. BBFx vérifie seulement que les fichiers cités existent. Pour lancer un fichier Lua, écris `dofile("nodes/mon-noeud.lua")` dans `init.lua`. |
| `dependencies` | Facultatif : les identifiants des plugins dont il a besoin, `["auteur.plugin"]`. Allumer le tien les allume d'abord. S'il en manque un, le tien ne démarre pas et dit lequel. En éteindre un éteint aussi ceux qui en ont besoin. |

## Ce que le plugin peut apporter

Un plugin ne reçoit que [les fonctions permises](securite.md#les-droits). `self`, dans `process`, donne le nom du nœud, ses ports et les objets reliés, rien de plus.

| Fonction de `ctx.plugin` | Effet |
|---|---|
| `registerNodeType(nom, table)` | Un nœud, décrit par la table montrée plus haut. |
| `registerPreset(nom, table)` | Un preset. La table contient `category`, `nodes`, `links` et `primary`, écrits comme dans [un preset](ecrire-preset.md), mais sans `build`. |
| `loadShader(fichier)` | Rend le nom complet d'un shader, `mon-nom.essai/fichier`, à donner à `vert_shader` ou `frag_shader`. |
| `loadTexture(fichier)` | Charge une image et rend son nom complet, que tout nœud peut montrer. |
| `loadMaterial(fichier)` | Charge les matières d'un fichier, et les relit après une modification. Rend le nom de la première. |
| `loadParticleTemplate(fichier)` | Rend le nom des premières particules du fichier. |
| `getId()`, `getVersion()`, `getDir()` | Son nom, sa version, son dossier. |

Avec le droit `ui`, un plugin ouvre un panneau :

```lua
bbfx.ui.registerPanel("Mon panneau", function()
    bbfx.ui.text("Bonjour")
    if bbfx.ui.button("Appuie") then print("merci") end
end)
```

![Les éléments d'un panneau, avec le nom de la fonction qui les dessine.](../images/dev_elements.webp)
*Les éléments d'un panneau, avec le nom de la fonction qui les dessine.*

Une fonction qui règle une valeur rend deux choses : vrai si elle vient de changer, puis la valeur à garder.

```lua
local force = 0.5
bbfx.ui.registerPanel("Mon réglage", function()
    local change, v = bbfx.ui.sliderFloat("Force", force, 0, 1)
    if change then force = v end
end)
```

Les outils de son, de bruit, de formes et de tempo sont dans [l'API Lua](../reference/api-lua.md).

## Traduire un plugin

Un plugin peut donner ses textes dans plusieurs langues. Écris-le en anglais, puis ajoute un dossier `lang`, avec un fichier par langue :

```json
{
  "nodes": {
    "mon-nom.essai.fleur": {
      "name": "Fleur",
      "help": "Une fleur qui s'ouvre avec la musique.",
      "names": { "petals": "Pétales" },
      "helps": { "petals": "Nombre de pétales." }
    }
  }
}
```

Sous `nodes`, écris le nom donné à `registerNodeType`, ou le nom complet du nœud : l'`id` du plugin, un point, puis ce nom.

C'est `lang/fr.json` pour le français. Sans ce dossier, les noms du plugin s'affichent tels quels.

## Transformer une scène en plugin

**Fichier > Exporter en plugin** écrit le plugin à ta place :

- **Une partie du graphe...** : les nœuds choisis, avec leurs liens (tout le graphe si rien n'est choisi) ;
- **Un preset de scène...** : toute la scène ;
- **Un modèle de sorties...** : la disposition des sorties.

Donne un nom, un auteur, une description et une licence, puis clique sur **Créer le plugin**. Le plugin est dans **Plugins > Gérer...**, éteint.

L'allumer remet en place ce qu'il contient : des nœuds choisis s'ajoutent à la scène, mais une scène ou des sorties **remplacent** celles qui sont ouvertes. **Ctrl+Z** annule.

## Vérifier et partager

```powershell
.\bbfx-studio --validate-plugin D:\plugins\mon-nom.essai
```

Mets ensuite le dossier dans un ZIP : il s'installe en le faisant glisser sur BBFx.

La fenêtre Plugins en ligne ne montre que les plugins inscrits au catalogue en ligne, avec le `README.md` dont le catalogue donne l'adresse.

Trois plugins d'exemple sont dans `lua/plugins`.
