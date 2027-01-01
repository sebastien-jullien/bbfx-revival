# La caméra en direct

Un nœud **Caméra en direct** met dans le show l'image d'une caméra branchée au PC : la salle, un musicien, toi. Cette image se relie partout où une vidéo se relie.

> Ne pas confondre avec les [caméras de la scène](cameras.md), qui choisissent d'où l'on regarde le décor 3D.

## Allumer la caméra

1. Crée un nœud **Caméra en direct**.
2. Si le PC a une caméra, BBFx te demande ton accord. Clique sur **L'allumer**.
3. Relie sa sortie **Texture prête** à un nœud **Image plein écran**, à un tunnel, à un essaim ou à un fluide.

Tant que tu n'as pas dit oui, la caméra reste éteinte et un film joue à sa place. Ton oui est retenu pour ce projet, sur ce PC : un projet venu d'ailleurs te le demande toujours.

En mode Performance, BBFx ne pose pas la question : elle cacherait tes commandes. Un message te prévient, et tu l'allumes par le témoin.

## Le témoin

Dès qu'un projet emploie une caméra et que le PC en a une, un témoin se montre en haut de la fenêtre.

| Témoin | Sens |
|---|---|
| **Caméra allumée**, avec un point rouge | Elle filme. |
| **Caméra éteinte** | Un film joue à sa place. |
| **Aucune caméra ne répond** | Tu as dit oui, mais aucune caméra ne marche : vérifie qu'elle est branchée et qu'un autre programme ne l'emploie pas. |

Un clic sur le témoin l'allume ou la coupe, même pendant un show.

## Ce que devient l'image

- BBFx n'enregistre rien de ce que filme la caméra, et ne l'envoie nulle part de lui-même.
- L'image fait partie du show : elle va sur tes écrans, et vers les programmes qui [reçoivent l'image de BBFx](sorties-mapping.md#envoyer-limage-à-un-autre-logiciel).
- Pendant un [export](export.md), le film prend la place de la caméra.
- L'[assistant](assistant.md) ne peut ni l'allumer ni prendre une photo avec elle sans te le demander, à chaque fois.

## La régler

| Réglage | Effet |
|---|---|
| **Caméra** | Laquelle montrer. **La première trouvée** convient partout. |
| **Taille**, **Images par seconde** | Parmi ce que donne la caméra. **Automatique** choisit pour toi. |
| **Miroir** | Échange la gauche et la droite. |
| **Zoom**, **Place en largeur**, **Place en hauteur** | Choisissent une partie de l'image. |
| **Clarté**, **Contraste**, **Couleurs** | À **Couleurs** 0, l'image est en noir et blanc. |
| **Arrêt sur image** | À partir de 0,5, l'image se fige. |
| **Retard** | Montre le passé, jusqu'à deux secondes. |
| **Film de remplacement** | Ce qui joue quand la caméra est éteinte ou absente. |

Si la caméra se débranche, sa dernière image reste. Rebranche-la : elle repart toute seule.

## Découper une personne

Un nœud **Silhouette** sépare une personne du décor. Il ne reconnaît pas les gens : il compare l'image à la scène vide.

1. Relie la caméra à **Image à découper**.
2. Monte **Apprendre le fond** à 1.
3. Sors du champ. BBFx te laisse 3 secondes, réglées par **Temps pour sortir du champ**, puis retient la scène vide.
4. Reviens : tu es seul à l'image.

Pour que cela marche bien, la caméra ne doit pas bouger et la lumière doit rester la même. Si elle change, ramène **Apprendre le fond** à 0, puis recommence à l'étape 2.

| Réglage | Effet |
|---|---|
| **Méthode** | **Fond appris** ; **Fond de couleur**, pour un tissu uni ; **Parties claires** ou **Parties sombres**. |
| **Montrer** | **La personne**, **La silhouette** en une couleur, ou **Le contour**. |
| **Seuil** | Plus haut, moins de choses sont prises pour la personne. |
| **Douceur des bords** | Des bords nets ou fondus. |

![Une silhouette et son contour.](../images/silhouette.webp)
*Une silhouette et son contour.*

## Jouer avec ses gestes

Le même nœud mesure les mouvements. Relie ses sorties comme n'importe quelle autre :

- **Mouvement** : de 0, rien ne bouge, à 1, tout bouge ;
- **Mouvement : place en largeur** et **Mouvement : place en hauteur** : où ça bouge dans l'image ;
- **Présence** : la place que prend la personne dans l'image.

> La famille **Caméra en direct** de la galerie a deux effets prêts. Sans caméra, un danseur filmé d'avance les fait marcher.
