# Les fluides

Un nœud **Fluide** calcule un vrai fluide : de l'encre sur du papier, de la fumée, de la peinture épaisse ou de l'huile. La musique ouvre ses jets.

![Des gouttes d'encre sur du papier.](../images/fluide.webp)
*Des gouttes d'encre sur du papier.*

## Voir un premier fluide

Un fluide produit une image. Pour la voir, il faut la poser quelque part :

1. Crée un nœud **Fluide** et un nœud **Image plein écran**.
2. Relie la sortie **Texture prête** du fluide à l'entrée **Source de la matière** du plein écran.
3. Relie **Kick** d'un nœud [Musique](musique.md#relier-la-musique-au-graphe) à **Jet 1**, et **Snare** à **Jet 2**.

La même sortie se relie à un tunnel, à un monde, à un essaim, aux faces d'un objet : partout où une vidéo se relie.

| **Aspect** | Résultat |
|---|---|
| **Encre** | De l'encre sur une feuille, dont **Papier** donne la couleur. |
| **Fumée** | De la fumée dans le noir. |
| **Peinture** | Une peinture épaisse, éclairée. |
| **Huile** | Une huile irisée. |

## Les jets

Il y en a huit, de **Jet 1** à **Jet 8**. Chacun s'ouvre quand son entrée monte.

- **Disposition** les place : **Anneau**, tout autour ; **Point**, au même endroit ; **Rangée**, côte à côte ; **Hasard**, ailleurs à chaque fois.
- **Largeur**, **Force** et **Quantité d'encre** règlent ce qu'ils versent. Avec **Quantité d'encre** à 0, ils poussent sans colorer.
- **Couleurs des jets** : **Deux couleurs**, **Arc-en-ciel**, ou **À chacun la sienne**, avec **Couleur du jet 1** à **Couleur du jet 8**.
- **Place en largeur** et **Place en hauteur** les déplacent. Fais glisser ces curseurs, ou relie-les à une manette : la place qui bouge pousse le fluide, comme un doigt.

## Le mouvement

| Réglage | Effet |
|---|---|
| **Épaisseur** | De l'eau, à 0, au miel, à 1. |
| **Tourbillons** | La force des petits tourbillons. |
| **Remous** | Des courants lents, même sans aucun jet. |
| **Montée** | L'encre monte ; en dessous de 0, elle tombe. |
| **Effacement** | À 0, l'encre reste. Plus haut, elle disparaît plus vite. |
| **Feuille neuve** | À 1, la feuille redevient propre. |
| **Bords** | **Fermés**, l'encre rebondit ; **Ouverts**, elle sort ; **Sans fin**, elle revient de l'autre côté. |

## Faire fondre un mot ou une image

1. Écris un mot dans **Texte**, ou relie une image à **Image à fondre**.
2. Monte **Fonte** : le courant l'emporte. Redescends-la : le mot se reforme.

Avec **Rôle du texte** sur **Obstacle**, le mot ne fond pas : l'encre le contourne. **Obstacle** fait de même avec une image reliée.

![Un mot qui part en fumée.](../images/fluide_mot.webp)
*Un mot qui part en fumée.*

## Le pousser avec un film ou une caméra

Relie une vidéo, ou une [caméra](camera-direct.md), à **Film qui pousse** : tout ce qui bouge dans l'image remue l'encre. **Poussée** en règle la force.

> Si l'image ralentit, baisse **Finesse** : le fluide est plus doux, et plus léger pour la carte graphique.
