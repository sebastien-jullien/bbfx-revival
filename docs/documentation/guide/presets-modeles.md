# Les presets et les modèles

- Un **effet**, ou preset, est un morceau de graphe prêt à l'emploi, qui s'ajoute à ta scène.
- Une **scène** est un monde complet, qui s'ajoute à ton projet et se joue dans ton show.
- Un **modèle** (template) est un petit projet de départ, qui remplace le tien.
- Un **exemple technique** est un projet qui montre une partie du programme.

La [galerie](../demarrer/galerie.md) les montre tous en images animées.

## Ajouter un effet

Dans le panneau **Presets** (F6), ouvre un groupe et double-clique sur une ligne. Tu peux aussi la faire glisser dans la vue 3D ou dans le Graphe. Laisse la souris sur une ligne pour voir son aperçu. **Chercher un preset...** cherche dans les noms, les descriptions et les mots-clés.

| Groupe | Contenu |
|---|---|
| **Effets** | Les 83 effets, en quatorze familles. |
| **Scènes** | Les 50 scènes livrées, et les tiennes. |
| **Mes presets** | Les nœuds que tu as [enregistrés](#enregistrer-un-nœud-réglé). |
| **Plugins** | Ceux des [plugins](plugins.md) allumés. |
| **Classiques** | Les presets d'avant la 3.6.0. |

Chaque effet arrive avec un nœud **Commandes** : quelques gros réglages qui commandent tout le reste. Choisis ce nœud pour les bouger dans l'Inspecteur. La plupart des effets suivent la musique sans rien relier.

### Les presets d'avant

Les presets du groupe **Classiques** ne suivent pas tous la musique.

Certains presets ont besoin d'un objet pour se voir :

- une **caméra** ou un **effet d'image** agit sur toute la scène, sans rien relier ;
- une **couleur** qui teinte un objet (`hue_cycle`, `material_cycle`) s'y relie toute seule : choisis l'objet avant de double-cliquer, ou lâche le preset sur l'objet. Sans objet, un message bleu le demande.

Les presets de déformation et de shader apportent leur propre objet : ils ne changent pas le tien. Pour déformer ton objet, choisis-le, puis, dans l'Inspecteur, clique sur **+** à côté de **Effets appliqués** et prends **Déformation Perlin**. **Vague**, au même endroit, le fait onduler. Pour le tordre, le gonfler ou le faire fondre, relie-lui un nœud [Déformation](essaims-formes.md#déformer-un-objet). Pour lui donner un shader, voir [les shaders](shaders.md).

Un preset est un point de départ. Certains suivent déjà le tempo (`flash_strobe`, `spark_burst`) ou le micro (`waveform_display`). Pour les autres, relie leurs entrées à un nœud [Musique](musique.md#relier-la-musique-au-graphe).

Tous les [presets](../reference/presets.md) sont montrés dans la référence.

Le panneau **Ressources** les propose aussi, avec une recherche et des favoris. **Ajouter aux favoris**, au clic droit, met un élément en tête de liste ; **Retirer des favoris** l'en retire. À gauche, **Étiquettes** ne garde que les éléments qui portent tous les mots choisis ; **Effacer les étiquettes** remet tout.

![Le panneau Ressources. Les presets sont dans la catégorie Presets, à gauche.](../images/asset_browser_3.webp)
*Le panneau Ressources. Les presets sont dans la catégorie Presets, à gauche.*

## Partir d'un modèle

**Fichier > Nouveau à partir d'un modèle** ouvre un [modèle](../reference/modeles.md). **Fichier > Exemples techniques** ouvre un [exemple technique](../reference/demos.md), **Fichier > Ouvrir un show** le projet d'un des onze shows. Un modèle peut aussi se faire glisser depuis le panneau Ressources vers le Graphe. BBFx propose d'abord d'enregistrer ton travail.

![Les modèles, dans le menu Fichier.](../images/menu_file_modeles.webp)
*Les modèles, dans le menu Fichier.*

## Enregistrer un nœud réglé

1. Règle un nœud comme tu l'aimes.
2. Dans le Graphe, clic droit sur son titre : **Enregistrer en preset**.
3. Donne-lui un nom, puis clique sur **Enregistrer**. Si un de tes presets a déjà ce nom, il est remplacé sans question. Le nom d'un preset livré est refusé.

Il apparaît dans le groupe **Mes presets**. Le fichier est rangé dans `Documents\BBFx\presets`.

Cette commande garde **un seul nœud** avec ses réglages, sans ses liens. Pour garder plusieurs nœuds reliés, fais-en une [scène](scenes-partition.md#créer-une-scène), ou [écris un preset](../developpeurs/ecrire-preset.md).

## La roue

En mode [Performance](performance.md), une roue lance les presets que tu y as mis. Clic droit sur un preset du panneau **Presets** : **Ajouter à la roue** ou **Retirer de la roue**.

La roue est gardée dans le projet.
