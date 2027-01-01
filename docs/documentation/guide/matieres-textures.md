# Les matières et les textures

Une **texture** est une image posée sur un objet. Une **matière** (material) dit comment la surface réagit : sa couleur, son brillant, ses textures.

## Poser une image sur un objet

1. Choisis l'objet.
2. Dans le panneau Ressources, ouvre **Textures**.
3. Double-clique sur une image.

Un nœud **Texture** est créé et relié. Tu peux aussi faire glisser l'image sur l'objet dans la vue 3D.

![Les textures, avec leurs vignettes.](../images/asset_browser_2.webp)
*Les textures, avec leurs vignettes.*

Pour une image à toi (`.png`, `.jpg`, `.tga`, `.dds` ou `.bmp`), copie-la dans `resources\materials\textures`, à côté du programme, puis relance BBFx.

Choisis ensuite le nœud **Texture** dans le graphe pour le régler dans l'Inspecteur. **Texture** change l'image : passe la souris sur une image pour l'essayer, clique pour la garder. **Éclairage** change l'aspect :

| Choix | Aspect |
|---|---|
| **Sans lumière** | L'image pure, sans ombre. |
| **Éclairée par la scène** | Éclairée par les lampes. |
| **Lumineuse** | L'image brille d'elle-même. |

Le choix d'office se règle dans **Fichier > Réglages...**, **Éclairage des textures d'office**.

## Poser une matière

Même geste avec la catégorie **Matières**, ou choisis **Matière** dans l'Inspecteur de l'objet. Tu as deux sortes de matières :

- les matières **physiques**, dont le nom commence par `Matter/` : métal, pierre, verre, laque, glace, néon… Elles prennent leur lumière et leurs reflets dans la scène ;
- les matières classiques, celles d'avant la 3.6.0.

Les matières physiques demandent le [rendu à grande dynamique](rendu.md). Un studio neutre les éclaire d'office. Pour choisir ce qui se reflète dedans, ajoute un nœud [Lieu](rendu.md#éclairer-avec-un-lieu).

Les 31 matières physiques : `Armor Plates`, `Beetle`, `Black Marble`, `Black Mirror`, `Brushed Steel`, `Candy Blue`, `Carbon Fiber`, `Chrome`, `Circuits`, `City Windows`, `Clear Glass`, `Copper`, `Embers`, `Glossy Red`, `Gold`, `Hammered Bronze`, `Ice`, `Light Bands`, `Matte Black`, `Neon Cyan`, `Neon Magenta`, `Obsidian`, `Pearl`, `Polished Concrete`, `Rock`, `Ruby Glass`, `Rusted Iron`, `Soap Bubble`, `Wet Asphalt`, `White Ceramic`, `White Marble`.

> Si l'Éditeur de matières est ouvert, un double-clic y ouvre la matière au lieu de la poser. Fais-la plutôt glisser sur l'objet.

