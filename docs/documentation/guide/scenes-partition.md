# Les scènes et la partition

Une **scène** est un monde à part : ses objets, ses lumières, ses effets et sa caméra. La **partition** dit quelle scène passe à quel moment du morceau. Ensemble, elles font un show.

## Créer une scène

Le plus rapide : dans le panneau **Presets** (F6), ouvre **Scenes** et double-clique sur l'une des vingt scènes livrées.

Pour en faire une avec tes propres nœuds :

1. Dans le Node Editor, choisis les nœuds.
2. Clic droit sur le titre de l'un d'eux, puis **Scene > Make a scene of the selection**.

La scène s'affiche comme un cadre. Un nœud déposé dans le cadre en fait partie. Le même menu **Scene** propose aussi **Move to**, pour passer les nœuds dans une autre scène, et **Take out of the scene**, pour les en sortir.

Un objet 3D appartient à une seule scène. Les valeurs, elles, peuvent passer d'une scène à l'autre par un lien.

![Les scènes d'un show, dans le Node Editor : un cadre pour chacune.](../images/scenes_graphe.webp)
*Les scènes d'un show, dans le Node Editor : un cadre pour chacune.*

> Seules les scènes à l'écran sont calculées. Une scène qui dort ne ralentit rien : tu peux en préparer autant que tu veux.

## Montrer une scène

Clic droit sur le cadre :

| Choix | Effet |
|---|---|
| **Show now** | La scène passe à l'écran tout de suite. |
| **Show on the next bar** | Elle attend le début de la mesure suivante. |
| **Save as a scene file...** | L'enregistre dans `Documents\BBFx\scenes`. Tu la retrouves dans le panneau **Presets**, pour tous tes projets. |
| **Dissolve (keep its nodes)** | Supprime le cadre et garde les nœuds. |

En spectacle, les scènes se lancent depuis les [pads](performance.md).

### Les transitions

Chaque scène a sa façon d'entrer, réglée dans l'Inspector par **Transition**, et sa durée, **Transition length (beats)**.

| Transition | Ce que tu vois |
|---|---|
| `cut` | Un changement net. |
| `crossfade` | Un fondu d'une image à l'autre. |
| `fade_black` | Un passage par le noir. |
| `flash` | Un éclair. |
| `wipe` | Un balayage. |
| `zoom` | Un zoom. |
| `glitch` | Une image qui se brise. |
| `mask` | Un motif : ses parties sombres changent d'abord. **Mask** choisit une image. Sans image, une tache d'encre part du centre. |

### Les huit commandes

Toutes les scènes livrées répondent aux mêmes réglages, tenus par leur `ControlsNode` : **Energy**, **Speed**, **Density**, **Color**, **Camera**, **Light**, **Deform** et **Surprise**. En mode Performance, huit curseurs les pilotent, quelle que soit la scène.

Tu peux bouger **Speed** en plein concert : le mouvement accélère ou ralentit à partir d'où il est, sans saut, puis se recale tout seul sur le tempo.

## Écrire la partition

La partition est la bande colorée, en haut de la [timeline](timeline.md). Chaque couleur est une section.

![La partition d'un show, au-dessus des pistes.](../images/partition.webp)
*La partition d'un show, au-dessus des pistes.*

| Geste | Effet |
|---|---|
| Double-clic dans le vide | Ajoute une section de quatre mesures à cet endroit. |
| **+** | Ajoute une section après la dernière. |
| Glisser une section | La déplace, de mesure en mesure. |
| Glisser son bord | Change sa durée. |
| Double-clic sur une section | Y va à la fin de la mesure. |
| Clic droit sur une section | Ouvre ses réglages. |

Les réglages d'une section :

| Réglage | Effet |
|---|---|
| **Name**, **Color** | Nom et couleur sur la bande. Valide le nom avec **Entrée**. |
| **Scene** | La scène à montrer. **(the one before goes on)** garde celle d'avant. |
| **Transition**, **Beats** | Comment elle entre, et en combien de battements. Ces choix remplacent ceux de la scène. |
| **Shots and animations** | Les [plans de caméra](cameras.md) et les animations à lancer, chacun à sa mesure. |
| **Patterns** | Le motif que joue chaque séquenceur pendant la section. |
| **Go there at the end of the bar** | Y va à la fin de la mesure. |
| **Loop this section** | La répète. |
| **Duplicate**, **Delete** | La copie, ou l'enlève. |

Si ton morceau est déjà chargé, le panneau **Music** peut [écrire les sections pour toi](musique.md#les-parties-du-morceau).

La partition, les courbes et les accords de la timeline s'utilisent ensemble. Sans partition, tu joues le show à la main.

## Le séquenceur de pas

Un `StepSequencerNode` répète un rythme que tu dessines : huit pistes de 16 ou 32 pas. 16 pas durent une mesure, 32 en durent deux.

1. Crée le nœud et choisis-le.
2. Dans l'Inspector, clique sur les pas à jouer.
3. Relie `track_1` à ce qui doit battre : une lumière, une taille, le `punch` d'une caméra.

![Un séquenceur dans l'Inspector.](../images/inspector_sequenceur.webp)
*Un séquenceur dans l'Inspector.*

**Attack** et **Release** règlent la montée et la retombée de chaque piste, en secondes. **Swing** retarde un pas sur deux, pour un rythme moins raide.

Le nœud garde huit motifs, de **A** à **H**. La partition choisit celui de chaque section.
