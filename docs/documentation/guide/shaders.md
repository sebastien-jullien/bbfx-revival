# Les shaders

Un shader est un petit programme qui tourne sur la carte graphique. Il peut peindre une surface, déplacer ses points ou changer toute l'image.

## Poser un shader sur un objet

1. Choisis un objet.
2. Ouvre **Affichage > Galerie de shaders**.
3. Double-clique sur une vignette, ou fais-la glisser sur un objet.

![La Galerie de shaders.](../images/p_shader_gallery.webp)
*La Galerie de shaders.*

Le panneau **Ressources**, catégorie **Shaders**, donne accès à tous les autres par le même geste.

## Le régler

Clique sur le nœud **Shader** créé. L'Inspecteur montre ses curseurs, différents pour chaque shader : **Vitesse**, **Échelle**, **Complexité**…

![Les curseurs de perlin_deform.glsl, le shader d'office du nœud.](../images/inspector_shader.webp)
*Les curseurs de `perlin_deform.glsl`, le shader d'office du nœud.*

Chacun est aussi une entrée du nœud : tu peux la relier au son, au tempo ou à un contrôleur. Deux exceptions :

- **Temps** avance tout seul. Une valeur écrite à la main le décale ; un nœud relié ici le conduit, et le shader n'avance plus qu'avec lui ;
- **Graves**, **Médiums** et **Aigus** battent au tempo tant qu'aucun nœud n'y est relié.

Le fichier du shader se choisit à la création du nœud. Pour en changer, supprime ce nœud, puis choisis l'objet et pose un autre shader.

Le shader couvre l'objet, par-dessus sa matière et ses images. Change-les, ou change de modèle : le shader reste. Éteindre ou supprimer le nœud montre de nouveau ce qu'il couvrait. Entre plusieurs shaders reliés au même objet, on voit le dernier relié.

Quelques shaders, comme `datamosh.frag`, transforment l'image de l'objet. Donne-lui une image, avec sa matière ou un nœud **Texture** : sans elle, ils partent d'un blanc uni.

## Piloter un shader avec un bouton MIDI

1. Ajoute `bbfx_plane.mesh` depuis le panneau Ressources, et choisis-le.
2. Double-clique sur **Plasma** dans la Galerie de shaders.
3. Dans le Graphe, clique sur le nœud **Shader** créé. Dans l'Inspecteur, clic droit sur le curseur de **Vitesse** : **MIDI Learn**.
4. Tourne un bouton de ton contrôleur. La liaison est faite.
5. Dans **Connecter > Mapping MIDI**, ajuste **Min** et **Max**, les valeurs aux deux bouts de la course.

![Le plasma et sa liaison MIDI, de 0 à 6.](../images/tuto_shader_midi.webp)
*Le plasma et sa liaison MIDI, de 0 à 6.*

## Lesquels choisir

Tous les shaders livrés sont montrés dans [la référence des shaders](../reference/shaders.md). Pour en écrire un : [écrire un shader](../developpeurs/ecrire-shader.md).
