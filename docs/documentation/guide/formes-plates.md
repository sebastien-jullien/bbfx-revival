# Les formes à plat

Un nœud **Formes à plat** dessine des disques, des rayures, des damiers ou des triangles aux bords parfaitement nets : du graphisme d'affiche, qui suit la musique.

![Des cercles et des rayures qui s'inversent en se croisant.](../images/formes.webp)
*Des cercles et des rayures qui s'inversent en se croisant.*

## Un premier dessin

1. Dans le panneau **Graphe**, crée un nœud **Formes à plat**. Le dessin remplit le fond de l'image.
2. Choisis **Forme**, puis **Taille** et **Répétitions** : un disque répété dix fois devient dix cercles.
3. Choisis **Couleur** et **Fond**.

**Emplacement** dit où le dessin se montre : **Au fond**, **Devant tout**, **Sur un panneau** posé dans la scène, ou **Nulle part** s'il ne sert qu'à d'autres nœuds.

> BBFx donne à l'image un ton de cinéma : les couleurs changent un peu. Pour retrouver exactement celles que tu as choisies, monte **Couleurs exactes** à 1 dans le panneau [Look](rendu.md#donner-un-ton-à-limage).

## Deux formes qui se croisent

Choisis une **Seconde forme**. Elle a ses propres réglages, de **Taille 2** à **Rotation par battement 2**. **Croisement** dit ce qui arrive là où elles se touchent :

| Choix | Effet |
|---|---|
| **Inverse** | Les couleurs s'échangent. |
| **Couvre** | La seconde passe devant. |
| **Dedans** | La seconde ne se voit que dans la première. |
| **Découpe** | La seconde fait des trous dans la première. |

## Le mouvement

- **Vitesse** fait défiler les répétitions, **Rotation par battement** tourne la forme. Les deux se comptent en battements.
- **Ondulation** fait onduler les lignes, **Bosse** gonfle le milieu de l'image.
- **Carreaux** répète tout le dessin ; **Un carreau sur deux** en inverse la moitié.
- **Son** fait grossir chaque rayure, chaque point ou chaque anneau avec sa note.

## Un nouveau dessin à chaque mesure

Mets **Nouveau dessin tous les** à 4 : à chaque mesure, un autre arrangement prend la place du précédent. **Autre dessin** fait de même à chaque coup qu'on lui relie, un snare par exemple.

**Nouvelles couleurs** décide de ce que deviennent tes trois couleurs : **Gardées**, **Changent de place**, ou **Une de côté**. Dans ce dernier cas, la troisième sort par **Couleur de côté R**, **Couleur de côté V** et **Couleur de côté B** : relie-les à un texte, il tranchera toujours sur le dessin.

## Un film en points d'imprimerie

1. Choisis la forme **Points**, avec une cinquantaine de **Répétitions**.
2. Relie une vidéo ou une [caméra](camera-direct.md) à **Image reliée**.
3. Laisse **Rôle de l'image** sur **Taille des points** : là où le film est clair, les points sont gros. **Négatif** fait l'inverse.

![Un film imprimé en gros points.](../images/formes_film.webp)
*Un film imprimé en gros points.*

> La famille **Graphisme** de la galerie a quatre effets prêts, dont un mot géant à chaque temps.
