# Les nuages de points

Un nœud **Grains** dessine un lieu, un film ou une statue avec des centaines de milliers de points. Il sait aussi les défaire en musique, puis les refaire.

![Une nef dessinée en points.](../images/nuage.webp)
*Une nef dessinée en points.*

## Montrer un lieu relevé

Un scanner 3D ou un téléphone qui en a la fonction écrit un fichier `.ply` : des points, avec leurs couleurs.

1. Crée un nœud **Grains**.
2. Mets **Forme** sur **Nuage de points**, puis choisis le fichier avec **Nuage de points**. BBFx en livre deux : une nef et une rue.
3. Mets **Durée de vie** à 0 et **Maintien** au plus haut : les points restent à leur place.
4. Mets **Aspect** sur **Points** : chaque point est net, de la même taille de près et de loin. **Taille d'un point** la règle, **Opacité** dit combien de points se montrent : à 1, tous.
5. Mets **Couleur selon** sur **Forme** pour garder les couleurs du relevé.
6. Le lieu arrive petit, vu du dehors. Monte **Taille de la forme**, vers 400, pour te trouver dedans.

**Nombre** règle le nombre de points dessinés : 100 000 au départ, 500 000 au plus. Si le fichier en a davantage, BBFx n'en garde que ce nombre, pris régulièrement dans tout le fichier.

## Un film en relief

1. Mets **Forme** sur **Image reliée**.
2. Relie une vidéo, une [caméra](camera-direct.md) ou un [fluide](fluides.md) à **Image reliée**.
3. Monte **Relief** : les parties claires avancent.

**Sans les parties sombres** retire les points les plus sombres : il ne reste que le sujet.

![Un film devenu un relief de points.](../images/nuage_film.webp)
*Un film devenu un relief de points.*

## Défaire et refaire

**Défaire** à 1 défait la forme, à 0 la refait. Relie-le à une commande, à une courbe ou à la grosse caisse. **Façon de défaire** choisit comment :

| Choix | Effet |
|---|---|
| **Vent** | La forme s'en va d'un bord à l'autre. |
| **Éclatement** | Elle éclate de tous côtés. |
| **Chute** | Elle s'écroule. |

## Les laisser emporter par un fluide

Relie un nœud **Fluide** à **Fluide qui porte** : son courant porte les points. **Force du courant** dit avec quelle fermeté, **Hauteur du courant** la place qu'il occupe dans la scène.

> Les autres réglages du nœud sont dans [Essaims, particules, textes et formes](essaims-formes.md#des-particules-par-centaines-de-milliers).
