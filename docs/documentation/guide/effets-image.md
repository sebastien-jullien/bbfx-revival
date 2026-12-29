# Les effets d'image

Un effet d'image travaille sur toute l'image : flou, pixels, kaléidoscope, image brisée… On le voit partout : vue 3D, mode Performance, sorties et exports. Pour le halo, les couleurs et le grain, commence par le panneau [Look](rendu.md).

## Ajouter un effet

- Dans le panneau **Ressources**, catégorie **Effets**, double-clique sur un effet.
- Ou, dans le panneau **Presets** (F6), ouvre **Effets**, puis **Image**, et double-clique sur un effet : il est déjà relié à la musique.

Un nœud **Effet d'image (shader)** est créé. Pour prendre un autre effet, change son réglage **Effet** : ses curseurs et ses entrées suivent.

![Les réglages d'un effet.](../images/inspector_effet.webp)
*Les réglages d'un effet.*

## La chaîne d'effets

**Affichage > Chaîne d'effets** montre les effets dans l'ordre où ils s'appliquent.

![La chaîne d'effets, avec les curseurs de chacun.](../images/p_compositor_stack.webp)
*La chaîne d'effets, avec les curseurs de chacun.*

| Geste | Effet |
|---|---|
| Glisser **::** sur le **::** d'un autre effet | Change l'ordre. |
| **O** ou **-** | Éteint ou rallume. |
| Maj + clic sur **O** | Ne garde que cet effet. Une seconde fois : revient à avant. |
| **X** | Supprime l'effet. |
| Curseurs | Règlent l'effet. |

Tu peux aussi y faire glisser un effet depuis le panneau Ressources.

L'ordre compte : un kaléidoscope suivi d'un halo ne donne pas la même image que l'inverse.

## Animer un effet

Les réglages de l'effet sont des entrées du nœud. Relie-les, mets-les dans la timeline ou donne-les à un fader.

Exemple, un kaléidoscope qui respire :

1. Dans le panneau Ressources, catégorie **Effets**, double-clique sur `Kaleidoscope`.
2. Dans le Graphe, crée un nœud **LFO** et clique dessus. Dans l'Inspecteur, mets **Fréquence** à 0,2.
3. Crée un nœud **Conversion de plage** et clique dessus. Mets **Entrée : minimum** à -1, **Entrée : maximum** à 1, **Sortie : minimum** à 0,5 et **Sortie : maximum** à 1,5.
4. Relie la **Sortie** du nœud **LFO** à l'**Entrée** du nœud **Conversion de plage**, puis la **Sortie** de celui-ci au **Zoom** de l'effet.

![Le montage. L'image s'ouvre et se referme toute seule.](../images/tuto_effet.webp)
*Le montage. L'image s'ouvre et se referme toute seule.*

L'entrée **Allumé** allume et éteint l'effet : parfaite pour un pad. La case **Allumé** de l'Inspecteur, un pad et la Chaîne d'effets règlent tous cette même entrée.

Tous les effets sont montrés dans [la référence des effets d'image](../reference/effets-image.md).
