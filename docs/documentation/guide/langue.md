# La langue de BBFx

BBFx parle français et anglais. Au premier lancement, il prend la langue de l'ordinateur ; si elle n'est ni l'une ni l'autre, il s'ouvre en anglais.

## Changer de langue

1. Ouvre **Fichier > Réglages...** (Ctrl+,), onglet **Général**.
2. Dans **Langue**, choisis **Français**, **English**, ou **Celle de ce PC**.
3. Clique sur **Enregistrer**. Tout change aussitôt, sans relancer BBFx.

Pour l'essayer une seule fois, donne à la variable `BBFX_LANGUAGE` la valeur `en` ou `fr` avant de lancer BBFx : ton réglage ne change pas.

```powershell
$env:BBFX_LANGUAGE = "en"; .\bbfx-studio
```

## Ce qui change, et ce qui ne change pas

Les menus, les panneaux, les messages, les noms des nœuds, de leurs entrées et de leurs réglages passent dans la langue choisie.

Un projet, lui, ne change pas. Il garde des noms techniques, les mêmes pour tout le monde : le nœud **Lumière** s'y appelle `LightNode`, et sa **Puissance** s'appelle `power`. Un projet fait en français s'ouvre donc tel quel sur un BBFx en anglais, et un script Lua marche dans les deux.

Le nom technique apparaît quand la souris reste sur le nom d'une entrée ou d'un réglage, dans l'Inspecteur. C'est lui qu'il faut écrire dans un script Lua, dans la console ou dans un message OSC. [Tous les nœuds](../reference/noeuds.md) donne les deux noms.

Restent en anglais : la console, le journal et les erreurs de Lua. Les noms des effets, des scènes et des shows de la galerie, comme Crystal Cave, sont des titres : ils ne se traduisent pas.

Quand BBFx est en français, les recherches (**Créer un nœud**, la galerie, la palette de commandes) comprennent aussi l'anglais : « lumière » et « light » trouvent la même chose. En anglais, elles ne comprennent que l'anglais.

## Traduire BBFx dans une autre langue

Chaque langue tient dans un fichier du dossier `resources/lang`. Copie `fr.json` sous le code de la nouvelle langue, par exemple `it.json`, et traduis ce qui est à droite des deux points :

| Partie | Contenu |
|---|---|
| `language` | Le nom de la langue, tel qu'il s'affiche dans les réglages. |
| `keys` | Les noms des touches. |
| `names` | Les noms des entrées, des sorties et des réglages. |
| `nodes` | Les nœuds : leur nom, leur aide, et les noms qui leur sont propres. |
| `texts` | Tous les textes de l'interface, rangés par leur texte anglais. |
| `choices` | Les choix des listes. |
| `parts` | Les parties d'un morceau : couplet, refrain… |
| `words` | Des mots de plus pour les recherches. |

La langue apparaît dans la liste au prochain lancement. Un texte absent s'affiche en anglais : on peut donc avancer petit à petit. Garde les signes comme `%d`, `%s` et `{}` : BBFx y met un nombre ou un nom.
