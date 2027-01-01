# Les scènes et la partition

Une **scène** est un monde à part : ses objets, ses lumières, ses effets et sa caméra. La **partition** dit quelle scène passe à quel moment du morceau. Ensemble, elles font un show.

## Créer une scène

Le plus rapide : dans le panneau **Presets** (F6), ouvre **Scènes** et double-clique sur l'une des cinquante scènes livrées.

Pour en faire une avec tes propres nœuds :

1. Dans le Graphe, choisis les nœuds.
2. Clic droit sur le titre de l'un d'eux, puis **Scène > Faire une scène de la sélection**.

La scène s'affiche comme un cadre. Un nœud déposé dans le cadre en fait partie. Le même menu **Scène** propose aussi **Mettre dans**, pour passer les nœuds dans une autre scène, et **Sortir de la scène**, pour les en sortir.

Un objet 3D appartient à une seule scène. Les valeurs, elles, peuvent passer d'une scène à l'autre par un lien.

![Les scènes d'un show, dans le Graphe : un cadre pour chacune.](../images/scenes_graphe.webp)
*Les scènes d'un show, dans le Graphe : un cadre pour chacune.*

> Seules les scènes à l'écran sont calculées. Une scène qui dort ne ralentit rien : tu peux en préparer autant que tu veux.

## Montrer une scène

Clic droit sur le cadre :

| Choix | Effet |
|---|---|
| **Montrer** | La scène passe à l'écran tout de suite. |
| **Montrer à la prochaine mesure** | Elle attend le début de la mesure suivante. |
| **Sélectionner la scène et ses nœuds** | Choisit le cadre et tous les nœuds de la scène. |
| **Enregistrer dans un fichier de scène...** | L'enregistre dans `Documents\BBFx\scenes`. Tu la retrouves dans le panneau **Presets**, pour tous tes projets. |
| **Défaire (garder ses nœuds)** | Supprime le cadre et garde les nœuds. |

En spectacle, les scènes se lancent depuis les [pads](performance.md).

### Les transitions

Chaque scène a sa façon d'entrer, réglée dans l'Inspecteur par **Transition**, et sa durée, **Battements**.

| Transition | Ce que tu vois |
|---|---|
| **Coupe** | Un changement net. |
| **Fondu** | Un fondu d'une image à l'autre. |
| **Fondu au noir** | Un passage par le noir. |
| **Flash** | Un éclair. |
| **Volet** | Un balayage. |
| **Zoom** | Un zoom. |
| **Glitch** | Une image qui se brise. |
| **Masque** | Un motif : ses parties sombres changent d'abord. **Masque** choisit une image. Sans image, une tache d'encre part du centre. |

### Les huit commandes

Toutes les scènes livrées répondent aux mêmes réglages, tenus par leur nœud **Commandes** : **Énergie**, **Vitesse**, **Densité**, **Couleur**, **Caméra**, **Lumière**, **Déformation** et **Surprise**. En mode Performance, huit curseurs les pilotent, quelle que soit la scène.

Tu peux bouger **Vitesse** en plein concert : le mouvement accélère ou ralentit à partir d'où il est, sans saut, puis se recale tout seul sur le tempo.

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
| **Nom**, **Couleur** | Nom et couleur sur la bande. Valide le nom avec **Entrée**. |
| **Scène** | La scène à montrer. **(celle d'avant continue)** garde celle d'avant. |
| **Transition**, **Battements** | Comment elle entre, et en combien de battements. Ces choix remplacent ceux de la scène. |
| **Plans et animations** | Les [plans de caméra](cameras.md) et les animations à lancer, chacun à sa mesure. |
| **Motifs** | Le motif que joue chaque séquenceur pendant la section. |
| **Y aller à la fin de la mesure** | Y va à la fin de la mesure. |
| **Répéter cette section en boucle** | La répète. Aller à une section placée après la boucle éteint la boucle. |
| **Dupliquer**, **Supprimer** | La copie, ou l'enlève. |

Si ton morceau est déjà chargé, le panneau **Musique** peut [écrire les sections pour toi](musique.md#les-parties-du-morceau).

La partition, les courbes et les accords de la timeline s'utilisent ensemble. Sans partition, tu joues le show à la main.

## Le séquenceur de pas

Un nœud **Séquenceur** répète un rythme que tu dessines : huit pistes de 16 ou 32 pas. 16 pas durent une mesure, 32 en durent deux.

1. Crée le nœud et choisis-le.
2. Dans l'Inspecteur, clique sur les pas à jouer.
3. Relie **Ligne 1** à ce qui doit battre : une lumière, une taille, le **Coup de zoom** d'un plan.

![Un séquenceur dans l'Inspecteur.](../images/inspector_sequenceur.webp)
*Un séquenceur dans l'Inspecteur.*

**Attaque** et **Relâchement** règlent la montée et la retombée de chaque piste, en secondes. **Swing** retarde un pas sur deux, pour un rythme moins raide.

Le nœud garde huit motifs, de **A** à **H**. La partition choisit celui de chaque section.