Parmi les matières classiques, [35 vont sur n'importe quel objet et sont montrées en images](../reference/ressources.md#les-matières-classiques) : métal, eau, pierre, verre, néon…

## Quand plusieurs images visent le même objet

Un objet ne montre qu'une image ou qu'une matière à la fois. Entre plusieurs nœuds **Texture**, **Matière** et **Pose d'une matière**, le dernier relié l'emporte. Dans le graphe, son lien est vert et épais ; ceux des autres sont pâles.

Éteins-le, et le précédent revient. Sans aucun, l'objet reprend sa propre matière.

Un [shader](shaders.md#le-régler) passe toujours par-dessus, quel que soit l'ordre des liens.

## Mélanger, faire défiler, grouper

| Pour… | Utilise |
|---|---|
| fondre deux images à travers un masque | [Mélange de textures](../reference/noeuds-effets.md#mélange-de-textures-textureblendnode) |
| faire défiler une liste d'images au tempo | [Suite de textures](../reference/noeuds-scene.md#suite-de-textures-texturecyclenode) |
| passer d'un couple d'images à l'autre, pour nourrir un mélange de textures | [Set de textures](../reference/noeuds-scene.md#set-de-textures-texturesetnode) |
| déplacer ou tourner l'image d'une matière | [Animation de matière](../reference/noeuds-scene.md#animation-de-matière-materialanimnode) |
| fabriquer du bruit | [Texture de bruit](../reference/noeuds-effets.md#texture-de-bruit-noisetexturenode) |
| passer une image en gris | [Noir et blanc](../reference/noeuds-effets.md#noir-et-blanc-grayscalenode) |
| faire une traînée qui se répète | [Feedback](../reference/noeuds-effets.md#feedback-texturefeedbacknode) |

L'exemple technique `demo_texture_set` montre le mélange complet.

![L'exemple demo_texture_set.](../images/demos/demo_texture_set.webp)
*L'exemple demo_texture_set.*

## Montrer une image fabriquée par un nœud

Pour poser un mélange, une vidéo ou un bruit sur un objet, relie la sortie **Matière prête** ou **Texture prête** du nœud qui le fabrique à l'entrée **Source de la matière** de l'objet. Les réglages **Pose de l'image**, **Taille de l'image** et **Écran** de l'objet [placent l'image](video.md#la-placer-sur-lobjet).

Pour couvrir tout l'écran, relie directement l'image à l'entrée **Source de la matière** d'un nœud [Image plein écran](../reference/noeuds-scene.md#image-plein-écran-fullscreenoverlaynode). Pour un panneau dans la scène, prends un nœud [Billboard](../reference/noeuds-scene.md#billboard-billboardlayernode), relié de la même façon. Il est immense au départ : baisse **Largeur** et **Hauteur**, vers 100 et 80 par exemple, puis écarte-le de l'objet avec **Place X**.

## Fabriquer une matière

**Affichage > Éditeur de matières** règle une matière livrée, ou une nouvelle.

![L'Éditeur de matières.](../images/p_material_editor.webp)
*L'Éditeur de matières.*

1. Choisis une matière dans la liste du haut. Ou crée la tienne : sous **Nouvelle matière**, écris un nom, choisis son point de départ (**Physique**, **Classique** ou **Copie de celle-ci**), puis **Créer**.
2. Pose-la sur un objet : **Matière**, dans l'Inspecteur de l'objet.
3. Change ses réglages. L'objet les prend aussitôt. Les matières des effets (`BBFx/VHS`…) et des ciels (`Examples/CloudySky`…) n'en changent pas.

Une matière **physique** se règle en trois parties :

- **Surface** : sa couleur et son aspect, avec les réglages ci-dessous ;
- **Motif** : un motif, comme des veines, des plaques ou des rayures, et sa seconde couleur ;
- **Images** : quatre images au plus, pour la couleur, le relief, les parties brillantes ou mates, et la lumière.

| Réglage | De 0 à 1, l'objet passe… |
|---|---|
| **Métal** | de la pierre ou du plastique au métal nu. |
| **Rugosité** | du miroir à la craie. |
| **Vernis** | d'une surface nue à une surface vernie. |
| **Film** | d'une couleur fixe à des reflets de bulle de savon. |
| **Verre** | du plein au verre, qui montre le lieu à travers lui. |
| **Opacité** | du transparent à l'opaque. |

**Relief** creuse les bosses, **Halo** fait briller la matière, **Taille du motif** agrandit ou resserre le motif. **Répétitions en largeur** et **Répétitions en hauteur** répètent les images.

Une matière **classique** a ces réglages :

| Réglage | Effet |
|---|---|
| **Couleur (diffuse)** | La couleur à la lumière. |
| **Reflet (specular)** | La couleur du reflet. Il ne se voit que si **Brillance** dépasse 0. |
| **Ombre (ambient)** | La couleur dans l'ombre. |
| **Lueur (emissive)** | La lumière que l'objet donne de lui-même. |
| **Brillance** | Plus haut : un reflet plus petit et plus net. |
| **Opacité** | L'opacité, pour une matière déjà transparente comme `BBFx/GlassVJ`. Une matière opaque ne devient pas transparente. |

**Textures** montre les images de la matière, sans pouvoir les changer. Dans le panneau Ressources, **Régler la matière**, au clic droit sur une matière, l'ouvre ici.

Les matières créées ou changées sont gardées dans le **projet**. Un autre projet retrouve celles d'origine.

### Une matière pour tous tes projets

Un petit [plugin](plugins.md) la rend disponible partout.

1. Dans `Documents\BBFx\plugins`, crée un dossier `mon-nom.matieres`, et dedans un dossier `materials`. Pour un autre nom, change aussi la ligne `id` de l'étape 3. Il n'accepte que des minuscules sans accent, des chiffres et des tirets, avec un seul point.
2. Dans `materials`, écris un fichier `or.material` :

```text
material MesMatieres/Or
{
    technique
    {
        pass
        {
            ambient  0.30 0.20 0.05
            diffuse  1.00 0.75 0.20
            specular 1.00 0.90 0.60 60
        }
    }
}
```

3. À côté de `materials`, écris `manifest.json` :

```json
{
  "id": "mon-nom.matieres",
  "name": "Mes matières",
  "version": "1.0.0",
  "bbfx_version": ">=3.5",
  "author": { "name": "Mon nom" },
  "description": "Mes matières",
  "category": "Color",
  "license": "MIT",
  "entry": "init.lua",
  "permissions": [],
  "resources": { "materials": ["materials/or.material"] }
}
```

4. Puis `init.lua` :

```lua
return {
    onEnable = function(ctx)
        ctx.plugin.loadMaterial("materials/or.material")
    end,
    onDisable = function() end,
}
```

5. Relance BBFx s'il était ouvert, puis allume le plugin dans **Plugins > Gérer...**.
6. Choisis un objet, puis `MesMatieres/Or` dans la liste **Matière** de l'Inspecteur.

![La tête d'ogre avec la matière MesMatieres/Or.](../images/tuto_matiere.webp)
*La tête d'ogre avec la matière MesMatieres/Or.*

Le plugin reste allumé d'une fois sur l'autre. Pour en savoir plus : [écrire un plugin](../developpeurs/ecrire-plugin.md).
