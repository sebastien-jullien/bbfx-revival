# Le Set Editor

Le Set Editor enchaîne plusieurs projets pendant un spectacle, avec leur tempo et leurs passages. Ouvre-le par **View > Set Editor**.

![Un set de trois segments, le deuxième ouvert.](../images/p_set_editor_segment.webp)
*Un set de trois segments, le deuxième ouvert.*

## Préparer un set

**+ Add Segment** ajoute une étape. Ouvre-la pour la régler :

| Réglage | Effet |
|---|---|
| **Name** | Nom affiché. |
| **Project** | Projet à ouvrir, choisi avec **...**. Vide : la scène présente continue. |
| **Duration (bars)** | Durée, en mesures de quatre battements. |
| **BPM** | Tempo. Un projet qui a un [morceau](musique.md) garde celui de son morceau. |
| **Transition** | Façon de passer à la suite. |
| **Trans. beats** | Durée du passage, en battements. |
| **Notes** | Rappels pour toi. |

Les passages :

- `cut` : tout de suite ;
- `crossfade` : la dernière image se fond dans la scène suivante ;
- `fade_in` : la scène suivante sort du noir ;
- `fade_out` : la scène finit au noir.

Glisse les étapes pour changer l'ordre. **Delete** retire une étape tout de suite, et **Ctrl+Z** ne la rend pas.

## Le jouer

1. **<< Prev** et **Next >>** choisissent l'étape, écrite en jaune.
2. **Play Set** la lance, puis les suivantes. Si ton projet a changé, BBFx propose d'abord de l'enregistrer. **<< Prev** et **Next >>** changent d'étape quand tu veux.
3. Après la dernière, le set s'arrête et reste sur cette étape : pour tout rejouer, reviens à la première avec **<< Prev**. La scène reste à l'image. Si cette dernière étape finit par `fade_out`, l'image reste noire : **Stop** rend la main.

![Le set pendant la lecture.](../images/p_set_editor_lecture.webp)
*Le set pendant la lecture.*

Le set continue quand tu fermes le panneau ou passes en mode Performance (F5). **Espace** met la timeline en pause, et le set avec elle.

Le set est gardé d'une fois sur l'autre. **Save As...** en fait un fichier `.bbfx-set`, **Open...** le relit.

> Joue le set en entier avant le spectacle : c'est le moyen de repérer un projet lourd à ouvrir.
