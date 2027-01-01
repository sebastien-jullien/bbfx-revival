# Le panneau Set

Le panneau Set enchaîne plusieurs projets pendant un spectacle, avec leur tempo et leurs passages. Ouvre-le par **Affichage > Set**.

![Un set de trois segments, le deuxième ouvert.](../images/p_set_editor_segment.webp)
*Un set de trois segments, le deuxième ouvert.*

## Préparer un set

**+ Ajouter un segment** ajoute une étape. Ouvre-la pour la régler :

| Réglage | Effet |
|---|---|
| **Nom** | Nom affiché. |
| **Projet** | Projet à ouvrir, choisi avec **...**. Vide : la scène présente continue. |
| **Durée (mesures)** | Durée, en mesures de quatre battements. |
| **BPM** | Tempo. Un projet qui a un [morceau](musique.md) garde celui de son morceau. |
| **Transition** | Façon de passer à la suite. |
| **Transition (battements)** | Durée du passage, en battements. |
| **Notes** | Rappels pour toi. |

Les passages :

- **Coupe** : tout de suite ;
- **Fondu** : la dernière image se fond dans la scène suivante ;
- **Fondu d'entrée** : la scène suivante sort du noir ;
- **Fondu de sortie** : la scène finit au noir.

Glisse les étapes pour changer l'ordre. **Supprimer** retire une étape tout de suite, et **Ctrl+Z** ne la rend pas.

## Le jouer

1. **<< Précédent** et **Suivant >>** choisissent l'étape, écrite en jaune.
2. **Jouer le set** la lance, puis les suivantes. Si le set ouvre des projets et que le tien a changé, BBFx propose d'abord de l'enregistrer. **<< Précédent** et **Suivant >>** changent d'étape quand tu veux.
3. Après la dernière, le set s'arrête et reste sur cette étape : pour tout rejouer, reviens à la première avec **<< Précédent**. La scène reste à l'image. Si cette dernière étape finit par **Fondu de sortie**, l'image reste noire : **Arrêter** rend la main.

![Le set pendant la lecture.](../images/p_set_editor_lecture.webp)
*Le set pendant la lecture.*

Le set continue quand tu fermes le panneau ou passes en mode Performance (F5). **Espace** met la timeline en pause, et le set avec elle.

Le set est gardé d'une fois sur l'autre. **Enregistrer sous...** en fait un fichier `.bbfx-set`, **Ouvrir...** le relit et remplace la liste en place : BBFx demande d'abord si elle n'est dans aucun fichier.

> Joue le set en entier avant le spectacle : c'est le moyen de repérer un projet lourd à ouvrir.
