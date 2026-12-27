# Les presets et les modèles

- Un **effet**, ou preset, est un morceau de graphe prêt à l'emploi, qui s'ajoute à ta scène.
- Une **scène** est un monde complet, qui s'ajoute à ton projet et se joue dans ton show.
- Un **modèle** (template) est un petit projet de départ, qui remplace le tien.
- Un **exemple technique** est un projet qui montre une partie du programme.

La [galerie](../demarrer/galerie.md) les montre tous en images animées.

## Ajouter un effet

Dans le panneau **Presets** (F6), ouvre un groupe et double-clique sur une ligne. Tu peux aussi la faire glisser dans la vue 3D ou dans le Node Editor. Laisse la souris sur une ligne pour voir son aperçu. **Search presets...** cherche dans les noms, les descriptions et les mots-clés.

| Groupe | Contenu |
|---|---|
| **Effects** | Les 48 effets, en huit familles. |
| **Scenes** | Les 20 scènes livrées, et les tiennes. |
| **My Presets** | Les nœuds que tu as [enregistrés](#enregistrer-un-nœud-réglé). |
| **Plugins** | Ceux des [plugins](plugins.md) allumés. |
| **Classics** | Les presets d'avant la 3.6.0. |

Chaque effet arrive avec un `ControlsNode` : quelques gros réglages qui commandent tout le reste. Choisis ce nœud pour les bouger dans l'Inspector. La plupart des effets suivent la musique sans rien relier.

### Les presets d'avant

Les presets du groupe **Classics** ne suivent pas tous la musique.

Certains presets ont besoin d'un objet pour se voir :

- une **caméra** ou un **effet d'image** agit sur toute la scène, sans rien relier ;
- une **couleur** qui teinte un objet (`hue_cycle`, `material_cycle`) s'y relie toute seule : choisis l'objet avant de double-cliquer, ou lâche le preset sur l'objet. Sans objet, un message bleu le demande.

Les presets de déformation et de shader apportent leur propre objet : ils ne changent pas le tien. Pour déformer ton objet, choisis-le, puis, dans l'Inspector, clique sur **+** à côté de **Applied Effects** et prends **PerlinFxNode**. **WaveVertexShader**, au même endroit, le fait onduler. Pour le tordre, le gonfler ou le faire fondre, relie-lui un [DeformNode](essaims-formes.md#déformer-un-objet). Pour lui donner un shader, voir [les shaders](shaders.md).

Un preset est un point de départ. Certains suivent déjà le tempo (`flash_strobe`, `spark_burst`) ou le micro (`waveform_display`). Pour les autres, relie leurs entrées à un [MusicNode](musique.md#relier-la-musique-au-graphe).

Tous les [presets](../reference/presets.md) sont montrés dans la référence.

L'**Asset Browser** les propose aussi, avec une recherche et des favoris. **Add to Favorites**, au clic droit, met un élément en tête de liste ; **Remove from Favorites** l'en retire. À gauche, **Tags** ne garde que les éléments qui portent tous les mots choisis ; **Clear Tags** remet tout.

![L'Asset Browser. Les presets sont dans la catégorie Presets, à gauche.](../images/asset_browser_3.webp)
*L'Asset Browser. Les presets sont dans la catégorie Presets, à gauche.*

## Partir d'un modèle

**File > New from Template** ouvre un [modèle](../reference/modeles.md). **File > Technical Examples** ouvre un [exemple technique](../reference/demos.md), **File > Open Show** le projet d'un des huit shows. Un modèle peut aussi se faire glisser depuis l'Asset Browser vers le Node Editor. BBFx propose d'abord d'enregistrer ton travail.

![Les modèles, dans le menu File.](../images/menu_file_modeles.webp)
*Les modèles, dans le menu File.*

## Enregistrer un nœud réglé

1. Règle un nœud comme tu l'aimes.
2. Dans le Node Editor, clic droit sur son titre : **Save as Preset**.
3. Donne-lui un nom, puis clique sur **Save**. Si un de tes presets a déjà ce nom, il est remplacé sans question. Le nom d'un preset livré est refusé.

Il apparaît dans le groupe **My Presets**. Le fichier est rangé dans `Documents\BBFx\presets`.

Cette commande garde **un seul nœud** avec ses réglages, sans ses liens. Pour garder plusieurs nœuds reliés, fais-en une [scène](scenes-partition.md#créer-une-scène), ou [écris un preset](../developpeurs/ecrire-preset.md).

## La roue

En mode [Performance](performance.md), une roue lance les presets que tu y as mis. Clic droit sur un preset du panneau **Presets** : **Add to Wheel** ou **Remove from Wheel**.

La roue est gardée dans le projet.
