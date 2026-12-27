# Les effets d'image

Un effet d'image travaille sur toute l'image : flou, pixels, kaléidoscope, image brisée… On le voit partout : vue 3D, mode Performance, sorties et exports. Pour le halo, les couleurs et le grain, commence par le panneau [Look](rendu.md).

## Ajouter un effet

- Dans l'**Asset Browser**, catégorie **Effects**, double-clique sur un effet.
- Ou, dans le panneau **Presets** (F6), ouvre **Effects**, puis **Picture**, et double-clique sur un effet : il est déjà relié à la musique.

Un `PostProcessNode` est créé. Pour prendre un autre effet, change son réglage **Effect** : ses curseurs et ses entrées suivent.

![Les réglages d'un effet.](../images/inspector_effet.webp)
*Les réglages d'un effet.*

## La chaîne d'effets

**View > Compositor Stack** montre les effets dans l'ordre où ils s'appliquent.

![La chaîne d'effets, avec les curseurs de chacun.](../images/p_compositor_stack.webp)
*La chaîne d'effets, avec les curseurs de chacun.*

| Geste | Effet |
|---|---|
| Glisser **::** sur le **::** d'un autre effet | Change l'ordre. |
| **O** ou **-** | Éteint ou rallume. |
| Maj + clic sur **O** | Ne garde que cet effet. Une seconde fois : revient à avant. |
| **X** | Supprime l'effet. |
| Curseurs | Règlent l'effet. |

Tu peux aussi y faire glisser un effet depuis l'Asset Browser.

L'ordre compte : un kaléidoscope suivi d'un halo ne donne pas la même image que l'inverse.

## Animer un effet

Les réglages de l'effet sont des entrées du nœud. Relie-les, mets-les dans la timeline ou donne-les à un fader.

Exemple, un kaléidoscope qui respire :

1. Dans l'Asset Browser, catégorie **Effects**, double-clique sur `Kaleidoscope`.
2. Dans le Node Editor, crée un `LFONode` et clique dessus. Dans l'Inspector, mets `frequency` à 0,2.
3. Crée un `MapperNode` et clique dessus. Mets `in_min` à -1, `in_max` à 1, `out_min` à 0,5 et `out_max` à 1,5.
4. Relie `out` du `LFONode` à `in` du `MapperNode`, puis `out` du `MapperNode` à `zoom` de l'effet.

![Le montage. L'image s'ouvre et se referme toute seule.](../images/tuto_effet.webp)
*Le montage. L'image s'ouvre et se referme toute seule.*

L'entrée `enabled` allume et éteint l'effet : parfaite pour un pad. La case **Enabled** de l'Inspector, un pad et le Compositor Stack règlent tous cette même entrée.

Tous les effets sont montrés dans [la référence des effets d'image](../reference/effets-image.md).
